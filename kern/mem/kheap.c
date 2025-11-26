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
	struct FreeBlock* prev;
	struct FreeBlock* next_size;
	int in;
	int addr_in;
}FreeBlock;
typedef struct node{
	uint32 size;
	FreeBlock* block;
	struct node *left,*right;
	int level;
}node;
typedef struct AlloccBlock
{
	uint32 address;
	uint32 size;
	struct AlloccBlock* next;
}AlloccBlock;
typedef struct AddrNode {
	uint32 address; /* address */
	FreeBlock* block;
	struct AddrNode *left, *right;
	int level;
} AddrNode;

static node *root;
static AddrNode *addr_root;
static AlloccBlock* alloclist;
static FreeBlock* list ;
static FreeBlock* tail;

static node NPool[2000];
static int NPoolVisited[2000]={0};
static int NTop=0;

static int visited[2000]={0};
static FreeBlock BlockAdd[2000];
static int BlockTop=0;

static AlloccBlock Allocpool[2000];
static int allocused[2000]={0};
static int AllocTop=0;

static AddrNode AddrPool[2000];
static int AddrVisited[2000];
static int AddrTop=0;

/* ---------- Helper pool init ---------- */
static void pool_init_nodepool(void) {
    if (NTop != 0) return;
    for (int i = 0; i < 2000; ++i) NPoolVisited[i] = 1999 - i;
    NTop = 2000;
}
static void pool_init_blockadd(void) {
    if (BlockTop != 0) return;
    for (int i = 0; i < 2000; ++i) visited[i] = 1999 - i;
    BlockTop = 2000;
}
static void pool_init_allocpool(void) {
    if (AllocTop != 0) return;
    for (int i = 0; i < 2000; ++i) allocused[i] =1999 - i;
    AllocTop = 2000;
}
static void pool_init_addrpool(void){
if (AddrTop != 0) return;
for (int i=0;i<2000;++i) AddrVisited[i]=1999 - i;
AddrTop = 2000;
}

static node* alloc_node(void){
	if(NTop==0)
		return NULL;
	int i=NPoolVisited[--NTop];
	NPool[i].size=0;
	NPool[i].block=NULL;
	NPool[i].left=NULL;
	NPool[i].right=NULL;
	NPool[i].level=1;
	return &NPool[i];
}
static void free_node(node *n){
	if(!n)
		return;
	int idx=(int)(n-&NPool[0]);
	if(idx>=0 && idx<2000){
		NPoolVisited[NTop++]=idx;
		n->size=0;
		n->block=NULL;
		n->left=NULL;
		n->right=NULL;
		n->level=0;
	}
	return ;
}
static AddrNode* addr_alloc_node(void){
if (AddrTop==0) return NULL;
int i = AddrVisited[--AddrTop];
AddrPool[i].address = 0;
AddrPool[i].block = NULL;
AddrPool[i].left = AddrPool[i].right = NULL;
AddrPool[i].level = 1;
return &AddrPool[i];
}
static void addr_free_node(AddrNode *n){
if (!n) return;
int idx = (int)(n - &AddrPool[0]);
if (idx >=0 && idx < 2000){
AddrVisited[AddrTop++] = idx;
n->address = 0;
n->block = NULL;
n->left = n->right = NULL;
n->level = 0;
}
}

static int node_level(node *n)
{
	return n ? n->level : 0;
}
static void update_level(node *n){
	if(n) n->level = 1 + (node_level(n->left) > node_level(n->right) ? node_level(n->left) : node_level(n->right));
}
static node* rotate_right(node *y){
    node *x = y->left;
    node *T2 = x->right;
    x->right = y;
    y->left = T2;
    update_level(y);
    update_level(x);
    return x;
}
static node* rotate_left(node *x){
    node *y = x->right;
    node *T2 = y->left;
    y->left = x;
    x->right = T2;
    update_level(x);
    update_level(y);
    return y;
}
static node* avl_balance(node *n){
	if(!n) return NULL;
    update_level(n);
    int bf = node_level(n->left) - node_level(n->right);
    if (bf > 1){
        if (node_level(n->left->left) < node_level(n->left->right))
            n->left = rotate_left(n->left);
        return rotate_right(n);
    }
    if (bf < -1){
        if (node_level(n->right->right) < node_level(n->right->left))
            n->right = rotate_right(n->right);
        return rotate_left(n);
    }
    return n;
}
static node* size_find_node(node *r, uint32 size){
    node *cur = r;
    while(cur){
        if (size < cur->size) cur = cur->left;
        else if (size > cur->size) cur = cur->right;
        else return cur;
    }
    return NULL;
}
static node* size_find_max(node *r){
    if (!r) return NULL;
    node *cur = r;
    while(cur->right) cur = cur->right;
    return cur;
}
static node* size_node_insert(node *r, node *n){
    if (!r) return n;
    if (n->size < r->size) r->left = size_node_insert(r->left, n);
    else r->right = size_node_insert(r->right, n);
    return avl_balance(r);
}
static node* size_node_create(uint32 size, FreeBlock *blk){
    node *n = alloc_node();
    if (!n) panic("size_node_create kmalloc failed");
    n->size = size;
    n->block = blk;
    n->left = n->right = NULL;
    n->level = 1;
    return n;
}
static void size_tree_insert_block(FreeBlock *blk){
    if(!blk) return;
    if (blk->in) return; // already in tree
    node *n = size_find_node(root, blk->size);
    if (n){
        /* push block into node->blocks list */
        blk->next_size = n->block;
        n->block = blk;
        blk->in = 1;
        return;
    }
    /* create new node and insert */
    blk->next_size = NULL;
    blk->in = 1;
    node *newn = size_node_create(blk->size, blk);
    root = size_node_insert(root, newn);
}
/* helper to remove an AVL node by key (used when node's blocks list becomes empty) */
static node* size_node_remove(node *r, uint32 size){
    if (!r) return NULL;
    if (size < r->size) r->left = size_node_remove(r->left, size);
    else if (size > r->size) r->right = size_node_remove(r->right, size);
    else {
        /* root is to be removed */
        if (!r->left || !r->right){
            node *tmp = r->left ? r->left : r->right;
            // free root structure:
            // NOTE: we used kmalloc for SizeNode; you may want to implement a pool instead.
            free_node(r);
            return tmp;
        } else {
            /* find inorder successor (smallest in right subtree) */
            node *succ = r->right;
            while (succ->left) succ = succ->left;
            /* copy succ content to root (blocks pointer and size) */
            r->size = succ->size;
            r->block = succ->block;
            /* remove succ */
            r->right = size_node_remove(r->right, succ->size);
        }
    }
    return avl_balance(r);
}
/* remove single FreeBlock from tree (by pointer) */
static void size_tree_remove_block(FreeBlock *blk){
    if (!blk || !blk->in) return;
    node *n = size_find_node(root, blk->size);
    if (!n) { blk->in = 0; blk->next_size = NULL; return; } // inconsistent, but avoid crash

    /* remove blk from node->blocks singly-linked list */
    FreeBlock *cur = n->block, *prev = NULL;
    while (cur){
        if (cur == blk){
            if (prev) prev->next_size = cur->next_size;
            else n->block = cur->next_size;
            cur->next_size = NULL;
            cur->in = 0;
            break;
        }
        prev = cur;
        cur = cur->next_size;
    }
    /* if node->blocks becomes empty, remove the size-node from AVL */
    if (!n->block){
        root = size_node_remove(root, n->size);
    }
}
/* find exact-size block (returns first FreeBlock* or NULL) */
static FreeBlock* size_tree_find_exact(uint32 size){
    node *n = size_find_node(root, size);
    if (!n) return NULL;
    return n->block; // first block with that size
}
/* find worst-fit: exact match preferred, else largest block if it fits */
static FreeBlock* size_tree_find_worst(uint32 req_size){
    FreeBlock *blk = size_tree_find_exact(req_size);
    if (blk) return blk;
    node *maxn = size_find_max(root);
    if (maxn && maxn->size >= req_size){
        return maxn->block; // return first block in that max size list
    }
    return NULL;
}



static AlloccBlock* allocitem(void){
	if(AllocTop==0)
		return NULL;
	int i=allocused[--AllocTop];
	Allocpool[i].address=0;
	Allocpool[i].size=0;
	Allocpool[i].next=NULL;
	return &Allocpool[i];

}
static FreeBlock* alloc_item(void)
{
	if(BlockTop==0)
		return NULL;
			int i=visited[--BlockTop];
			BlockAdd[i].address=0;
			BlockAdd[i].size=0;
			BlockAdd[i].in=0;
			BlockAdd[i].next=NULL;
			BlockAdd[i].prev=NULL;
			BlockAdd[i].next_size=NULL;
			BlockAdd[i].addr_in=0;
			//cprintf_colored(TEXT_cyan,"\n found idx to allocate blockAdd[%p] = %p and i= %d \n",&BlockAdd[i],BlockAdd[i],i);
			return &BlockAdd[i];

	//cprintf_colored(TEXT_cyan,"\n not find and will return NULL = %p \n",list)
}



static void free_record_item(AlloccBlock *item){
	if(!item)
		return;
	int idx=(int)(item-&Allocpool[0]);
	if(idx>=0&&idx<2000){
		allocused[AllocTop++]=idx;
		item->address=0;
		item->size=0;
		item->next=NULL;
		return;
	}
}
static void Free_Item(FreeBlock *item){
    if (!item)
        return;
    int idx = (int)(item - &BlockAdd[0]);

    if (idx >= 0 && idx < 2000) {
        /* clear entry and mark available */
        visited[BlockTop++] = idx;
        item->address = 0;
        item->size = 0;
        item->next = NULL;
        item->in=0;
        item->next_size=NULL;
        item->prev=NULL;
        item->addr_in=0;
        return;
    }

    /* not from pool: print warning so you can catch bugs */
    //cprintf_colored(TEXT_red, "\nFree_Item: ERROR - pointer %p is not from BlockAdd pool\n", item);
}

static int addr_level(AddrNode *n){ return n ? n->level : 0; }
static void addr_update_level(AddrNode *n){ if(n) n->level = 1 + (addr_level(n->left) > addr_level(n->right) ? addr_level(n->left) : addr_level(n->right)); }
static AddrNode* addr_rotate_right(AddrNode *y){ AddrNode *x = y->left; AddrNode *T2 = x->right; x->right = y; y->left = T2; addr_update_level(y); addr_update_level(x); return x; }
static AddrNode* addr_rotate_left(AddrNode *x){ AddrNode *y = x->right; AddrNode *T2 = y->left; y->left = x; x->right = T2; addr_update_level(x); addr_update_level(y); return y; }
static AddrNode* addr_balance(AddrNode *n){ if(!n) return NULL; addr_update_level(n); int bf = addr_level(n->left) - addr_level(n->right); if (bf > 1){ if (addr_level(n->left->left) < addr_level(n->left->right)) n->left = addr_rotate_left(n->left); return addr_rotate_right(n); } if (bf < -1){ if (addr_level(n->right->right) < addr_level(n->right->left)) n->right = addr_rotate_right(n->right); return addr_rotate_left(n); } return n; }


static AddrNode* addr_find_node(AddrNode *r, uint32 key){ AddrNode *cur = r; while(cur){ if (key < cur->address) cur = cur->left; else if (key > cur->address) cur = cur->right; else return cur; } return NULL; }
static AddrNode* addr_find_min(AddrNode *r){ if(!r) return NULL; AddrNode *cur=r; while(cur->left) cur=cur->left; return cur; }
static AddrNode* addr_node_insert(AddrNode *r, AddrNode *n){ if(!r) return n; if (n->address < r->address) r->left = addr_node_insert(r->left, n); else r->right = addr_node_insert(r->right, n); return addr_balance(r); }
static AddrNode* addr_node_remove(AddrNode *r, uint32 key){ if(!r) return NULL; if (key < r->address) r->left = addr_node_remove(r->left, key); else if (key > r->address) r->right = addr_node_remove(r->right, key); else { if(!r->left || !r->right){ AddrNode *tmp = r->left ? r->left : r->right; addr_free_node(r); return tmp; } else { AddrNode *succ = r->right; while(succ->left) succ = succ->left; r->address = succ->address; r->block = succ->block; r->right = addr_node_remove(r->right, succ->address); } } return addr_balance(r); }


/* API wrappers for address tree */
static FreeBlock* addr_tree_find_exact(uint32 address){ AddrNode *n = addr_find_node(addr_root, address); if(!n) return NULL; return n->block; }
static FreeBlock* addr_tree_find_prev(uint32 address){ /* floor: largest key < address */ AddrNode *cur = addr_root; AddrNode *cand = NULL; while(cur){ if (address <= cur->address) cur = cur->left; else { cand = cur; cur = cur->right; } } return cand ? cand->block : NULL; }
static FreeBlock* addr_tree_find_next(uint32 address){ /* ceil: smallest key > address */ AddrNode *cur = addr_root; AddrNode *cand = NULL; while(cur){ if (address >= cur->address) cur = cur->right; else { cand = cur; cur = cur->left; } } return cand ? cand->block : NULL; }
static void addr_tree_insert_block(FreeBlock *blk){ if(!blk) return; if (blk->addr_in) return; AddrNode *n = addr_alloc_node(); if(!n) panic("addr node alloc failed"); n->address = blk->address; n->block = blk; n->left = n->right = NULL; n->level = 1; addr_root = addr_node_insert(addr_root, n); blk->addr_in = 1; }
static void addr_tree_remove_block(FreeBlock *blk){ if(!blk || !blk->addr_in) return; addr_root = addr_node_remove(addr_root, blk->address); blk->addr_in = 0; }

static FreeBlock* find_freeblock_by_address(uint32 address) {
return addr_tree_find_exact(address);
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
	new_item->in=0;
	new_item->next_size=NULL;
	new_item->prev=NULL;
	new_item->addr_in=0;
	FreeBlock *pred = addr_tree_find_prev(address);
	FreeBlock *succ = addr_tree_find_next(address);
	if (!pred) {
	/* insert at head */
	new_item->next = list;
	if (list) list->prev = new_item;
	list = new_item;
	if (!tail) tail = new_item;
	} else {
	new_item->next = pred->next;
	new_item->prev = pred;
	pred->next = new_item;
	if (new_item->next) new_item->next->prev = new_item; else tail = new_item;
	}
	if(!new_item->addr_in) addr_tree_insert_block(new_item);
	FreeBlock *left = new_item->prev;
	FreeBlock *right = new_item->next;
	if (left && (left->address + left->size == new_item->address)) {
	if (left->in) size_tree_remove_block(left);
	if (new_item->in) size_tree_remove_block(new_item);
	if (left->addr_in) addr_tree_remove_block(left);
	if (new_item->addr_in) addr_tree_remove_block(new_item);
	left->size += new_item->size;
	left->next = new_item->next;
	if (new_item->next) new_item->next->prev = left;
	if (new_item == tail) tail = left;
	Free_Item(new_item);
	/* re-insert merged left */
	if(!left->in) size_tree_insert_block(left);
	if(!left->addr_in) addr_tree_insert_block(left);
	new_item = left; /* merged block becomes the block to possibly merge with right */
	}
	right = new_item->next; /* recompute since new_item may have been left */
	if (right && (new_item->address + new_item->size == right->address)) {
	if (new_item->in) size_tree_remove_block(new_item);
	if (right->in) size_tree_remove_block(right);
	if (new_item->addr_in) addr_tree_remove_block(new_item);
	if (right->addr_in) addr_tree_remove_block(right);
	new_item->size += right->size;
	new_item->next = right->next;
	if (right->next) right->next->prev = new_item;
	if (right == tail) tail = new_item;
	Free_Item(right);
	if(!new_item->in) size_tree_insert_block(new_item);
	if(!new_item->addr_in) addr_tree_insert_block(new_item);
	}
	if (!new_item->in) size_tree_insert_block(new_item);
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
static AlloccBlock* find_alloc_record_by_address(uint32 address) {
    AlloccBlock *cur = alloclist;
    while (cur) {
        if (cur->address == address) return cur;
        cur = cur->next;
    }
    return NULL;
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
	root =NULL;
	tail=NULL;
	addr_root = NULL;
	pool_init_nodepool(); pool_init_blockadd(); pool_init_allocpool();
	pool_init_addrpool();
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
	if (Requested_Size == 0) {
		if (Previos_Pointer)
			*Previos_Pointer = NULL;
		return NULL;
	}
	/* first try exact match */
	FreeBlock *blk = size_tree_find_exact(Requested_Size);
	if (blk) {
		if (Previos_Pointer) *Previos_Pointer = blk->prev;
	    return blk;
	 }
	node *maxn = size_find_max(root);
	    if (maxn && maxn->size >= Requested_Size) {
	        FreeBlock *candidate = maxn->block; // first block of that size
	        if (Previos_Pointer) *Previos_Pointer = candidate->prev;
	        return candidate;
	    }

	    /* not found */
	 if (Previos_Pointer) *Previos_Pointer = NULL;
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
	else{ uint32 address=block->address; for(uint32 VA=address;VA<address+rounded_size;VA+=PAGE_SIZE) { get_page((void*)VA); } }
	//cprintf_colored(TEXT_cyan,"\n found block after haep-up or custom fit \n");
	uint32 address=block->address;
	//f8001000
	//cprintf_colored(TEXT_cyan,"\n start address found = %x \n",address);
	uint32 sizeleft=block->size-rounded_size;
	//size=4194304 remain 1024
	//cprintf_colored(TEXT_cyan,"\n total size = %u and size remain = %u \n",block->size,sizeleft);
	if(sizeleft>0)
	{
		size_tree_remove_block(block);
		if(block->addr_in) addr_tree_remove_block(block);

		block->address+=rounded_size;
		//new start=f8401000 =4164947968   size=1024
		//cprintf_colored(TEXT_cyan,"\n new start address if take page from block = %x   in numbers = %u \n",block->address,block->address);
		block->size=sizeleft;
		//cprintf_colored(TEXT_cyan,"\n new size for block= %x    in numbers = %u\n",block->size,block->size);
		size_tree_insert_block(block);
		if(!block->addr_in) addr_tree_insert_block(block);
	}
	else {
		//cprintf_colored(TEXT_cyan,"\n exact fit found so remove the item \n");
		 size_tree_remove_block(block);
		 if(block->addr_in) addr_tree_remove_block(block);
		 if(block==tail)
			 tail=previos;
		if(previos)
			previos->next=block->next;
		else
			list=block->next;
		if(block->next)
			block->next->prev=previos;
		if(!list)
			tail=NULL;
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
			if(current->in) size_tree_remove_block(current);
			if(temp->in) size_tree_remove_block(temp);
			if(current->addr_in) addr_tree_remove_block(current);
			if(temp->addr_in) addr_tree_remove_block(temp);
			current->size+=temp->size;
			current->next=temp->next;
			if (temp->next) temp->next->prev = current;
			//cprintf_colored(TEXT_cyan,"\n enter free function\n");
			Free_Item(temp);
			if(!current->in) size_tree_insert_block(current);
			if(!current->addr_in) addr_tree_insert_block(current);
			//cprintf_colored(TEXT_cyan,"\n current address = %u\n",current->address);
		}
		else current=current->next;
	}

}
static void Heap_Down(){
	if(!list)
		return;
	while (tail &&(tail->address +tail->size == kheapPageAllocBreak)){
		FreeBlock* cur=tail;
		if(cur->in)
			size_tree_remove_block(cur);
		if(cur->addr_in) addr_tree_remove_block(cur);
		uint32 start = cur->address;
		uint32 end = cur->address+cur->size;
		for(uint32 va=start;va<end;va+=PAGE_SIZE){
			return_page((void*)va);
		}
		kheapPageAllocBreak=cur->address;
		tail=cur->prev;
		if(tail){
			tail->next = NULL;
		}
		else
			list =NULL;
		Free_Item(cur);
	}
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
			if(start+allocated!=kheapPageAllocBreak)
				for(uint32 i=start;i<start+allocated;i+=PAGE_SIZE){
					return_page((void*)i);
				}

			 insert_block(start,allocated);
			// merge_blocks();
			 if(start+allocated==kheapPageAllocBreak)
				 Heap_Down();
			 return;
		}


	}
	//Comment the following line
	panic("kfree(): Invalid Address!!");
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
	uint32 virtual=(uint32)virtual_address;
	if(virtual_address==NULL){
		if(new_size==0)
			return NULL;
		if(new_size<=DYN_ALLOC_MAX_BLOCK_SIZE)
			return realloc_block(virtual_address,new_size);
		if(new_size>DYN_ALLOC_MAX_BLOCK_SIZE)
			return kmalloc(new_size);
	}
	else if((virtual>=KERNEL_HEAP_START && virtual<=dynAllocEnd))
	{
		uint32 old_size=get_block_size(virtual_address);
			if(old_size==0)
					return NULL;
		if(new_size>DYN_ALLOC_MAX_BLOCK_SIZE){
			void* new_va=kmalloc(new_size);
			if(!new_va) return NULL;
			uint32 copy;
			if(old_size<new_size)
				copy=old_size;
			else copy=new_size;
			memcpy(new_va,virtual_address,copy);
			free_block(virtual_address);
			return new_va;
			}
		return realloc_block(virtual_address,new_size);
	}
	else if(virtual>=kheapPageAllocStart&&virtual<kheapPageAllocBreak)
	{
		if(new_size==0){
			kfree(virtual_address);
			return NULL;
		}

		uint32 start=ROUNDDOWN(virtual,PAGE_SIZE);
		AlloccBlock*blk=find_alloc_record_by_address(start);
		if(!blk)
			return NULL;
		uint32 old_size=blk->size;
		uint32 old_round=old_size;
		uint32 new_round=ROUNDUP(new_size,PAGE_SIZE);

		if (new_size<=DYN_ALLOC_MAX_BLOCK_SIZE){
			void* new_va=alloc_block(new_size);
			if(!new_va) return NULL;
			uint32 copy;
			if(old_size<new_size)
				copy=old_size;
			else copy=new_size;
			memcpy(new_va,virtual_address,copy);
			kfree(virtual_address);
			return new_va;
		}
		if(new_round==old_round)
			return virtual_address;
		//shrink
		 if (new_round < old_round)
		 {
		    /* Remove old record and insert new one */
		    (void) remove_alloc_record_by_address(start); /* removes record */
		    uint32 free_start = start + new_round;
		    uint32 free_size = old_round - new_round;
		    /* If freeing top-of-heap region, do not unmap here; Heap_Down will handle it */
		     if (free_start + free_size != kheapPageAllocBreak) {
		        for (uint32 va = free_start; va < free_start + free_size; va += PAGE_SIZE) return_page((void*)va);
		      }
		      insert_block(free_start, free_size);
		      insert_alloc_record(start, new_round);
		      if (free_start + free_size == kheapPageAllocBreak) Heap_Down();
		      return virtual_address;
		  }
		 //extend
		 uint32 need = new_round - old_round;
		 FreeBlock *neighbor = find_freeblock_by_address(start + old_round);
		 if (neighbor && neighbor->size >= need) {
			 /* consume from neighbor */
		     size_tree_remove_block(neighbor);
		     if (neighbor->addr_in) addr_tree_remove_block(neighbor);
		      if (neighbor->size == need)
		      {
		         /* remove neighbor from list */
		         FreeBlock *nprev = neighbor->prev;
		         FreeBlock *nnext = neighbor->next;
		         if (nprev) nprev->next = nnext; else list = nnext;
		         if (nnext) nnext->prev = nprev; else tail = nprev;
		          Free_Item(neighbor);
		       }
		      else
		      {
		         /* shrink neighbor */
		         neighbor->address += need;
		         neighbor->size -= need;
		         size_tree_insert_block(neighbor);
		         addr_tree_insert_block(neighbor);
		       }
		       for (uint32 va = start + old_round; va < start + new_round; va += PAGE_SIZE) get_page((void*)va);
		        /* update alloc record (remove and insert new) */
		        (void) remove_alloc_record_by_address(start);
		        insert_alloc_record(start, new_round);
		        return virtual_address;
		        }

		        /* Fallback: allocate new block, copy, free old */
		        void *nptr = kmalloc(new_size);
		        if (!nptr) return NULL;
		        /* copy min(old_size, new_size) */
		        uint32 to_copy = (old_size < new_size) ? old_size : new_size;
		        memcpy(nptr, virtual_address, to_copy);
		        kfree(virtual_address);
	 return nptr;
	}
	//Comment the following line
	//panic("krealloc() invalid address...!!");
	return NULL;
}


