#include <inc/memlayout.h>
#include "shared_memory_manager.h"

#include <inc/mmu.h>
#include <inc/error.h>
#include <inc/string.h>
#include <inc/assert.h>
#include <inc/queue.h>
#include <inc/environment_definitions.h>

#include <kern/proc/user_environment.h>
#include <kern/trap/syscall.h>
#include "kheap.h"
#include "memory_manager.h"

//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//===========================
// [1] INITIALIZE SHARES:
//===========================
//Initialize the list and the corresponding lock
void sharing_init()
{
#if USE_KHEAP
	LIST_INIT(&AllShares.shares_list) ;
	init_kspinlock(&AllShares.shareslock, "shares lock");
	//init_sleeplock(&AllShares.sharessleeplock, "shares sleep lock");
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//=========================
// [2] Find Share Object:
//=========================
//Search for the given shared object in the "shares_list"
//Return:
//	a) if found: ptr to Share object
//	b) else: NULL
struct Share* find_share(int32 ownerID, char* name)
{
#if USE_KHEAP
	struct Share * ret = NULL;
	bool wasHeld = holding_kspinlock(&(AllShares.shareslock));
	if (!wasHeld)
	{
		acquire_kspinlock(&(AllShares.shareslock));
	}
	{
		struct Share * shr ;
		LIST_FOREACH(shr, &(AllShares.shares_list))
		{
			//cprintf("shared var name = %s compared with %s\n", name, shr->name);
			if(shr->ownerID == ownerID && strcmp(name, shr->name)==0)
			{
				//cprintf("%s found\n", name);
				ret = shr;
				break;
			}
		}
	}
	if (!wasHeld)
	{
		release_kspinlock(&(AllShares.shareslock));
	}
	return ret;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//==============================
// [3] Get Size of Share Object:
//==============================
int size_of_shared_object(int32 ownerID, char* shareName)
{
	// This function should return the size of the given shared object
	// RETURN:
	//	a) If found, return size of shared object
	//	b) Else, return E_SHARED_MEM_NOT_EXISTS
	//
	struct Share* ptr_share = find_share(ownerID, shareName);
	if (ptr_share == NULL)
		return E_SHARED_MEM_NOT_EXISTS;
	else
		return ptr_share->size;

	return 0;
}
//===========================================================


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=====================================
// [1] Alloc & Initialize Share Object:
//=====================================
//Allocates a new shared object and initialize its member
//It dynamically creates the "framesStorage"
//Return: allocatedObject (pointer to struct Share) passed by reference

struct Share* alloc_share(int32 ownerID, char* shareName, uint32 size, uint8 isWritable)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #1 alloc_share
	//Your code is here
	//Comment the following line
	//panic("alloc_share() is not implemented yet...!!");
	if (shareName == NULL) return NULL;
	uint32 pagesNum = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	// handle zero case for size>0
	if (pagesNum ==0) pagesNum = 1;
	struct Share *shared = kmalloc(sizeof(struct Share));
	if (shared == NULL) return NULL;
	memset(shared, 0, sizeof(struct Share));
	shared->ownerID = ownerID;
	shared->size = (int)size;
	shared->isWritable = (uint8) isWritable;
	shared->references = 1;

	strncpy(shared->name , shareName, sizeof(shared->name) -1);
	shared->name[sizeof(shared->name) -1] = '\0';

	shared->ID = 0;
	shared->framesStorage = kmalloc (pagesNum * sizeof(struct FrameInfo*));

	if (shared->framesStorage == NULL)
	{
		kfree(shared);
		return NULL;
	}
	for(uint32 i = 0; i<pagesNum ; ++i)
		shared->framesStorage[i] = NULL;
	return shared;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}




//=========================
// [4] Create Share Object:
//=========================

int create_shared_object(int32 ownerID, char* shareName, uint32 size, uint8 isWritable, void* virtual_address)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #3 create_shared_object
	//Your code is here
	//Comment the following line
	//panic("create_shared_object() is not implemented yet...!!");

	struct Env* myenv = get_cpu_proc(); //The calling environment

	// This function should create the shared object at the given virtual address with the given size
	// and return the ShareObjectID
	// RETURN:
	//	a) ID of the shared object (its VA after masking out its msb) if success
	//	b) E_SHARED_MEM_EXISTS if the shared object already exists
	//	c) E_NO_SHARE if failed to create a shared object
	if (shareName == NULL || virtual_address == NULL || size == 0)
		return E_NO_SHARE;

	uint32 numPages = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	if (numPages == 0) numPages = 1;

	/* quick race-safe existence check */
	acquire_kspinlock(&AllShares.shareslock);
	struct Share * exists = find_share(ownerID, shareName);
	if (exists) {
		release_kspinlock(&AllShares.shareslock);
		return E_SHARED_MEM_EXISTS;
	}
	release_kspinlock(&AllShares.shareslock);

	/* allocate the shared structure */
	struct Share * shared = alloc_share(ownerID, shareName, size, isWritable);
	if (!shared) return E_NO_SHARE;

	/* resolve owner env (needed for mapping) */
	struct Env *owner_env = NULL;
	if (envid2env(ownerID, &owner_env, 0) < 0) {
		/* cleanup */
		if (shared->framesStorage) kfree(shared->framesStorage);
		kfree(shared);
		return E_NO_SHARE;
	}

		/* allocate frames and map them into the owner's page directory */
	uint32 allocated_count = 0;
	int failed = 0;
	for (uint32 i = 0; i < numPages; ++i) {
		struct FrameInfo *frame = NULL;
		int alloc_ret = allocate_frame(&frame);
		if (alloc_ret != 0 || frame == NULL) {
			failed = 1;
			break;
		}
		shared->framesStorage[i] = frame;
		allocated_count++;

		uint32 va_page = ROUNDDOWN((uint32) virtual_address, PAGE_SIZE) + (i * PAGE_SIZE);
		uint32 perms = PERM_USER | PERM_PRESENT | PERM_WRITEABLE;
		int map_ret = map_frame(owner_env->env_page_directory, frame, va_page, perms);
		if (map_ret != 0) {
			failed = 1;
			break;
		}
	}

	/* if anything failed, rollback allocated+mapped frames and free shared */
	if (failed) {
		for (uint32 j = 0; j < allocated_count; ++j) {
			uint32 va_page = ROUNDDOWN((uint32) virtual_address, PAGE_SIZE) + (j * PAGE_SIZE);
			/* unmap in owner directory (safe even if mapping partially done) */
			unmap_frame(owner_env->env_page_directory, va_page);

			if (shared->framesStorage[j]) {
				free_frame(shared->framesStorage[j]);
				shared->framesStorage[j] = NULL;
			}
		}

		if (shared->framesStorage) {
			kfree(shared->framesStorage);
			shared->framesStorage = NULL;
		}
		kfree(shared);
		return E_NO_SHARE;
	}

	/* double-check existence under lock (race) and insert */
	acquire_kspinlock(&AllShares.shareslock);
	exists = find_share(ownerID, shareName);
	if (exists) {
		/* another thread created it in the meantime -> rollback similarly */
		release_kspinlock(&AllShares.shareslock);

		for (uint32 j = 0; j < numPages; ++j) {
			uint32 va_page = ROUNDDOWN((uint32) virtual_address, PAGE_SIZE) + (j * PAGE_SIZE);
			unmap_frame(owner_env->env_page_directory, va_page);

			if (shared->framesStorage[j]) {
				free_frame(shared->framesStorage[j]);
				shared->framesStorage[j] = NULL;
			}
		}

		if (shared->framesStorage) {
			kfree(shared->framesStorage);
			shared->framesStorage = NULL;
		}
		kfree(shared);

		return E_SHARED_MEM_EXISTS;
	}

	/* insert into global list and set ID */
	LIST_INSERT_HEAD(&AllShares.shares_list, shared);
	shared->ID = (int32)((uint32) virtual_address & 0x7FFFFFFF);
	release_kspinlock(&AllShares.shareslock);

	tlbflush();
	return shared->ID;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}



//======================
// [5] Get Share Object:
//======================

int get_shared_object(int32 ownerID, char* shareName, void *startVA)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #5 get_shared_object
	//Your code is here
	//Comment the following line
	//panic("get_shared_object() is not implemented yet...!!");

	 struct Env* caller = get_cpu_proc();
	 if (!caller || !shareName || !startVA) return E_SHARED_MEM_NOT_EXISTS;
	 /* find share under lock */
	 acquire_kspinlock(&AllShares.shareslock);
	 struct Share *sh = find_share(ownerID, shareName);
	 if (!sh) { release_kspinlock(&AllShares.shareslock); return E_SHARED_MEM_NOT_EXISTS; }
	 sh->references++;
	 release_kspinlock(&AllShares.shareslock);

	 uint32 pages = ROUNDUP(sh->size, PAGE_SIZE) / PAGE_SIZE;
	 if (pages == 0) pages = 1;
	 uint32 base = ROUNDDOWN((uint32)startVA, PAGE_SIZE);

	 for (uint32 i = 0; i < pages; ++i) {
		 struct FrameInfo *f = sh->framesStorage[i];
	      if (!f) {
	    	  /* unexpected; rollback refs */
	    	  acquire_kspinlock(&AllShares.shareslock);
	          if (sh->references) sh->references--;
	          release_kspinlock(&AllShares.shareslock);
	          return E_NO_SHARE;
	      }
	      uint32 va = base + i * PAGE_SIZE;

	      uint32 perms = PERM_USER | PERM_PRESENT;
	      if (sh->isWritable) perms |= PERM_WRITEABLE;

	      if (map_frame(caller->env_page_directory, f, va, perms) != 0) {
	             /* rollback mapped pages so far */
	      for (uint32 j = 0; j < i; ++j) unmap_frame(caller->env_page_directory, base + j * PAGE_SIZE);
	      acquire_kspinlock(&AllShares.shareslock);
	      if (sh->references) sh->references--;
	      release_kspinlock(&AllShares.shareslock);
	      return E_NO_SHARE;
	   }
	 }

	 tlbflush();
	 return (int)((uint32)startVA & 0x7FFFFFFF);


	 //		if (!frame)
	 //		{
	 //			cprintf("[SHARED][ERROR] get_shared_object: missing frame i=%u\n", i);
	 //			goto MAP_FAIL;
	 //		}
	 //
	 //
	 //		int r = map_frame(myenv->env_page_directory, frame, va, perms);
	 //		if (r != 0)
	 //		{
	 //			cprintf("[SHARED][ERROR] get_shared_object: map_frame failed i=%u va=0x%x r=%d\n", i, va_page, r);
	 //			goto MAP_FAIL;
	 //		}
	 //
	 //		cprintf("[SHARED] get_shared_object: mapped frame %u at va=0x%x\n", i, va_page);
	 //	}
	 //
	 //	cprintf("[SHARED] get_shared_object: success owner=%d name=%s -> va=0x%x ID=%d\n", ownerID, shareName, (uint32)virtual_address, shared->ID);
	 //	tlbflush();
	 //	return shared->ID;
	 //
	 //
	 //	MAP_FAIL:
	 //	{
	 //		for(uint32 j =0 ; j<i ; ++j)
	 //		{
	 //			uint32 va_page = base_va + j*PAGE_SIZE;
	 //			unmap_frame(myenv->env_page_directory, va_page);
	 //		}
	 //	}
	 //
	 //	acquire_kspinlock(&AllShares.shareslock);
	 //	if (shared->references> 0) shared->references--;
	 //	release_kspinlock(&AllShares.shareslock);
	 //
	 //	return E_NO_SHARE;
	// 	This function should share the required object in the heap of the current environment
	//	starting from the given virtual_address with the specified permissions of the object: read_only/writable
	// 	and return the ShareObjectID
	// RETURN:
	//	a) ID of the shared object (its VA after masking out its msb) if success
	//	b) E_SHARED_MEM_NOT_EXISTS if the shared object is not exists
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=========================
// [1] Delete Share Object:
//=========================
//delete the given shared object from the "shares_list"
//it should free its framesStorage and the share object itself

void free_share(struct Share* ptrShare)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - free_share
	//Your code is here
	//Comment the following line
	//panic("free_share() is not implemented yet...!!");
	if (!ptrShare) return;

	acquire_kspinlock(&AllShares.shareslock);

	LIST_REMOVE(&AllShares.shares_list, ptrShare);

	release_kspinlock(&AllShares.shareslock);

	if (ptrShare->framesStorage)
	{
		uint32 pagesNum = ROUNDUP(ptrShare->size, PAGE_SIZE)/PAGE_SIZE;
		for(uint32 i = 0; i< pagesNum; ++i)
		{
			struct FrameInfo *frame = ptrShare->framesStorage[i];
			if (frame)
			{
				free_frame(frame);
				ptrShare->framesStorage[i]= NULL;
			}
		}
		kfree(ptrShare->framesStorage);
		ptrShare->framesStorage = NULL;

	}

	kfree(ptrShare);
	return;
#else
	panic("not handled when KERN HEAP is disabled");
#endif

}




//=========================
// [2] Free Share Object:
//=========================

int delete_shared_object(int32 sharedObjectID, void *startVA)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - delete_shared_object
	//Your code is here
	//Comment the following line
	//panic("delete_shared_object() is not implemented yet...!!");

	struct Env* myenv = get_cpu_proc(); //The calling environment
	if (!myenv || !startVA) return E_SHARED_MEM_NOT_EXISTS;

	struct Share * shared = NULL;

	acquire_kspinlock(&AllShares.shareslock);
	struct Share * cur;

	LIST_FOREACH_SAFE(cur, &AllShares.shares_list, Share)
	{
		if (cur->ID == sharedObjectID)
		{
			shared = cur;
			break;
		}
	}
	if (!shared)
	{
		release_kspinlock(&AllShares.shareslock);
		return E_SHARED_MEM_NOT_EXISTS;
	}

	shared->references++;
	release_kspinlock(&AllShares.shareslock);


	uint32 pagesNum = ROUNDUP(shared->size, PAGE_SIZE)/PAGE_SIZE;
	uint32 base_va = ROUNDDOWN((uint32)startVA, PAGE_SIZE);

	for(uint32 i = 0 ; i< pagesNum; ++i)
	{
		uint32 va_page = (base_va+ i*PAGE_SIZE);
		unmap_frame(myenv->env_page_directory, va_page);
	}

	tlbflush();

	acquire_kspinlock(&AllShares.shareslock);
	if (shared->references> 0) shared->references--;

	if (shared->references == 0)
	{
		release_kspinlock(&AllShares.shareslock);
		free_share(shared);
	}
	else release_kspinlock(&AllShares.shareslock);

	return 0;

	// This function should free (delete) the shared object from the User Heapof the current environment
	// If this is the last shared env, then the "frames_store" should be cleared and the shared object should be deleted
	// RETURN:
	//	a) 0 if success
	//	b) E_SHARED_MEM_NOT_EXISTS if the shared object is not exists

	// Steps:
	//	1) Get the shared object from the "shares" array (use get_share_object_ID())
	//	2) Unmap it from the current environment "myenv"
	//	3) If one or more table becomes empty, remove it
	//	4) Update references
	//	5) If this is the last share, delete the share object (use free_share())
	//	6) Flush the cache "tlbflush()"
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}


