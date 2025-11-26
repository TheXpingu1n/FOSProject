/*
 * dynamic_allocator.c
 *
 *  Created on: Sep 21, 2023
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//==================================
//==================================
// [1] GET PAGE VA:
//==================================
__inline__ uint32 to_page_va(struct PageInfoElement *ptrPageInfo)
{
	if (ptrPageInfo < &pageBlockInfoArr[0] || ptrPageInfo >= &pageBlockInfoArr[DYN_ALLOC_MAX_SIZE/PAGE_SIZE])
			panic("to_page_va called with invalid pageInfoPtr");
	//Get start VA of the page from the corresponding Page Info pointer
	int idxInPageInfoArr = (ptrPageInfo - pageBlockInfoArr);
	return dynAllocStart + (idxInPageInfoArr << PGSHIFT);
}

//==================================
// [2] GET PAGE INFO OF PAGE VA:
//==================================
__inline__ struct PageInfoElement * to_page_info(uint32 va)
{
	int idxInPageInfoArr = (va - dynAllocStart) >> PGSHIFT;
	if (idxInPageInfoArr < 0 || idxInPageInfoArr >= DYN_ALLOC_MAX_SIZE/PAGE_SIZE)
		panic("to_page_info called with invalid pa");
	return &pageBlockInfoArr[idxInPageInfoArr];
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//==================================
// [1] INITIALIZE DYNAMIC ALLOCATOR:
//==================================
bool is_initialized = 0;
void initialize_dynamic_allocator(uint32 daStart, uint32 daEnd)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert(daEnd <= daStart + DYN_ALLOC_MAX_SIZE);
		is_initialized = 1;
	}
	//==================================================================================
	//==================================================================================
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #1 initialize_dynamic_allocator
		//Your code is here

		//initialize the da limits
		dynAllocStart=daStart;
		dynAllocEnd=daEnd;


		//initialize the array all free pages not sliced to blocks
	 uint32 pages_count = (daEnd-daStart)/PAGE_SIZE;
		for(int i=0;i<pages_count;i++){
			pageBlockInfoArr[i].block_size=0;
			pageBlockInfoArr[i].num_of_free_blocks=0;
		}


		//initialize the list of free pages which now hold the addresses of all array elements because they are all free
		LIST_INSERT_HEAD(&freePagesList, &pageBlockInfoArr[0]);
		struct PageInfoElement *current=freePagesList.lh_first;
		for(int i=1;i<pages_count;i++){
			LIST_INSERT_AFTER(&freePagesList,current, &pageBlockInfoArr[i]);
			current=&pageBlockInfoArr[i];
			//cprintf("\n pageBlockArr address = %p",&pageBlockInfoArr[i]);
		}
		//LIST_INSERT_TAIL(&freePagesList, &pageBlockInfoArr[pages_count-1]);


		//initialize the array of lists to null because no page is sliced to blocks yet
		int size=LOG2_MAX_SIZE - LOG2_MIN_SIZE + 1; //9
		for(int i=0;i<size;i++){
			freeBlockLists[i].lh_first=NULL;
			freeBlockLists[i].lh_last=NULL;
			//freeBlockLists[i].___ptr_next=NULL;
			freeBlockLists[i].size=0;
		}


		//error of the initialize fun=1;
		//Comment the following line
		//panic("initialize_dynamic_allocator() Not implemented yet");



}

//===========================
// [2] GET BLOCK SIZE:
//===========================
__inline__ uint32 get_block_size(void *va)
{
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #2 get_block_size
		//Your code is here
		uint32 index=((uint32)va - (uint32)dynAllocStart) / PAGE_SIZE;
		return pageBlockInfoArr[index].block_size;
		//error of the get_block_size fun=1;
		//Comment the following line
		//panic("get_block_size() Not implemented yet");

}

//===========================
// 3) ALLOCATE BLOCK:
//===========================
void *alloc_block(uint32 size)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert(size <= DYN_ALLOC_MAX_BLOCK_SIZE);
	}
	//==================================================================================
	//==================================================================================
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #3 alloc_block
		//Your code is here
		//cprintf_colored(TEXT_cyan, "\n inside alloc and size = %u \n",size);
		struct BlockElement *ptrToBlockfin=NULL;   //return pointer


		//rounding up to the nearest power of 2
		int index=0;    //index in the array of freeBlockLists
			int blockSize=8;
			while(blockSize<size){
				blockSize*=2;
				index++;
			}
			//cprintf_colored(TEXT_cyan, "\n inside alloc and size = %u and index = %d\n",blockSize,index);

		if(freeBlockLists[index].size>0){
			//case 1# found a free block with the same size
			//take item from freeBlockLists and remove it from list
			struct BlockElement *ptrToBlock= LIST_FIRST(&freeBlockLists[index]);
			LIST_REMOVE(&freeBlockLists[index], ptrToBlock);
			//get the start address and update pageBlockInfoArr
			uint32 pageBase = ROUNDDOWN((uint32)ptrToBlock, PAGE_SIZE);
			struct PageInfoElement* pageToUpdate=to_page_info(pageBase);
			pageToUpdate->num_of_free_blocks--;
			//return final block address
			ptrToBlockfin=ptrToBlock;
			}

		else{
			//case 2# didn't find a free block with the same size but there's a free page
			    if(freePagesList.lh_first!=NULL){
			    	//take page from free page list and remove it from list
			    	struct PageInfoElement *ptrToPage= freePagesList.lh_first;
			    	LIST_REMOVE(&freePagesList, ptrToPage);

			    	//calc it's virt address and get page from mem
			    	uint32 pageVirtAdd = to_page_va(ptrToPage);
			    	get_page((void*)pageVirtAdd);

			    	//divide the page and add it to freeBlockLists at index size and remove 1 from BlockInfoArr and freeBlockLists
			    	int numOfBlocks=PAGE_SIZE/blockSize;
			    	ptrToPage->num_of_free_blocks=numOfBlocks-1;
			    	ptrToPage->block_size=blockSize;
			    	for(int i=0;i<numOfBlocks;i++){
			    		uint32 blockAddress = pageVirtAdd + (i * blockSize);
			    		struct BlockElement *nblocks = (struct BlockElement*)blockAddress;
			    		 memset(nblocks, 0, sizeof(struct BlockElement));
			    		LIST_INSERT_TAIL(&freeBlockLists[index], nblocks);
			    	}
			    	ptrToBlockfin=LIST_FIRST(&freeBlockLists[index]);
			    	LIST_REMOVE(&freeBlockLists[index],ptrToBlockfin);
			    }

			    else{
			    	//case 3 # if didn't find a free block with the same size nor a free page
			    	int check=-1;
			    	for(int i=index+1;i<9;i++){
			    		if(freeBlockLists[i].size>0){
			    			//take item from freeBlockLists and remove it from list
			    			struct BlockElement *ptrToBlock= LIST_FIRST(&freeBlockLists[i]);
			    			LIST_REMOVE(&freeBlockLists[i], ptrToBlock);
			    			//get the start address and update pageBlockInfoArr
			    			uint32 pageBase = ROUNDDOWN((uint32)ptrToBlock, PAGE_SIZE);
			    			struct PageInfoElement* pageToUpdate=to_page_info(pageBase);
			    			pageToUpdate->num_of_free_blocks--;
			    		    //return final block address
			    			ptrToBlockfin=ptrToBlock;
			    			check=1;
			    			break;
			    		}
			    	}
			    	if(check==-1){
			    		//case 4 # if didn't find a free block with the same size , a free page , nor a bigger sized block
			    		panic("there's no free blocks nor pages");
			    	}
			    }
		//return ptrToBlockfin;	}

		}
		//Comment the following line
		//panic("alloc_block() Not implemented yet");

	return ptrToBlockfin;

	//TODO: [PROJECT'25.BONUS#1] DYNAMIC ALLOCATOR - block if no free block
}

//===========================
// [4] FREE BLOCK:
//===========================
void free_block(void *va)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert((uint32)va >= dynAllocStart && (uint32)va < dynAllocEnd);
	}
	//==================================================================================
	//==================================================================================

	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #4 free_block
		//Your code is here
		//getting the size of it
		uint32 sizzee=get_block_size(va);
		//knowing which index in the array its lists exists
		int indexx=0;
		for(int i=8;i<=2048;){
		  if(sizzee<=i){break;}
		  else{
			i*=2;
			indexx+=1;
			}
			}
		//adding this block back to its list
		struct BlockElement *oneBlock = (struct BlockElement *)va;
		LIST_INSERT_TAIL(&freeBlockLists[indexx], oneBlock);
		 //freeBlockLists[indexx].size+=1;
		//updating the array info
		uint32 pageBasee=ROUNDDOWN((uint32)oneBlock,PAGE_SIZE);
		 uint32 index3=(pageBasee - (uint32)dynAllocStart) / PAGE_SIZE;
		struct PageInfoElement *pageInfoEl3 = &pageBlockInfoArr[index3];
		pageInfoEl3->num_of_free_blocks++;
		//check if all page is free now
			uint32 full=(PAGE_SIZE/sizzee);
		if(pageInfoEl3->num_of_free_blocks==full){
			//removing the blocks from the list inside the array
					for(int i=0;i<full;i++){
					uint32 blockAddress = pageBasee + (i * sizzee);
					struct BlockElement *nblocks2 = (struct BlockElement *)blockAddress;
					LIST_REMOVE(&freeBlockLists[indexx], nblocks2);
				}
					return_page((void*)pageBasee);
			//update the array info
			pageInfoEl3->num_of_free_blocks=0;
			pageInfoEl3->block_size=0;
			//index of page inside array to add it to the tail of the free pages list
			LIST_INSERT_TAIL(&freePagesList, &pageBlockInfoArr[index3]);
		}


		//gbfh;
		//Comment the following line
		//panic("free_block() Not implemented yet");


}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//

//===========================
// [1] REALLOCATE BLOCK:
//===========================
void *realloc_block(void* va, uint32 new_size)
{
	//TODO: [PROJECT'25.BONUS#2] KERNEL REALLOC - realloc_block
	//Your code is here
	if (va==NULL){
		return alloc_block(new_size);
	}

	if(new_size==0){
		free_block(va);
		return NULL;
	}
	uint32 old_size=get_block_size(va);
	if(old_size==0)
			return NULL;
	if(new_size==old_size)
		return va;
	void* new_ptr=alloc_block(new_size);
	if(!new_ptr)return NULL;
	uint32 copy;
	if(old_size<new_size)
		copy=old_size;
	else copy=new_size;
	memcpy(new_ptr,va,copy);
	free_block(va);
	return new_ptr;
	//Comment the following line
	//panic("realloc_block() Not implemented yet");
}
