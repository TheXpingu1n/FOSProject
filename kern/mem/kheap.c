#include "kheap.h"
#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include <kern/conc/sleeplock.h>
#include <kern/proc/user_environment.h>
#include <kern/mem/memory_manager.h>
#include "../conc/kspinlock.h"
#include <inc/string.h>

//round up to get number of nedded pagee
typedef struct FreeBlock
{
	uint32 address;
	uint32 size;
	struct FreeBlock* next;
}FreeBlock;
static FreeBlock* list ;
static int visited[2000]={0};
static FreeBlock BlockAdd[2000];

typedef struct AlloccBlock
{
	uint32 address;
	uint32 size;
	struct AlloccBlock* next;
}AlloccBlock;
static AlloccBlock* alloclist;
static AlloccBlock Allocpool[2000];
static int allocused[2000]={0};

static AlloccBlock* allocitem(void){
	for(int i=0;i<2000;i++){
		if(!allocused[i]){
			allocused[i]=1;
			Allocpool[i].address=0;
			Allocpool[i].size=0;
			Allocpool[i].next=NULL;
			return &Allocpool[i];
		}
	}
	return NULL;
}
static FreeBlock* alloc_item(void)
{
	for(int i=0;i<2000;i++){
		if(!visited[i]){
			visited[i]=1;
			//cprintf_colored(TEXT_cyan,"\n found idx to allocate blockAdd[%p] = %p and i= %d \n",&BlockAdd[i],BlockAdd[i],i);
			return &BlockAdd[i];
		}
	} //cprintf_colored(TEXT_cyan,"\n not find and will return NULL = %p \n",list);
	return NULL;
}



static void free_record_item(AlloccBlock *item){
	if(!item)
		return;
	int idx=(int)(item-&Allocpool[0]);
	if(idx>=0&&idx<2000){
		if(!allocused[idx])
			panic("errrror");
		allocused[idx]=0;
		Allocpool[idx].address=0;
		Allocpool[idx].size=0;
		Allocpool[idx].next=NULL;
		return;
	}
	panic("errrror");
}
static void Free_Item(FreeBlock *item){
    if (!item)
        return;
    int idx = (int)(item - &BlockAdd[0]);

    if (idx >= 0 && idx < 2000) {
        if (!visited[idx]) {
            //cprintf_colored(TEXT_yellow, "\nFree_Item: warning: item %p already free (idx=%d)\n", item, idx);
        }

        /* clear entry and mark available */
        visited[idx] = 0;
        BlockAdd[idx].address = 0;
        BlockAdd[idx].size = 0;
        BlockAdd[idx].next = NULL;
        return;
    }

    /* not from pool: print warning so you can catch bugs */
    //cprintf_colored(TEXT_red, "\nFree_Item: ERROR - pointer %p is not from BlockAdd pool\n", item);
}


static void insert_block(uint32 address,uint32 size)
 {
	//cprintf_colored(TEXT_cyan,"\n inside insert block \n",list);
	if(size==0) return;
	FreeBlock *new_item=alloc_item();
	if(!new_item) return;
	new_item->address = address;
	new_item->size = size;
	new_item->next = NULL;
	if (!list) {
		list = new_item;
		//cprintf_colored(TEXT_cyan,"\n if no list yet new-item is first item = %p \n",list);
	}
	else if(address<list->address)
	{
		//cprintf_colored(TEXT_cyan,"\n 2nd if \n");
		new_item->next=list;
		list=new_item;
	}
	else {
		//cprintf_colored(TEXT_cyan,"\n else add it in sort list \n");
		FreeBlock*current=list;
		while(current->next&&current->next->address<=address)
			current=current->next;
		new_item->next=current->next;
		current->next=new_item;
	}
	return;
 }
static void insert_alloc_record(uint32 address, uint32 size)
{
    if (size == 0) return;
    AlloccBlock *node = allocitem();
    if (!node) return;
    node->address = address;
    node->size = size;
    node->next = NULL;

    if (!alloclist) {
        alloclist = node;
        return;
    }
    if (address < alloclist->address) {
        node->next = alloclist;
        alloclist = node;
        return;
    }
    AlloccBlock *cur = alloclist;
    while (cur->next && cur->next->address <= address)
        cur = cur->next;
    node->next = cur->next;
    cur->next = node;
}

static uint32 remove_alloc_record_by_address(uint32 address)
{
	AlloccBlock *cur = alloclist, *prev = NULL;
    while (cur) {
        if (cur->address == address) {
            uint32 size = cur->size;
            if (prev) prev->next = cur->next;
            else alloclist = cur->next;
            free_record_item(cur);
            return size;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}
void kheap_init()
{ //==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	initialize_dynamic_allocator(KERNEL_HEAP_START, KERNEL_HEAP_START + DYN_ALLOC_MAX_SIZE);
	set_kheap_strategy(KHP_PLACE_CUSTOMFIT);
	kheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
	kheapPageAllocBreak = kheapPageAllocStart;
	list=NULL;
	alloclist=NULL;
	//==================================================================================
	//==================================================================================
}
//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va)
{
	int ret = alloc_page(ptr_page_directory, ROUNDDOWN((uint32)va, PAGE_SIZE), PERM_WRITEABLE, 1);
	if (ret < 0)
		panic("cannot allocate page");
	return 0;
}
//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va) {
	unmap_frame(ptr_page_directory, ROUNDDOWN((uint32)va, PAGE_SIZE));
}
//==================================================================================
//
//============================ REQUIRED FUNCTIONS ==================================
//
//==================================================================================
//
//===================================
//===================================
static FreeBlock *Custom_Fit(uint32 Requested_Size,FreeBlock **Previos_Pointer)
{
	FreeBlock *current=list,*previos=NULL,*Worst_Fit=NULL,*Worst_Previos=NULL;
	uint32 Max_Size=0;
	while(current){
		if(current->size==Requested_Size)
		{
			//cprintf_colored(TEXT_cyan,"\n exact fit in list size =  %u and bytes = %u   and start address = %x \n",current->size,Requested_Size,current->address);
			if (Previos_Pointer) *Previos_Pointer = previos;
			//cprintf_colored(TEXT_cyan,"\n previos-pointer = %p \n",Previos_Pointer);
			return current;
		}
		if(current->size>Requested_Size&&current->size>Max_Size){
			 Worst_Fit=current;
			 Worst_Previos=previos;
			 Max_Size=current->size;
			 //cprintf_colored(TEXT_cyan,"\n search for worst fit ,worst fit address = %x and max_size = %u \n",Worst_Fit,Max_Size);
		}
		previos=current;
		current=current->next;
	}
	if(Worst_Fit){
		if(Previos_Pointer)
			*Previos_Pointer=Worst_Previos;
		//cprintf_colored(TEXT_cyan,"\n previos-pointer = %p \n",Previos_Pointer);
		return Worst_Fit;
	}
	if(Previos_Pointer)
		*Previos_Pointer=NULL;
	//cprintf_colored(TEXT_cyan,"\n return null\n");
	return NULL;
}
//return it to pool








static int Heap_Up(uint32 bytes)
{
	//cprintf_colored(TEXT_cyan,"\n inside heap-up\n");
	if(bytes==0)
		return -1;
	//cprintf_colored(TEXT_cyan,"\n enter bytes= %u \n",Page_Required);
	uint32 Start=kheapPageAllocBreak;//4160753664 4164947968
	//cprintf_colored(TEXT_cyan,"\n 2nd equation Start= %u\n",Start);
	uint32 End;
	if(KERNEL_HEAP_MAX-Start<bytes)
		return -1;
	else
		End=Start+bytes;
	//cprintf_colored(TEXT_cyan,"\n 3rd equation End= %u\n",End);
	for(uint32 VA=Start;VA<End;VA+=PAGE_SIZE)
	{
		get_page((void*)VA);
	}
	insert_block(Start,bytes);
	kheapPageAllocBreak=End;
	//merge_blocks();
	return bytes;
}
void* kmalloc(unsigned int size)
{

	if(size==0)
		return NULL;

	if (size <= DYN_ALLOC_MAX_BLOCK_SIZE)
	{ //panic("not implement");
		return alloc_block(size);
	}
	int allocated;
	uint32 rounded_size=ROUNDUP(size,PAGE_SIZE);
	//cprintf_colored(TEXT_cyan,"\n total= %d\n",Total);

	FreeBlock *previos=NULL;
	FreeBlock *block=Custom_Fit(rounded_size,&previos);
	if(!block)
	{
		 allocated=Heap_Up(rounded_size);

		//cprintf_colored(TEXT_cyan,"\n enter break= %u \n",kheapPageAllocBreak);
		if(allocated<0)
			return NULL;
		block = Custom_Fit(rounded_size, &previos);
		if (!block)
			return NULL;
	}
	else{
		uint32 address=block->address;
		for(uint32 VA=address;VA<address+rounded_size;VA+=PAGE_SIZE)
			{
				get_page((void*)VA);
			}
	}
	//cprintf_colored(TEXT_cyan,"\n found block after haep-up or custom fit \n");
	uint32 address=block->address;
	//f8001000
	//cprintf_colored(TEXT_cyan,"\n start address found = %x \n",address);
	uint32 sizeleft=block->size-rounded_size;
	//size=4194304 remain 1024
	//cprintf_colored(TEXT_cyan,"\n total size = %u and size remain = %u \n",block->size,sizeleft);
	if(sizeleft>0)
	{
		block->address+=rounded_size;
		//new start=f8401000 =4164947968   size=1024
		//cprintf_colored(TEXT_cyan,"\n new start address if take page from block = %x   in numbers = %u \n",block->address,block->address);
		block->size=sizeleft;
		//cprintf_colored(TEXT_cyan,"\n new size for block= %x    in numbers = %u\n",block->size,block->size);
	}
	else {
		//cprintf_colored(TEXT_cyan,"\n exact fit found so remove the item \n");
		if(previos)
			previos->next=block->next;
		else
			list=block->next;
		Free_Item(block);
	}
	insert_alloc_record(address,rounded_size);
	return (void*)address;

}


	//Comment the following line
	//kpanic_into_prompt("kmalloc() is not implemented yet...!!");

	//TODO: [PROJECT'25.BONUS#3] FAST PAGE ALLOCATOR


//=================================
// [2] FREE SPACE FROM KERNEL HEAP:
//=================================
//if can use function to sure is-mapped
static void merge_blocks(){
	//cprintf_colored(TEXT_cyan,"\n inside merge loop \n");
	if(!list) return;
	FreeBlock*current=list;
	//4160753664
	//cprintf_colored(TEXT_cyan,"\n  list = %p  and first address in list = %u\n",list,list->address);
	while(current&&current->next)
	{
		//cprintf_colored(TEXT_cyan,"\n current = %p current-next= %p \n",current,current->next);
		if((current->address+current->size)==current->next->address)
		{

			//cprintf_colored(TEXT_cyan,"\n current address = %u\n",current->address);
			FreeBlock*temp=current->next;
			current->size+=temp->size;
			current->next=temp->next;
			//cprintf_colored(TEXT_cyan,"\n enter free function\n");
			Free_Item(temp);
			//cprintf_colored(TEXT_cyan,"\n current address = %u\n",current->address);
		}
		else current=current->next;
	}

}
static void Heap_Down(){
	if(!list)
		return;
	int changed=1;
	while(changed){
		changed=0;
		FreeBlock *current=list,*previos=NULL;
		while(current){
			if(current->address+current->size==kheapPageAllocBreak){
				if(previos)
					previos->next=current->next;
				else list=current->next;
				uint32 start=current->address;
				uint32 end=current->address+current->size;
				 for (uint32 va = start; va < end; va += PAGE_SIZE)
				 {
					 return_page((void*)va);
				 }
				 kheapPageAllocBreak=current->address;
				 Free_Item(current);
				 changed=1;
				 break;
			}
			previos=current;
			current=current->next;
		}
	}
}
void print_alloc_list(void)
{
    AlloccBlock* current = alloclist;
    if (current == NULL)
    {
        cprintf("Allocated list is empty.\n");
        return;
    }

    cprintf("Allocated Blocks:\n");
    cprintf("-----------------\n");

    int index = 0;
    while (current != NULL)
    {
        cprintf("Block %d: address = 0x%08x, size = %u bytes   address = %u\n",
                index, current->address, current->size,current->address);
        current = current->next;
        index++;
    }

    cprintf("-----------------\n");
}
void print_free_list(void){
	FreeBlock* current=list;
	if(current==NULL){
		cprintf("free list is empty.\n");
		        return;
	}
	int index=0;
	while(current!=NULL){
		cprintf("Block %d: address = 0x%08x, size = %u bytes   address = %u\n",
		                index, current->address, current->size,current->address);
		current=current->next;
		index++;
	}
	cprintf("-----------------\n");
}
void kfree(void* virtual_address)
{
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #2 kfree
	//Your code is here
	uint32 virtual=(uint32)virtual_address;
	//cprintf_colored(TEXT_cyan,"\n virtual = %u\n",virtual);
	if(virtual_address==NULL)
		return;
	if(virtual>=KERNEL_HEAP_START&&virtual<=dynAllocEnd){
		//panic("not implement");
		free_block(virtual_address);
		return;
	}
	if(virtual>=kheapPageAllocStart&&virtual<kheapPageAllocBreak)
	{

		uint32 start=ROUNDDOWN(virtual,PAGE_SIZE);
		//cprintf_colored(TEXT_cyan,"\n start = %u\n",start);
		uint32 allocated=remove_alloc_record_by_address(start);
		if(allocated>0){

			for(uint32 i=start;i<start+allocated;i+=PAGE_SIZE){
				return_page((void*)i);

			}

			 insert_block(start,allocated);
			 merge_blocks();
			 Heap_Down();
			 return;
		}


	}
	//Comment the following line
	//panic("kfree(): Invalid Address!!");
}

//=================================
// [3] FIND VA OF GIVEN PA:
//=================================
unsigned int kheap_virtual_address(unsigned int physical_address)
{
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #3 kheap_virtual_address
	//Your code is here
	  struct FrameInfo *frame_info = to_frame_info(physical_address);
	  if(frame_info != NULL){
		  uint32 page_number = frame_info->page_number;
		  if (page_number == 0) return 0;
		  uint32 offset = physical_address & 0xFFF;
		  uint32 virtual_address = page_number * PAGE_SIZE ;
		  virtual_address += offset ;
		  return virtual_address ;
	  }
	  return 0 ;

	 //Comment the following line
	//panic("kheap_virtual_address() is not implemented yet...!!");

	/*EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED */
}


//=================================
// [4] FIND PA OF GIVEN VA:
//=================================
unsigned int kheap_physical_address(unsigned int virtual_address) {
    //TODO: [PROJECT'25.GM#2] KERNEL HEAP - #4 kheap_physical_address
    //Your code is here

    int TableIdx = PTX(virtual_address);
    uint32 *ptr_page_table = NULL;

    int ret = get_page_table(ptr_page_directory, virtual_address, &ptr_page_table);
    if (ptr_page_table != NULL) {
        uint32 Entry = ptr_page_table[TableIdx];
        if ((Entry & PERM_PRESENT) == 0) return 0;
        uint32 offset = virtual_address & 0xFFF;
        uint32 PhysicalAddress = Entry & 0xFFFFF000;
        PhysicalAddress += offset;
        return PhysicalAddress;
    }

    return 0;

}
//=================================================================================//
//============================== BONUS FUNCTION ===================================//
//=================================================================================//
// krealloc():

//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to kmalloc().
//	A call with new_size = zero is equivalent to kfree().


void *krealloc(void *virtual_address, uint32 new_size)
{
	//TODO: [PROJECT'25.BONUS#2] KERNEL REALLOC - krealloc
	//Your code is here


	//Comment the following line
	panic("krealloc() invalid address...!!");
	return NULL;
}


