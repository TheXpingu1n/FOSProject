/*
 * fault_handler.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include "trap.h"
#include <kern/proc/user_environment.h>
#include <kern/cpu/sched.h>
#include <kern/cpu/cpu.h>
#include <kern/disk/pagefile_manager.h>
#include <kern/mem/memory_manager.h>
#include <kern/mem/kheap.h>

//2014 Test Free(): Set it to bypass the PAGE FAULT on an instruction with this length and continue executing the next one
// 0 means don't bypass the PAGE FAULT
uint8 bypassInstrLength = 0;

//===============================
// REPLACEMENT STRATEGIES
//===============================
//2020
void setPageReplacmentAlgorithmLRU(int LRU_TYPE)
{
	assert(LRU_TYPE == PG_REP_LRU_TIME_APPROX || LRU_TYPE == PG_REP_LRU_LISTS_APPROX);
	_PageRepAlgoType = LRU_TYPE ;
}
void setPageReplacmentAlgorithmCLOCK(){_PageRepAlgoType = PG_REP_CLOCK;}
void setPageReplacmentAlgorithmFIFO(){_PageRepAlgoType = PG_REP_FIFO;}
void setPageReplacmentAlgorithmModifiedCLOCK(){_PageRepAlgoType = PG_REP_MODIFIEDCLOCK;}
/*2018*/ void setPageReplacmentAlgorithmDynamicLocal(){_PageRepAlgoType = PG_REP_DYNAMIC_LOCAL;}
/*2021*/ void setPageReplacmentAlgorithmNchanceCLOCK(int PageWSMaxSweeps){_PageRepAlgoType = PG_REP_NchanceCLOCK;  page_WS_max_sweeps = PageWSMaxSweeps;}
/*2024*/ void setFASTNchanceCLOCK(bool fast){ FASTNchanceCLOCK = fast; };
/*2025*/ void setPageReplacmentAlgorithmOPTIMAL(){ _PageRepAlgoType = PG_REP_OPTIMAL; };

//2020
uint32 isPageReplacmentAlgorithmLRU(int LRU_TYPE){return _PageRepAlgoType == LRU_TYPE ? 1 : 0;}
uint32 isPageReplacmentAlgorithmCLOCK(){if(_PageRepAlgoType == PG_REP_CLOCK) return 1; return 0;}
uint32 isPageReplacmentAlgorithmFIFO(){if(_PageRepAlgoType == PG_REP_FIFO) return 1; return 0;}
uint32 isPageReplacmentAlgorithmModifiedCLOCK(){if(_PageRepAlgoType == PG_REP_MODIFIEDCLOCK) return 1; return 0;}
/*2018*/ uint32 isPageReplacmentAlgorithmDynamicLocal(){if(_PageRepAlgoType == PG_REP_DYNAMIC_LOCAL) return 1; return 0;}
/*2021*/ uint32 isPageReplacmentAlgorithmNchanceCLOCK(){if(_PageRepAlgoType == PG_REP_NchanceCLOCK) return 1; return 0;}
/*2021*/ uint32 isPageReplacmentAlgorithmOPTIMAL(){if(_PageRepAlgoType == PG_REP_OPTIMAL) return 1; return 0;}

//===============================
// PAGE BUFFERING
//===============================
void enableModifiedBuffer(uint32 enableIt){_EnableModifiedBuffer = enableIt;}
uint8 isModifiedBufferEnabled(){  return _EnableModifiedBuffer ; }

void enableBuffering(uint32 enableIt){_EnableBuffering = enableIt;}
uint8 isBufferingEnabled(){  return _EnableBuffering ; }

void setModifiedBufferLength(uint32 length) { _ModifiedBufferLength = length;}
uint32 getModifiedBufferLength() { return _ModifiedBufferLength;}

//===============================
// FAULT HANDLERS
//===============================

//==================
// [0] INIT HANDLER:
//==================
void fault_handler_init()
{
	//setPageReplacmentAlgorithmLRU(PG_REP_LRU_TIME_APPROX);
	//setPageReplacmentAlgorithmOPTIMAL();
	setPageReplacmentAlgorithmCLOCK();
	//setPageReplacmentAlgorithmModifiedCLOCK();
	enableBuffering(0);
	enableModifiedBuffer(0) ;
	setModifiedBufferLength(1000);
}
//==================
// [1] MAIN HANDLER:
//==================
/*2022*/
uint32 last_eip = 0;
uint32 before_last_eip = 0;
uint32 last_fault_va = 0;
uint32 before_last_fault_va = 0;
int8 num_repeated_fault  = 0;
extern uint32 sys_calculate_free_frames() ;

struct Env* last_faulted_env = NULL;
void fault_handler(struct Trapframe *tf)
{
	/******************************************************/
	// Read processor's CR2 register to find the faulting address
	uint32 fault_va = rcr2();
	//cprintf("************Faulted VA = %x************\n", fault_va);
	//	print_trapframe(tf);
	/******************************************************/

	//If same fault va for 3 times, then panic
	//UPDATE: 3 FAULTS MUST come from the same environment (or the kernel)
	struct Env* cur_env = get_cpu_proc();
	if (last_fault_va == fault_va && last_faulted_env == cur_env)
	{
		num_repeated_fault++ ;
		if (num_repeated_fault == 3)
		{
			print_trapframe(tf);
			panic("Failed to handle fault! fault @ at va = %x from eip = %x causes va (%x) to be faulted for 3 successive times\n", before_last_fault_va, before_last_eip, fault_va);
		}
	}
	else
	{
		before_last_fault_va = last_fault_va;
		before_last_eip = last_eip;
		num_repeated_fault = 0;
	}
	last_eip = (uint32)tf->tf_eip;
	last_fault_va = fault_va ;
	last_faulted_env = cur_env;
	/******************************************************/
	//2017: Check stack overflow for Kernel
	int userTrap = 0;
	if ((tf->tf_cs & 3) == 3) {
		userTrap = 1;
	}
	if (!userTrap)
	{
		struct cpu* c = mycpu();
		//cprintf("trap from KERNEL\n");
		if (cur_env && fault_va >= (uint32)cur_env->kstack && fault_va < (uint32)cur_env->kstack + PAGE_SIZE)
			panic("User Kernel Stack: overflow exception!");
		else if (fault_va >= (uint32)c->stack && fault_va < (uint32)c->stack + PAGE_SIZE)
			panic("Sched Kernel Stack of CPU #%d: overflow exception!", c - CPUS);
#if USE_KHEAP
		if (fault_va >= KERNEL_HEAP_MAX)
			panic("Kernel: heap overflow exception!");
#endif
	}
	//2017: Check stack underflow for User
	else
	{
		//cprintf("trap from USER\n");
		if (fault_va >= USTACKTOP && fault_va < USER_TOP)
			panic("User: stack underflow exception!");
	}

	//get a pointer to the environment that caused the fault at runtime
	//cprintf("curenv = %x\n", curenv);
	struct Env* faulted_env = cur_env;
	if (faulted_env == NULL)
	{
		cprintf("\nFaulted VA = %x\n", fault_va);
		print_trapframe(tf);
		panic("faulted env == NULL!");
	}
	//check the faulted address, is it a table or not ?
	//If the directory entry of the faulted address is NOT PRESENT then
	if ( (faulted_env->env_page_directory[PDX(fault_va)] & PERM_PRESENT) != PERM_PRESENT)
	{
		faulted_env->tableFaultsCounter ++ ;
		table_fault_handler(faulted_env, fault_va);
	}
	else
	{
		if (userTrap)
		{
			/*============================================================================================*/
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #2 Check for invalid pointers
			//(e.g. pointing to unmarked user heap page, kernel or wrong access rights),
			//your code is here
			//#if USE_KHEAP
			int permissions = pt_get_page_permissions(faulted_env->env_page_directory,fault_va);
			if (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX)
			{
				if ((permissions & PERM_UHPAGE) == 0)
					env_exit();
			}
			if (fault_va >= USER_LIMIT)
				env_exit();
			if (permissions != 0)
			{
				if ((permissions & PERM_USER) == 0)
					env_exit();
				if ((tf->tf_err & FEC_WR) && (permissions & PERM_WRITEABLE) == 0)
					env_exit();
			}
			if (permissions == -1)
				env_exit();
			/*============================================================================================*/
			//#endif
		}

		/*2022: Check if fault due to Access Rights */
		int perms = pt_get_page_permissions(faulted_env->env_page_directory, fault_va);
		if (perms & PERM_PRESENT)
			panic("Page @va=%x is exist! page fault due to violation of ACCESS RIGHTS\n", fault_va) ;
		/*============================================================================================*/


		// we have normal page fault =============================================================
		faulted_env->pageFaultsCounter ++ ;

				//cprintf("[%08s] user PAGE fault va %08x\n", faulted_env->prog_name, fault_va);
				//cprintf("\nPage working set BEFORE fault handler...\n");
				//env_page_ws_print(faulted_env);
		//int ffb = sys_calculate_free_frames();

		if(isBufferingEnabled())
		{
			__page_fault_handler_with_buffering(faulted_env, fault_va);
		}
		else
		{
			page_fault_handler(faulted_env, fault_va);
		}

				//cprintf("\nPage working set AFTER fault handler...\n");
				//env_page_ws_print(faulted_env);
				//int ffa = sys_calculate_free_frames();
				//cprintf("fault handling @%x: difference in free frames (after - before = %d)\n", fault_va, ffa - ffb);
	}

	/*************************************************************/
	//Refresh the TLB cache
	tlbflush();
	/*************************************************************/
}


//=========================
// [2] TABLE FAULT HANDLER:
//=========================
void table_fault_handler(struct Env * curenv, uint32 fault_va)
{
	//panic("table_fault_handler() is not implemented yet...!!");
	//Check if it's a stack page
	uint32* ptr_table;
#if USE_KHEAP
	{
		ptr_table = create_page_table(curenv->env_page_directory, (uint32)fault_va);
	}
#else
	{
		__static_cpt(curenv->env_page_directory, (uint32)fault_va, &ptr_table);
	}
#endif
}

//=========================
// [3] PAGE FAULT HANDLER:
//=========================
/* Calculate the number of page faults according th the OPTIMAL replacement strategy
 * Given:
 * 	1. Initial Working Set List (that the process started with)
 * 	2. Max Working Set Size
 * 	3. Page References List (contains the stream of referenced VAs till the process finished)
 *
 * 	IMPORTANT: This function SHOULD NOT change any of the given lists
 */
int get_optimal_num_faults(struct WS_List *initWorkingSet, int maxWSSize, struct PageRef_List *pageReferences)
{
	//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #2 get_optimal_num_faults
	//Your code is here
	//Comment the following line
	//panic("get_optimal_num_faults() is not implemented yet...!!");
	uint32* activeWS = (uint32*)kmalloc(maxWSSize * sizeof(uint32));
	int activeWS_size = 0;
	int faults = 0;

	//copy init ws into active ws
//	struct WorkingSetElement* ws_iter = LIST_FIRST(&(initWorkingSet));
//	while (ws_iter != NULL)
//	{
//		activeWS[activeWS_size] = ws_iter->virtual_address;
//		activeWS_size++;
//		ws_iter = LIST_NEXT(ws_iter);
//	}

	struct WorkingSetElement* iter;
	LIST_FOREACH_SAFE(iter, initWorkingSet, WorkingSetElement)
	{
		activeWS[activeWS_size] = iter->virtual_address;
		activeWS_size++;
		//cprintf("virtaddr = %x\n", iter->virtual_address);
	}

	struct PageRefElement* pr_iter;
	LIST_FOREACH(pr_iter, pageReferences)
	{
		//cprintf("Reference at va = %x\n", pr_iter->virtual_address);
		//is page in active WS?
		bool in_activeWS = 0;
		for (int i = 0; i < activeWS_size; i++)
		{
			if (pr_iter->virtual_address == activeWS[i])
			{
				in_activeWS = 1;
				break;
			}
		}

		//if page not in active ws &
		//1. active ws full: victim = page with longest time for next ref
		//2. active ws not full: just insert
		if (in_activeWS == 0)
		{
			faults++;
			if (activeWS_size == maxWSSize)
			{
				//replace
				cprintf("Should replace. implemented later!\n");
//				int victim_index = -1;
//				int longest_next_ref = -1;
//
//				for (int i = 0; i < activeWS_size; i++)
//				{
//					struct PageRefElement* sec_iter = LIST_NEXT(iter);
//					int position = 0;
//					int next_position = -1;
//					while (sec_iter != NULL)
//					{
//						if (sec_iter->virtual_address == activeWS[i])
//						{
//							next_position = position;
//							break;
//						}
//						sec_iter = LIST_NEXT(sec_iter);
//						position++;
//					}
//					if (next_position == -1)
//					{
//						victim_index = i;
//						break;
//					}
//					else if (next_position > longest_next_ref)
//					{
//						longest_next_ref = next_position;
//						victim_index = i;
//					}
//				}
//
//				activeWS[victim_index] = iter->virtual_address;
			}
			else
			{
				activeWS[activeWS_size] = pr_iter->virtual_address;
				activeWS_size++;
			}
		}
	}

//	struct PageRefElement* iter;
//	LIST_FOREACH_SAFE(iter, &(pageReferences), PageRefElement)
//	{
//
//		cprintf("Page Reference VA = %x\n", iter->virtual_address);
//		//is page in active WS?
//		bool in_activeWS = 0;
//		for (int i = 0; i < activeWS_size; i++)
//		{
//			if (iter->virtual_address == activeWS[i])
//			{
//				in_activeWS = 1;
//				break;
//			}
//		}
//
//		//if page not in active ws &
//		//1. active ws full: replace page with longest time for next ref
//		//2. active ws not full: just insert
//		if (in_activeWS == 0)
//		{
//			faults++;
//			if (activeWS_size == maxWSSize)
//			{
//				//Replace the page with farthest next reference
//				int victim_index = -1;
//				int longest_next_ref = -1;
//
//				for (int i = 0; i < activeWS_size; i++)
//				{
//					struct PageRefElement* sec_iter = LIST_NEXT(iter);
//					int position = 0;
//					int next_position = -1;
//					while (sec_iter != NULL)
//					{
//						if (sec_iter->virtual_address == activeWS[i])
//						{
//							next_position = position;
//							break;
//						}
//						sec_iter = LIST_NEXT(sec_iter);
//						position++;
//					}
//					if (next_position == -1)
//					{
//						victim_index = i;
//						break;
//					}
//					else if (next_position > longest_next_ref)
//					{
//						longest_next_ref = next_position;
//						victim_index = i;
//					}
//				}
//
//				activeWS[victim_index] = iter->virtual_address;
//			}
//			else
//			{
//				activeWS[activeWS_size] = iter->virtual_address;
//				activeWS_size++;
//			}
//		}
//	}

	return faults;
}

void page_fault_handler(struct Env * faulted_env, uint32 fault_va)
{
#if USE_KHEAP
	if (isPageReplacmentAlgorithmOPTIMAL())
	{
		//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #1 Optimal Reference Stream
		//Your code is here
		//Comment the following line
		//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
		if (LIST_EMPTY(&(faulted_env->ActiveList)))
		{
			struct WorkingSetElement* wse;
			struct WorkingSetElement* ws_iter;
			LIST_FOREACH_SAFE(ws_iter, &(faulted_env->page_WS_list), WorkingSetElement)
			{
				wse = env_page_ws_list_create_element(faulted_env, ws_iter->virtual_address);
				LIST_INSERT_TAIL(&(faulted_env->ActiveList), wse);
			}
		}

		//If page not in mem: read it
		//else: set its present bit
		uint32* ptr_page_table;
		struct FrameInfo *ptr_frame = get_frame_info(faulted_env->env_page_directory, fault_va, &ptr_page_table);
		if (ptr_frame == NULL)
		{
			struct FrameInfo *frame=NULL;
			allocate_frame(&frame);
			map_frame(faulted_env->env_page_directory, frame, fault_va, PERM_USER|PERM_WRITEABLE);
			int ret = pf_read_env_page(faulted_env, (void*) fault_va);
			if(ret == E_PAGE_NOT_EXIST_IN_PF)
			{
				if (!((fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) ||
					(fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)))
					env_exit();
			}
		}
		else
		{
			pt_set_page_permissions(faulted_env->env_page_directory, fault_va, PERM_PRESENT, 0);
		}

		//check if faulted page in active WS
		bool is_in_activeWS = 0;
		uint32 fault_va_rounded = ROUNDDOWN(fault_va, PAGE_SIZE);
		struct WorkingSetElement* ws_iter;
		LIST_FOREACH_SAFE(ws_iter, &(faulted_env->ActiveList), WorkingSetElement)
		{
			if (ws_iter->virtual_address == fault_va_rounded)
			{
				is_in_activeWS = 1;
				break;
			}
		}

		//If faulted page not in WS & active WS is full: reset present bits, delete all pages
		if (!is_in_activeWS)
		{
		    if (LIST_SIZE(&faulted_env->ActiveList) == faulted_env->page_WS_max_size)
		    {
		        struct WorkingSetElement* iter;
		        LIST_FOREACH_SAFE(iter, &(faulted_env->ActiveList), WorkingSetElement)
		        {
		            pt_set_page_permissions(faulted_env->env_page_directory, iter->virtual_address, 0, PERM_PRESENT);
		        }
		        while (!LIST_EMPTY(&(faulted_env->ActiveList)))
		        {
		            iter = LIST_FIRST(&(faulted_env->ActiveList));
		            LIST_REMOVE(&(faulted_env->ActiveList), iter);
		            kfree(iter);
		        }
		    }
		}

		//add page to active ws
		struct WorkingSetElement* wse = env_page_ws_list_create_element(faulted_env, fault_va);
		LIST_INSERT_TAIL(&(faulted_env->ActiveList), wse);

		//add page to ref stream list
		struct PageRefElement* page_ref = (struct PageRefElement*)kmalloc(sizeof(struct PageRefElement));
		page_ref->virtual_address = fault_va_rounded;
		LIST_INSERT_TAIL(&(faulted_env->referenceStreamList), page_ref);
	}
	else
	{
		struct WorkingSetElement *victimWSElement = NULL;
		uint32 wsSize = LIST_SIZE(&(faulted_env->page_WS_list));
		if(wsSize < (faulted_env->page_WS_max_size))
		{
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #3 placement
			//Your code is here
			//Comment the following line
			//panic("page_fault_handler().PLACEMENT is not implemented yet...!!");
			//allocate & map frame
			struct FrameInfo *frame=NULL;
			allocate_frame(&frame);
			map_frame(faulted_env->env_page_directory, frame, fault_va, PERM_USER|PERM_WRITEABLE);

			//read page into mem
			int ret = pf_read_env_page(faulted_env,(void*)fault_va);
			if(ret == E_PAGE_NOT_EXIST_IN_PF)
			{
				if (!((fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) ||
					(fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)))
					env_exit();
			}

			//create ws element & add it to wslist
			struct WorkingSetElement* wse = env_page_ws_list_create_element(faulted_env, fault_va);
			if (faulted_env->page_last_WS_element == NULL)
				LIST_INSERT_TAIL(&(faulted_env->page_WS_list), wse);
			else
				LIST_INSERT_BEFORE(&(faulted_env->page_WS_list), faulted_env->page_last_WS_element, wse);

			//assign last element ptr to first ws element in list if size = max
			uint32 newWSsize = LIST_SIZE(&(faulted_env->page_WS_list));
			if (newWSsize == (faulted_env->page_WS_max_size) && faulted_env->page_last_WS_element == NULL)
				faulted_env->page_last_WS_element = LIST_FIRST(&(faulted_env->page_WS_list));
		}
		else
		{
			if (isPageReplacmentAlgorithmCLOCK())
			{
				//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #3 Clock Replacement
				//Your code is here
				//Comment the following line
				//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
				//determine victim
				for (int i = 0; i < faulted_env->page_WS_max_size; ++i)
				{
					int last_WS_element_perms = pt_get_page_permissions(faulted_env->env_page_directory, faulted_env->page_last_WS_element->virtual_address);
					if ((last_WS_element_perms & PERM_USED) == 0)
					{
						victimWSElement = faulted_env->page_last_WS_element;
						break;
					}
					else
					{
						pt_set_page_permissions(faulted_env->env_page_directory, faulted_env->page_last_WS_element->virtual_address, 0, PERM_USED);
						faulted_env->page_last_WS_element = LIST_NEXT(faulted_env->page_last_WS_element);
						if (faulted_env->page_last_WS_element == NULL)
							faulted_env->page_last_WS_element = LIST_FIRST(&(faulted_env->page_WS_list));
					}
				}
				if (victimWSElement == NULL)
					victimWSElement = faulted_env->page_last_WS_element;

				//remove victim page from frame, if modified: update page file
				uint32* ptr_page_table;
				struct FrameInfo *ptr_frame = get_frame_info(faulted_env->env_page_directory, victimWSElement->virtual_address, &ptr_page_table);
				int victim_perms = pt_get_page_permissions(faulted_env->env_page_directory, victimWSElement->virtual_address);
				if(victim_perms & PERM_MODIFIED)
					pf_update_env_page(faulted_env, victimWSElement->virtual_address, ptr_frame);
				unmap_frame(faulted_env->env_page_directory, victimWSElement->virtual_address);

				//map new frame to the page and read the page into memory
				struct FrameInfo *ptr_new_frame = NULL;
				allocate_frame(&ptr_new_frame);
				map_frame(faulted_env->env_page_directory, ptr_new_frame, fault_va, PERM_USER|PERM_WRITEABLE);
				int reti = pf_read_env_page(faulted_env,(void*)fault_va);
				if(reti == E_PAGE_NOT_EXIST_IN_PF)
				{
					if (!((fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) ||
							(fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)))
						env_exit();
				}

				//change virtual addr of victim ws elem to be the faulted page's addr
				victimWSElement->virtual_address = ROUNDDOWN(fault_va, PAGE_SIZE);

				//increment the last ws element ptr
				//if last elem ptr = null: point it to first elem in wslist
				faulted_env->page_last_WS_element = LIST_NEXT(victimWSElement);
				if (faulted_env->page_last_WS_element == NULL)
					faulted_env->page_last_WS_element = LIST_FIRST(&(faulted_env->page_WS_list));
			}
			else if (isPageReplacmentAlgorithmLRU(PG_REP_LRU_TIME_APPROX))
			{
				//TODO: [PROJECT'25.IM#6] FAULT HANDLER II - #2 LRU Aging Replacement
				//Your code is here
				//Comment the following line
				struct WorkingSetElement* ws_iter;
				unsigned int age = UINT_MAX;
				LIST_FOREACH_SAFE(ws_iter,&(faulted_env->page_WS_list), WorkingSetElement)
				{
					if(ws_iter->time_stamp < age)
					{
						age = ws_iter->time_stamp;
						victimWSElement = ws_iter;
					}
				}
				int perms = pt_get_page_permissions(faulted_env->env_page_directory,victimWSElement->virtual_address);
				uint32* ptr_page_table;
				struct FrameInfo *frame = get_frame_info(faulted_env->env_page_directory,victimWSElement->virtual_address,&ptr_page_table);
				int update_ret;
				if(perms & PERM_MODIFIED)
				{
					update_ret = pf_update_env_page(faulted_env,victimWSElement->virtual_address,frame);
					if(update_ret == E_NO_PAGE_FILE_SPACE)
					{
						panic("el imamo ali bel full space bashrrr");
					}
				}

			    unmap_frame(faulted_env->env_page_directory,victimWSElement->virtual_address);

				// now it is time for reading to memory
				struct FrameInfo *new_frame = NULL;
				allocate_frame(&new_frame);
				map_frame(faulted_env->env_page_directory, new_frame, fault_va, PERM_USER|PERM_WRITEABLE);
				int reti = pf_read_env_page(faulted_env,(void*)fault_va);
				if(reti == E_PAGE_NOT_EXIST_IN_PF)
				{
					if (!((fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) ||
					(fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)))
					{
						env_exit();
					}
				}
				victimWSElement->virtual_address = ROUNDDOWN(fault_va, PAGE_SIZE);
				//struct WorkingSetElement* wse = env_page_ws_list_create_element(faulted_env, fault_va);
				victimWSElement->time_stamp = 0x80000000;
				//pt_set_page_permissions(faulted_env->env_page_directory,victimWSElement->virtual_address,PERM_USED,0);

				//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
			}
			else if (isPageReplacmentAlgorithmModifiedCLOCK())
			{
				//TODO: [PROJECT'25.IM#6] FAULT HANDLER II - #3 Modified Clock Replacement
				//Your code is here
				//Comment the following line
				bool found = 0;
				while(found == 0)
				{
					victimWSElement = faulted_env->page_last_WS_element;
					//try 1
					for (int i = 0; i < faulted_env->page_WS_max_size; ++i)
					{
						int perms = pt_get_page_permissions(faulted_env->env_page_directory,victimWSElement->virtual_address);
						if(perms == -1)
							panic("ela der3 al OS shabab elclock elgomhory");
						if(((perms & PERM_USED) == 0) && ((perms & PERM_MODIFIED) == 0))
						{
							found = 1;
							break;
						}

						victimWSElement = LIST_NEXT(victimWSElement);
						uint32 newWSsize = LIST_SIZE(&(faulted_env->page_WS_list));
						//&& newWSsize == faulted_env->page_WS_max_size
						if(victimWSElement == NULL)
							victimWSElement = LIST_FIRST(&(faulted_env->page_WS_list));
					}
					if(found)
						break;
					//try 2
					for (int i = 0; i < faulted_env->page_WS_max_size; ++i)
						{
							int perms = pt_get_page_permissions(faulted_env->env_page_directory,victimWSElement->virtual_address);
							if(perms == -1)
								panic("ela der3 al OS shabab elclock elgomhory");
							if(((perms & PERM_USED) == 0))
							{
									found = 1;
									break;
							}
							pt_set_page_permissions(faulted_env->env_page_directory,victimWSElement->virtual_address,0,PERM_USED);
							victimWSElement = LIST_NEXT(victimWSElement);
							uint32 newWSsize = LIST_SIZE(&(faulted_env->page_WS_list));
							//&& newWSsize == faulted_env->page_WS_max_size
							if(victimWSElement == NULL)
								victimWSElement = LIST_FIRST(&(faulted_env->page_WS_list));
						}
				}
				//know it is modified or not
				int perms = pt_get_page_permissions(faulted_env->env_page_directory,victimWSElement->virtual_address);
				uint32* ptr_page_table;
				struct FrameInfo *frame = get_frame_info(faulted_env->env_page_directory,victimWSElement->virtual_address,&ptr_page_table);
				int update_ret;
				if(perms & PERM_MODIFIED)
				{
					update_ret = pf_update_env_page(faulted_env,victimWSElement->virtual_address,frame);
					if(update_ret == E_NO_PAGE_FILE_SPACE)
					{
						panic("el imamo ali bel full space bashrrr");
					}
				}

				unmap_frame(faulted_env->env_page_directory,victimWSElement->virtual_address);

				// now it is time for reading to memory
				struct FrameInfo *new_frame = NULL;
				allocate_frame(&new_frame);
				map_frame(faulted_env->env_page_directory, new_frame, fault_va, PERM_USER|PERM_WRITEABLE);
				int reti = pf_read_env_page(faulted_env,(void*)fault_va);
				if(reti == E_PAGE_NOT_EXIST_IN_PF)
				{
					if (!((fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) ||
							(fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)))
							{
										env_exit();
							}
				}
				victimWSElement->virtual_address = ROUNDDOWN(fault_va, PAGE_SIZE);
				faulted_env->page_last_WS_element = LIST_NEXT(victimWSElement);
				uint32 newWSsize = LIST_SIZE(&(faulted_env->page_WS_list));
				//&& newWSsize == faulted_env->page_WS_max_size
				if (faulted_env->page_last_WS_element == NULL)
					faulted_env->page_last_WS_element = LIST_FIRST(&(faulted_env->page_WS_list));
			//	panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
			}
		}
	}
#endif
}

void __page_fault_handler_with_buffering(struct Env * curenv, uint32 fault_va)
{
	panic("this function is not required...!!");
}



