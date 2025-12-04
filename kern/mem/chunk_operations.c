/*
 * chunk_operations.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include <kern/trap/fault_handler.h>
#include <kern/disk/pagefile_manager.h>
#include <kern/proc/user_environment.h>
#include "kheap.h"
#include "memory_manager.h"
#include <inc/queue.h>

//extern void inctst();

/******************************/
/*[1] RAM CHUNKS MANIPULATION */
/******************************/

//===============================
// 1) CUT-PASTE PAGES IN RAM:
//===============================
//This function should cut-paste the given number of pages from source_va to dest_va on the given page_directory
//	If the page table at any destination page in the range is not exist, it should create it
//	If ANY of the destination pages exists, deny the entire process and return -1. Otherwise, cut-paste the number of pages and return 0
//	ALL 12 permission bits of the destination should be TYPICAL to those of the source
//	The given addresses may be not aligned on 4 KB
int cut_paste_pages(uint32* page_directory, uint32 source_va, uint32 dest_va, uint32 num_of_pages)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("cut_paste_pages() is not implemented yet...!!");
}

//===============================
// 2) COPY-PASTE RANGE IN RAM:
//===============================
//This function should copy-paste the given size from source_va to dest_va on the given page_directory
//	Ranges DO NOT overlapped.
//	If ANY of the destination pages exists with READ ONLY permission, deny the entire process and return -1.
//	If the page table at any destination page in the range is not exist, it should create it
//	If ANY of the destination pages doesn't exist, create it with the following permissions then copy.
//	Otherwise, just copy!
//		1. WRITABLE permission
//		2. USER/SUPERVISOR permission must be SAME as the one of the source
//	The given range(s) may be not aligned on 4 KB
int copy_paste_chunk(uint32* page_directory, uint32 source_va, uint32 dest_va, uint32 size)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("copy_paste_chunk() is not implemented yet...!!");
}

//===============================
// 3) SHARE RANGE IN RAM:
//===============================
//This function should share the given size from source_va to dest_va on the given page_directory
//	Ranges DO NOT overlapped.
//	It should set the permissions of the second range by the given perms
//	If ANY of the destination pages exists, deny the entire process and return -1.
//	Otherwise, share the required range and return 0
//	During the share process:
//		1. If the page table at any destination page in the range is not exist, it should create it
//	The given range(s) may be not aligned on 4 KB
int share_chunk(uint32* page_directory, uint32 source_va,uint32 dest_va, uint32 size, uint32 perms)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("share_chunk() is not implemented yet...!!");
}

//===============================
// 4) ALLOCATE CHUNK IN RAM:
//===============================
//This function should allocate the given virtual range [<va>, <va> + <size>) in the given address space  <page_directory> with the given permissions <perms>.
//	If ANY of the destination pages exists, deny the entire process and return -1. Otherwise, allocate the required range and return 0
//	If the page table at any destination page in the range is not exist, it should create it
//	Allocation should be aligned on page boundary. However, the given range may be not aligned.
int allocate_chunk(uint32* page_directory, uint32 va, uint32 size, uint32 perms)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("allocate_chunk() is not implemented yet...!!");
}


//=====================================
// 5) CALCULATE FREE SPACE:
//=====================================
//It should count the number of free pages in the given range [va1, va2)
//(i.e. number of pages that are not mapped).
//Addresses may not be aligned on page boundaries
uint32 calculate_free_space(uint32* page_directory, uint32 sva, uint32 eva)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("calculate_free_space() is not implemented yet...!!");
}

//=====================================
// 6) CALCULATE ALLOCATED SPACE:
//=====================================
void calculate_allocated_space(uint32* page_directory, uint32 sva, uint32 eva, uint32 *num_tables, uint32 *num_pages)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("calculate_allocated_space() is not implemented yet...!!");
}

//=====================================
// 7) CALCULATE REQUIRED FRAMES IN RAM:
//=====================================
//This function should calculate the required number of pages for allocating and mapping the given range [start va, start va + size) (either for the pages themselves or for the page tables required for mapping)
//	Pages and/or page tables that are already exist in the range SHOULD NOT be counted.
//	The given range(s) may be not aligned on 4 KB
uint32 calculate_required_frames(uint32* page_directory, uint32 sva, uint32 size)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("calculate_required_frames() is not implemented yet...!!");
}

//=================================================================================//
//===========================END RAM CHUNKS MANIPULATION ==========================//
//=================================================================================//

/*******************************/
/*[2] USER CHUNKS MANIPULATION */
/*******************************/

//======================================================
/// functions used for USER HEAP (malloc, free, ...)
//======================================================

//=====================================
/* DYNAMIC ALLOCATOR SYSTEM CALLS */
//=====================================
/*2024*/
void* sys_sbrk(int numOfPages)
{
	panic("not implemented function");
}

//=====================================
// 1) ALLOCATE USER MEMORY:
//=====================================
void allocate_user_mem(struct Env* e, uint32 virtual_address, uint32 size)
{

	//TODO: [PROJECT'25.IM#2] USER HEAP - #2 allocate_user_mem
	//Your code is here
	//Comment the following line
	//panic("allocate_user_mem() is not implemented yet...!!");
	if(!e){
		panic("null env");
		return;
	}
	if(size==0)
		return;
	uint32 start=ROUNDDOWN(virtual_address,PAGE_SIZE); uint32 end=virtual_address+ROUNDUP(size,PAGE_SIZE);
	for(uint32 va=start;va<end;va+=PAGE_SIZE){
		uint32 *pt=NULL;
		get_page_table(e->env_page_directory,va,&pt);
		if(pt==NULL){
			create_page_table(e->env_page_directory,va);
		}
		pt_set_page_permissions(e->env_page_directory,va,PERM_UHPAGE|PERM_USER,PERM_PRESENT);
	}
	return;
}

//=====================================
// 2) FREE USER MEMORY:
//=====================================
void free_user_mem(struct Env* e, uint32 virtual_address, uint32 size)
{
	//TODO: [PROJECT'25.IM#2] USER HEAP - #4 free_user_mem
	//Your code is here
	//Comment the following line
	//panic("free_user_mem() is not implemented yet...!!");
	if(!e){
		panic("null env");
		return;
	}
	if(size==0)
		return;
	uint32 start=ROUNDDOWN(virtual_address,PAGE_SIZE);uint32 end=start+ROUNDUP(size,PAGE_SIZE);
	for(uint32 va=start;va<end;va+=PAGE_SIZE){
		pt_set_page_permissions(e->env_page_directory,va,0,PERM_UHPAGE|PERM_USER|PERM_PRESENT);
		env_page_ws_invalidate(e, va);
		pf_remove_env_page(e,va);

	}
	return;
}

//=====================================
// 4) FREE USER MEMORY (BUFFERING):
//=====================================
void __free_user_mem_with_buffering(struct Env* e, uint32 virtual_address, uint32 size)
{
	// your code is here, remove the panic and write your code
	panic("__free_user_mem_with_buffering() is not implemented yet...!!");
}

//=====================================
// 3) MOVE USER MEMORY:
//=====================================
void move_user_mem(struct Env* e, uint32 src_virtual_address, uint32 dst_virtual_address, uint32 size)
{
	//panic("move_user_mem() is not implemented yet...!!");
	/**uint32 pages=ROUNDUP(size,PAGE_SIZE)/PAGE_SIZE;
	uint32 s_base =ROUNDDOWN(src_virtual_address,PAGE_SIZE);
	uint32 d_base =ROUNDDOWN(dst_virtual_address,PAGE_SIZE);
	struct FrameInfo*dst_fis[pages];
	for(uint32 i=0;i<pages;i++){
		uint32 srcp=s_base+(i*PAGE_SIZE);
		uint32 destp=d_base +(i*PAGE_SIZE);
		uint32*tmp=NULL;
		struct FrameInfo*srcf=get_frame_info(e->env_page_directory,srcp,&tmp);
		if(srcf==NULL){
			if(pf_read_env_page(e,(void*)srcp)<0){
				for (uint32 j = 0; j < pages; ++j)
				{
					uint32 d_page = d_base + j * PAGE_SIZE;
				    uint32 *pt2 = NULL;
				    struct FrameInfo *dst_fi = get_frame_info(e->env_page_directory, d_page, &pt2);
				    if (dst_fi) {
				    	pt_set_page_permissions(e->env_page_directory, d_page, 0, PERM_UHPAGE | PERM_USER | PERM_PRESENT);
				        env_page_ws_invalidate(e, d_page);
				        pf_remove_env_page(e, d_page);
				        free_frame(dst_fi);
				    }
				}
				tlbflush();
				return ;
			}
		}
		uint32*src_pt=NULL;
		struct FrameInfo *src_fi = get_frame_info(e->env_page_directory, srcp, &src_pt);
		if (!src_fi)
		{
			for (uint32 j = 0; j < pages; ++j)
			{
				uint32 d_page = d_base + j * PAGE_SIZE;
				uint32 *pt2 = NULL;
				struct FrameInfo *dst_fi = get_frame_info(e->env_page_directory, d_page, &pt2);
				if (dst_fi)
				{
					pt_set_page_permissions(e->env_page_directory, d_page, 0, PERM_UHPAGE | PERM_USER | PERM_PRESENT);
					env_page_ws_invalidate(e, d_page);
					pf_remove_env_page(e, d_page);
					free_frame(dst_fi);
				}
			}
			tlbflush();
			return ;
		 }
		  uint32 src_pte = src_pt[PTX(srcp)];
		  uint32 perms = src_pte & 0x00000FFF;
		  struct FrameInfo *dst_fi = NULL;
		  if (allocate_frame(&dst_fi) != 0) {
			  for (uint32 j = 0; j < pages; ++j) {
			          uint32 d_page = d_base + j * PAGE_SIZE;
			          uint32 *pt2 = NULL;
			          struct FrameInfo *dst_fi = get_frame_info(e->env_page_directory, d_page, &pt2);
			          if (dst_fi) {
			              pt_set_page_permissions(e->env_page_directory, d_page, 0, PERM_UHPAGE | PERM_USER | PERM_PRESENT);
			              env_page_ws_invalidate(e, d_page);
			              pf_remove_env_page(e, d_page);
			              free_frame(dst_fi);
			          }
			      }
			      tlbflush();
			      return ;
		  }
		  if (map_frame(e->env_page_directory, dst_fi, destp, perms | PERM_PRESENT) != 0) {
			  // mapping failed -> free the frame and rollback
		       free_frame(dst_fi);
		       for (uint32 j = 0; j < pages; ++j) {
		               uint32 d_page = d_base + j * PAGE_SIZE;
		               uint32 *pt2 = NULL;
		               struct FrameInfo *dst_fi = get_frame_info(e->env_page_directory, d_page, &pt2);
		               if (dst_fi) {
		                   // unmap and free
		                   pt_set_page_permissions(e->env_page_directory, d_page, 0, PERM_UHPAGE | PERM_USER | PERM_PRESENT);
		                   env_page_ws_invalidate(e, d_page);
		                   pf_remove_env_page(e, d_page);
		                   free_frame(dst_fi);
		               }
		           }
		           tlbflush();
		           return ;
		   }
	        memcpy((void*)destp, (void*)srcp, PAGE_SIZE);
	}
	  for (uint32 i = 0; i < pages; ++i) {
	        uint32 s_page = s_base + i * PAGE_SIZE;

	        uint32 *pt = NULL;
	        struct FrameInfo *fi = get_frame_info(e->env_page_directory, s_page, &pt);
	        if (fi) {
	            // remove mapping and free frame
	            // Use the same method your free_user_mem used:
	            pt_set_page_permissions(e->env_page_directory, s_page, 0, PERM_UHPAGE | PERM_USER | PERM_PRESENT);
	            env_page_ws_invalidate(e, s_page);   // if you maintain working set
	            pf_remove_env_page(e, s_page);        // remove any page-file entry if needed
	            free_frame(fi);
	        }
	    }
	    tlbflush();
	    return ;**/
}

//=================================================================================//
//========================== END USER CHUNKS MANIPULATION =========================//
//=================================================================================//

