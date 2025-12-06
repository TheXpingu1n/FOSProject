#include "kheap.h"
#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include <kern/conc/sleeplock.h>
#include <kern/proc/user_environment.h>
#include <kern/mem/memory_manager.h>
#include "../conc/kspinlock.h"
#include <inc/string.h>
struct kspinlock lock;
//name variable structs and lists and roots each word start with capital and no '_' and members in small and function each word start with capital using '_'
//any function for tree contain parameter type bool 0 for size 1 for address
//structs code
//1 FreeArea under the break
typedef struct FreeArea
{
	uint32 address;
	uint32 size;
	struct FreeArea* next_size;
	int size_in;
	int address_in;
}FreeArea;
// 2 SizeNode in sizetree to store and find area in FreeArea by size
typedef struct SizeNode{
	uint32 size;
	FreeArea* area;
	struct SizeNode *left,*right;
	int level;
}SizeNode;
//3 AllocateArea store in it after kmalloc to find the needed addr in kfree
typedef struct AllocArea
{
	bool b;
	int size_in;
	int address_in;
	uint32 address;
	uint32 size;
}AllocArea;
//4 addressnode in address tree to store and find area in AllocArea by address
typedef struct AddressNode {
	uint32 address;
	FreeArea* area;
	struct AddressNode *left, *right;
	int level;
} AddressNode;

typedef struct AllocAddressNode{
	uint32 address;
	AllocArea* area;
	struct AllocAddressNode *left,*right;
	int level;
}AllocAddressNode;
//initial lists and roots
static SizeNode *SizeRoot;
static AddressNode *AddressRoot;
static AllocAddressNode* AllocAddressRoot;


// AVL Node Functions 1)return the level for the node 2)update node level 3)rotate left or right 4)balance the tree 5)Find Node 6)Find most right node (Max_Size)
// 7)insert and remove node 8) Creat_Node  9)Tree Insert and Remove
static int Node_Level(void *n,int b)
{
	if(b==0){
		SizeNode*node=(SizeNode*)n;
		if(node!=NULL){
			return node->level;
		}
		else return 0;
	}
	else if(b==1){
		AddressNode* node=(AddressNode*)n;
		if(node!=NULL)
			return node->level;
		else return 0;
	}
	else if(b==2){
		AllocAddressNode* node=(AllocAddressNode*)n;
		if(node!=NULL)
			return node->level;
		else return 0;
	}
	return 0;
}
static void Update_Level(void *n,int b){
	if(b==0){
		SizeNode* node=(SizeNode*)n;
		if(node){
			if(Node_Level((void*)node->left,b)>Node_Level((void*)node->right,b))
				node->level=1+(Node_Level((void*)node->left,b));
			else
				node->level=1+(Node_Level((void*)node->right,b));
		}
	}
	else if(b==1){
		AddressNode* node=(AddressNode*)n;
		if(node){
			if(Node_Level((void*)node->left,b)>Node_Level((void*)node->right,b))
				node->level=1+(Node_Level((void*)node->left,b));
			else
				node->level=1+(Node_Level((void*)node->right,b));
		}
	}
	else if(b==2){
		AllocAddressNode *node=(AllocAddressNode*)n;
		if(node!=NULL){
			if(Node_Level((void*)node->left,b)>Node_Level((void*)node->right,b))
				node->level=1+(Node_Level((void*)node->left,b));
			else
				node->level=1+(Node_Level((void*)node->right,b));
		}
	}
}
static void* Rotate_Yamen(void *node,int b){
	if(b==0){
		SizeNode*y=(SizeNode*)node;
		SizeNode *x = y->left;
		SizeNode *temp = x->right;
		x->right = y;
		y->left = temp;
		Update_Level((void*)y,b);
		Update_Level((void*)x,b);
		return (void*)x;
	}
	else if(b==1){
		AddressNode*y=(AddressNode*)node;
		AddressNode *x = y->left;
		AddressNode *temp = x->right;
		x->right = y;
		y->left = temp;
		Update_Level((void*)y,b);
		Update_Level((void*)x,b);
		return (void*)x;
	}
	else if(b==2){
		AllocAddressNode*y=(AllocAddressNode*)node;
		AllocAddressNode* x=y->left;
		AllocAddressNode*temp=x->right;
		x->right=y;
		y->left=temp;
		Update_Level((void*)y,b);
		Update_Level((void*)x,b);
		return(void*)x;
	}
	return NULL;
}
static void* Rotate_Yasar(void *node,int b){
	if(b==0){
		SizeNode*x=(SizeNode*)node;
		SizeNode *y = x->right;
		SizeNode *temp = y->left;
		y->left = x;
		x->right = temp;
		Update_Level((void*)x,b);
		Update_Level((void*)y,b);
		return (void*)y;
	}
	else if(b==1){
		AddressNode*x=(AddressNode*)node;
		AddressNode *y = x->right;
		AddressNode *temp = y->left;
		y->left = x;
		x->right = temp;
		Update_Level((void*)x,b);
		Update_Level((void*)y,b);
		return (void*)y;
	}
	else if(b==2){
		AllocAddressNode*x=(AllocAddressNode*)node;
		AllocAddressNode*y=x->right;
		AllocAddressNode*temp=y->left;
		x->right=temp;
		y->left=x;
		Update_Level((void*)x,b);
		Update_Level((void*)y,b);
		return(void*)y;
	}
	return NULL;
}
static void* AVL(void *node,int b){
	if(b==0){
		SizeNode*n=(SizeNode*)node;
		if(!n) return NULL;
		Update_Level(node,b);
		int diff = Node_Level((void*)n->left,b) - Node_Level((void*)n->right,b);
		if (diff > 1){
			if (Node_Level((void*)n->left->left,b) < Node_Level((void*)n->left->right,b))
				n->left = (SizeNode*)Rotate_Yasar((void*)n->left,b);
			return Rotate_Yamen((void*)n,b);
		}
		if (diff < -1){
			if (Node_Level((void*)n->right->right,b) < Node_Level((void*)n->right->left,b))
				n->right = (SizeNode*)Rotate_Yamen((void*)n->right,b);
			return Rotate_Yasar((void*)n,b);
		}
		return (void*)n;
	}
	else if(b==1)
	{
		AddressNode*n=(AddressNode*)node;
		if(!n) return NULL;
		Update_Level(node,b);
		int diff = Node_Level((void*)n->left,b) - Node_Level((void*)n->right,b);
		if (diff > 1){
			if (Node_Level((void*)n->left->left,b) < Node_Level((void*)n->left->right,b))
				n->left =(AddressNode*) Rotate_Yasar((void*)n->left,b);
				return Rotate_Yamen((void*)n,b);
			}
			if (diff < -1){
				if (Node_Level((void*)n->right->right,b) < Node_Level((void*)n->right->left,b))
					n->right = (AddressNode*)Rotate_Yamen((void*)n->right,b);
					return Rotate_Yasar((void*)n,b);
				}
		return (void*)n;
	}
	else if(b==2){
		AllocAddressNode*n=(AllocAddressNode*)node;
		if(!n) return NULL;
		Update_Level(node,b);
		int diff = Node_Level((void*)n->left,b) - Node_Level((void*)n->right,b);
		if (diff > 1){
			if (Node_Level((void*)n->left->left,b) < Node_Level((void*)n->left->right,b))
				n->left =(AllocAddressNode*) Rotate_Yasar((void*)n->left,b);
				return Rotate_Yamen((void*)n,b);
			}
			if (diff < -1){
				if (Node_Level((void*)n->right->right,b) < Node_Level((void*)n->right->left,b))
					n->right = (AllocAddressNode*)Rotate_Yamen((void*)n->right,b);
					return Rotate_Yasar((void*)n,b);
				}
		return (void*)n;
	}
	return NULL;
}

static void* Find_Node(void *r, uint32 key,int b){
	if(b==0){
		SizeNode *cur = (SizeNode*)r;
		while(cur){
			if (key < cur->size) cur = cur->left;
			else if (key > cur->size) cur = cur->right;
			else return (void*)cur;
		}
    return NULL;
	}
	else if(b==1){
		AddressNode *cur = (AddressNode*)r;
		while(cur){
			if (key < cur->address)
				cur = cur->left;
			else if (key > cur->address)
				cur = cur->right;
			else return (void*)cur;
		}
		return NULL;
	}
	else if(b==2){
		AllocAddressNode *cur=(AllocAddressNode*)r;
		while(cur){
			if (key < cur->address)
				cur = cur->left;
			else if (key > cur->address)
				cur = cur->right;
			else return (void*)cur;
		}
		return NULL;
	}
	return NULL;
}

static void* Insert_Node(void *root, void *node,int b){
	if(b==0){
		SizeNode* r=(SizeNode*)root;
		SizeNode* n=(SizeNode*)node;
		if (!r) return node;
		if (n->size < r->size) r->left = (SizeNode*)Insert_Node((void*)r->left, (void*)n,b);
		else r->right = (SizeNode*)Insert_Node((void*)r->right, (void*)n,b);
		return AVL((void*)r,b);
	}
	else if(b==1){
		AddressNode*r=(AddressNode*)root;
		AddressNode*n=(AddressNode*)node;
		if(!r) return node;
		if (n->address < r->address) r->left = (AddressNode*)Insert_Node((void*)r->left,(void*) n,b);
		else r->right = (AddressNode*)Insert_Node((void*)r->right, (void*)n,b);
		return AVL((void*)r,b);
	}
	else if(b==2){
		AllocAddressNode*r=(AllocAddressNode*)root;
		AllocAddressNode*n=(AllocAddressNode*)node;
		if(!r) return node;
		if(n->address<r->address) r->left=(AllocAddressNode*)Insert_Node((void*)r->left,(void*)n,b);
		else r->right=(AllocAddressNode*)Insert_Node((void*)r->right,(void*)n,b);
		return AVL((void*)r,b);
	}
	return NULL;
}
static void* Remove_Node(void *root, uint32 key,int b){
	if(b==0){
		SizeNode* r=(SizeNode*)root;
		if (!r) return NULL;
		if (key < r->size) r->left = (SizeNode*)Remove_Node((void*)r->left, key,b);
		else if (key > r->size) r->right =(SizeNode*) Remove_Node((void*)r->right, key,b);
		else {
			if (!r->left || !r->right){
				SizeNode*temp;
				if(r->left)
					temp=r->left;
				else temp=r->right;
            free_block((void*)r);
            return (void*)temp;
        } else {
            SizeNode *temp = r->right;
            while (temp->left)
            	temp = temp->left;
            r->size = temp->size;
            r->area = temp->area;
            r->right = (SizeNode*)Remove_Node((void*)r->right, temp->size,b);
        }
    }
    return AVL((void*)r,b);
	}
	else if(b==1){
		AddressNode* r=(AddressNode*)root;
		if(!r) return NULL;
		if (key < r->address)
			r->left = (AddressNode*)Remove_Node((void*)r->left, key,b);
		else if (key > r->address)
			r->right = (AddressNode*)Remove_Node((void*)r->right, key,b);
		else {
			if(!r->left || !r->right){
				AddressNode*temp;
				if(r->left)
					temp=r->left;
				else temp=r->right;
				free_block((void*)r);
				return(void*) temp;
			} else {
				AddressNode *temp = r->right;
				while(temp->left)
					temp = temp->left;
				r->address = temp->address;
				r->area = temp->area;
				r->right = (AddressNode*)Remove_Node((void*)r->right, temp->address,b);
			}
		}
		return AVL((void*)r,b);
	}
	else if(b==2){
		AllocAddressNode*r=(AllocAddressNode*)root;
		if(!r) return NULL;
		if (key < r->address)
			r->left = (AllocAddressNode*)Remove_Node((void*)r->left, key,b);
		else if (key > r->address)
			r->right = (AllocAddressNode*)Remove_Node((void*)r->right, key,b);
		else {
			if(!r->left || !r->right){
				AllocAddressNode*temp;
				if(r->left)
					temp=r->left;
				else temp=r->right;
				free_block((void*)r);
				return(void*) temp;
			}
			else {
				AllocAddressNode *temp = r->right;
				while(temp->left)
					temp = temp->left;
				r->address = temp->address;
				r->area = temp->area;
				r->right = (AllocAddressNode*)Remove_Node((void*)r->right, temp->address,b);
			}
		}
		return AVL((void*)r,b);
	}
	return NULL;
}
static void* Creat_Node( void *a,int b){
	if(b==0){
		SizeNode *n = (SizeNode*)alloc_block(sizeof(SizeNode));
		if(n==NULL)
			return NULL;
		FreeArea*Area=(FreeArea*)a;
		n->size = Area->size;
		n->area = Area;
		n->left =NULL;
		n->right = NULL;
		n->level = 1;
		return (void*)n;
	}
	else if(b==1){
		AddressNode *n = (AddressNode*)alloc_block(sizeof(AddressNode));
		if(n==NULL)
			return NULL;
		FreeArea*Area=(FreeArea*)a;
		n->address = Area->address;
		n->area = Area;
		n->left =NULL;
		n->right = NULL;
		n->level = 1;
		return (void*)n;
	}
	else if(b==2){
		AllocAddressNode*n=(AllocAddressNode*)alloc_block(sizeof(AllocAddressNode));
		if(n==NULL)
			return NULL;
		AllocArea*Area=(AllocArea*)a;
		n->address=Area->address;
		n->area=Area;
		n->left=NULL;
		n->right=NULL;
		n->level=1;
		return (void*)n;
	}
	return NULL;
}

static void Tree_Insert_Area(void *a,int b){
	if(b==0){
		FreeArea*Area=(FreeArea*)a;
		if(!Area)
			return;
		if (Area->size_in)
			return;
		SizeNode *n = (SizeNode*)Find_Node((void*)SizeRoot, Area->size,b);
		if (n){
			Area->next_size = n->area;
			n->area = Area;
			Area->size_in = 1;
			return;
    	}
		Area->next_size = NULL;
		Area->size_in = 1;
		SizeNode *newn = (SizeNode*)Creat_Node((void*)Area,b);
		SizeRoot =(SizeNode*) Insert_Node((void*)SizeRoot,(void*) newn,b);
	}
	else if(b==1){
		FreeArea*Area=(FreeArea*)a;
		if(!Area) return;
		if (Area->address_in) return;
		AddressNode *n = (AddressNode*)Creat_Node((void*)Area,b);
		AddressRoot =(AddressNode*) Insert_Node((void*)AddressRoot, (void*)n,b);
		Area->address_in = 1;
	}
	else{
		 AllocArea *Area =(AllocArea*)a;
		 if(!Area) return;
		 AllocAddressNode *newn=(AllocAddressNode*)Creat_Node((void*)Area,b);
		    if(newn==NULL){
		    	return;
		    }
		    AllocAddressRoot=(AllocAddressNode*)Insert_Node((void*)AllocAddressRoot,(void*)newn,b);
	}
}

static uint32 Tree_Remove_Area(void *a,int b){
	if(b==0){
		FreeArea*Area=(FreeArea*)a;
		if (!Area || !Area->size_in) return 0;
		SizeNode *n = (SizeNode*)Find_Node((void*)SizeRoot, Area->size,b);
		if (!n) {
			Area->size_in = 0;
			Area->next_size = NULL;
			return 0;
		}
		FreeArea *cur = n->area, *prev = NULL;
		while (cur){
			if (cur == Area){
				if (prev) prev->next_size = cur->next_size;
				else n->area = cur->next_size;
				cur->next_size = NULL;
				cur->size_in = 0;
				break;
			}
			prev = cur;
			cur = cur->next_size;
		}
		if (!n->area){
			SizeRoot = (SizeNode*)Remove_Node((void*)SizeRoot, n->size,b);
		}
		return Area->size;
	}
	else if(b==1){
		FreeArea*Area=(FreeArea*)a;
		if(!Area || !Area->address_in) return 0;
		AddressRoot = (AddressNode*)Remove_Node((void*)AddressRoot, Area->address,b);
		Area->address_in = 0;
		return Area->size;
	}
	else{
		AllocArea*Area=(AllocArea*)a;
		if(!Area)
			return 0;
		uint32 size=Area->size;
		AllocAddressRoot=(AllocAddressNode*)Remove_Node((void*)AllocAddressRoot,Area->address,b);
		free_block((void*)Area);
		return size;
	}
	return 0;
}

static FreeArea* Custom_Fit(uint32 requested){
	if(requested==0)
		return NULL;
    SizeNode *n = (SizeNode*)Find_Node((void*)SizeRoot,requested,0);
    if (n)	return n->area;
    if(SizeRoot!=NULL){
    	SizeNode*MaxN=SizeRoot;
    	while(MaxN->right)
    		MaxN=MaxN->right;
    	if ( MaxN->size >= requested){
    		return MaxN->area;
    	}
    }
    return NULL;
}
static void* Tree_Find_Prev_Addr(uint32 address,bool b){
	if(b==0){
		AddressNode *cur = AddressRoot;
		AddressNode *end = NULL;
		while(cur){
			if (address <= cur->address)
				cur = cur->left;
			else {
				end = cur;
				cur = cur->right;
			}
		}
		if(end!=NULL)
			return (void*) end->area;
	}
	else {
		AllocAddressNode* cur=AllocAddressRoot;
		AllocAddressNode* end=NULL;
		while(cur){
			if(address<=cur->address){
				cur=cur->left;
			}
			else{
				end=cur;
				cur=cur->right;
			}
		}
		if(end !=NULL)
			return (void*)end->area;
	}
	return NULL;

}
static void* Tree_Find_Next_Addr(uint32 address,bool b){
	if(b==0){
		AddressNode *cur = AddressRoot;
		AddressNode *end = NULL;
		while(cur)
		{
			if (address >= cur->address)
				cur = cur->right;
			else {
				end = cur;
				cur = cur->left;
			}
		}
		if(end!=NULL)
			return (void*) end->area;
	}
	else {
			AllocAddressNode* cur=AllocAddressRoot;
			AllocAddressNode* end=NULL;
			while(cur){
				if(address>=cur->address){
					cur=cur->right;
				}
				else{
					end=cur;
					cur=cur->left;
				}
			}
			if(end !=NULL)
				return (void*)end->area;
		}
	return NULL;
}

static void Insert_Area(uint32 address,uint32 size)
 {
	if(size==0) return;
	FreeArea *new_item=(FreeArea*)alloc_block(sizeof(FreeArea));
	if(!new_item) return;
	new_item->address = address;
	new_item->size = size;
	new_item->address_in=0;
	new_item->next_size=NULL;
	new_item->size_in=0;
	//merge
	FreeArea *left = (FreeArea*)Tree_Find_Prev_Addr(address,0);
	if (left && (left->address + left->size == new_item->address))
	{
		if (left->size_in)
			Tree_Remove_Area(left,0);
		if (left->address_in)
			Tree_Remove_Area(left,1);
		left->size += new_item->size;
		free_block((void*)new_item);
		new_item = left;
	}
	else{
		Tree_Insert_Area((void*)new_item,1);
		new_item->address_in=1;
	}

	FreeArea *right = (FreeArea*)Tree_Find_Next_Addr(new_item->address,0);
	if (right && (new_item->address + new_item->size == right->address))
	{
		if (right->size_in)
			Tree_Remove_Area(right,0);
		if (right->address_in)
			Tree_Remove_Area(right,1);
		new_item->size += right->size;
		free_block((void*)right);
	}

	if (!new_item->size_in){
		Tree_Insert_Area((void*)new_item,0);
		new_item->size_in=1;
	}
	if(!new_item->address_in){
		Tree_Insert_Area((void*)new_item,1);
		new_item->address_in=1;
	}
	return;
 }

void kheap_init()
{ //==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	initialize_dynamic_allocator(KERNEL_HEAP_START, KERNEL_HEAP_START + DYN_ALLOC_MAX_SIZE);
	init_kspinlock(&lock,"kernelHeapLock");
	set_kheap_strategy(KHP_PLACE_CUSTOMFIT);
	kheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
	kheapPageAllocBreak = kheapPageAllocStart;
	SizeRoot = NULL;
	AddressRoot = NULL;
	AllocAddressRoot=NULL;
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

static int Heap_Up(uint32 bytes)
{
	if(bytes==0)
		return 0;
	uint32 Start=kheapPageAllocBreak;
	uint32 End;
	if(KERNEL_HEAP_MAX-Start<bytes)
		return 0;
	End=Start+bytes;
	for(uint32 VA=Start;VA<End;VA+=PAGE_SIZE)
	{
		get_page((void*)VA);
	}
	Insert_Area(Start, bytes);
	kheapPageAllocBreak=End;
	return bytes;
}
void* kmalloc(unsigned int size)
{
	acquire_kspinlock(&lock);
	if(size==0)
	{
		release_kspinlock(&lock);
		return NULL;
	}

	if (size <= DYN_ALLOC_MAX_BLOCK_SIZE)
	{
		release_kspinlock(&lock);
		return alloc_block(size);
	}
	int allocated;
	uint32 rounded=ROUNDUP(size,PAGE_SIZE);

	FreeArea *block=Custom_Fit(rounded);
	if(!block)
	{
		 allocated=Heap_Up(rounded);
		if(allocated==0)
		{
			release_kspinlock(&lock);
			return NULL;
		}
		block = Custom_Fit(rounded);
		if (!block)
		{
			release_kspinlock(&lock);
			return NULL;
		}
	}
	else{
		uint32 address=block->address;
		for(uint32 VA=address;VA<address+rounded;VA+=PAGE_SIZE) { get_page((void*)VA); }
	}
	AllocAddressNode *n=( AllocAddressNode*)Find_Node((void*)AllocAddressRoot,block->address,2);
	if(n!=NULL)
		{
		release_kspinlock(&lock);
		return NULL;
		}

	uint32 address=block->address;
	uint32 sizeleft=block->size-rounded;
	if(sizeleft>0)
	{
		Tree_Remove_Area(block,0);
		if(block->address_in)
			Tree_Remove_Area(block,1);
		block->address+=rounded;
		block->size=sizeleft;
		Tree_Insert_Area((void*)block,0);
		if(!block->address_in)
			Tree_Insert_Area((void*)block,1);
	}
	else {
		Tree_Remove_Area(block,0);
		if(block->address_in)
			Tree_Remove_Area(block,1);
		free_block((void*)block);
	}
	AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
	if(Area==NULL)
	{
		release_kspinlock(&lock);
		return NULL;
	}
	Area->address=address;
	Area->size=rounded;
	Tree_Insert_Area((void*)Area,2);

	release_kspinlock(&lock);
	return (void*)address;

}


	//Comment the following line
	//kpanic_into_prompt("kmalloc() is not implemented yet...!!");

	//TODO: [PROJECT'25.BONUS#3] FAST PAGE ALLOCATOR


//=================================
// [2] FREE SPACE FROM KERNEL HEAP:
//=================================
//if can use function to sure is-mapped
static void Heap_Down(){
	FreeArea* cur = (FreeArea*)Tree_Find_Prev_Addr(kheapPageAllocBreak,0);
	while (cur){
		if(cur->address+cur->size!=kheapPageAllocBreak)
			break;
		if(cur->size_in)
			Tree_Remove_Area(cur,0);
		if(cur->address_in)
			Tree_Remove_Area(cur,1);
		uint32 start = cur->address;
		uint32 end = cur->address+cur->size;
		for(uint32 va=start;va<end;va+=PAGE_SIZE){
			return_page((void*)va);
		}
		kheapPageAllocBreak=start;
		free_block((void*)cur);
		cur=(FreeArea*)Tree_Find_Prev_Addr(kheapPageAllocBreak,0);
	}
}

void kfree(void* virtual_address)
{
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #2 kfree
	//Your code is here
	acquire_kspinlock(&lock);
	uint32 virtual=ROUNDDOWN((uint32)virtual_address,PAGE_SIZE);
	if(virtual_address==NULL)
	{
		release_kspinlock(&lock);
		panic("VA is null \n");
	}
	if(virtual>=dynAllocStart&&virtual<dynAllocEnd){
		free_block(virtual_address);
		release_kspinlock(&lock);
		return;
	}
	if(virtual>=kheapPageAllocStart&&virtual<kheapPageAllocBreak)
	{
		uint32 start=ROUNDDOWN(virtual,PAGE_SIZE);
		AllocAddressNode *node =(AllocAddressNode*)Find_Node(AllocAddressRoot, start, 2);
		if(!node)
			{
			release_kspinlock(&lock);
			panic("elimamo Ali");
			}
		uint32 allocated=Tree_Remove_Area(node->area,2);
		if(allocated>0){
			if(start+allocated!=kheapPageAllocBreak)
				for(uint32 i=start;i<start+allocated;i+=PAGE_SIZE){
					return_page((void*)i);
				}
			Insert_Area(start,allocated);
			if(start+allocated==kheapPageAllocBreak)
				 Heap_Down();

			release_kspinlock(&lock);
			 return;
		}
	}
	//Comment the following line
	release_kspinlock(&lock);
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
	acquire_kspinlock(&lock);
	uint32 virtual=(uint32)virtual_address;
	if(virtual_address==NULL)
	{
		if(new_size==0)
		{
			release_kspinlock(&lock);
			panic("no size and no address \n");
		}
		release_kspinlock(&lock);
		return kmalloc(new_size);
	}
	if(new_size==0)
	{
		release_kspinlock(&lock);
		kfree(virtual_address);
		return NULL;
	}
	release_kspinlock(&lock);

	if((virtual>=dynAllocStart && virtual<dynAllocEnd))
	{
		acquire_kspinlock(&lock);
		uint32 old_size=get_block_size(virtual_address);
		if(old_size==0)
		{
			release_kspinlock(&lock);
			return NULL;
		}
		release_kspinlock(&lock);

		if(new_size>DYN_ALLOC_MAX_BLOCK_SIZE)
		{
			void* new_va=kmalloc(new_size);
			acquire_kspinlock(&lock);
			if(new_va==NULL)
			{
				release_kspinlock(&lock);
				return NULL;
			}

			memcpy(new_va,virtual_address,old_size);
			free_block(virtual_address);
			release_kspinlock(&lock);
			return new_va;
		}

		return realloc_block(virtual_address,new_size);
	}

	if(virtual>=kheapPageAllocStart&&virtual<kheapPageAllocBreak)
	{
		if(new_size<=DYN_ALLOC_MAX_BLOCK_SIZE){
			acquire_kspinlock(&lock);
			void* new_va=alloc_block(new_size);
			if(new_va==NULL)
			{
				release_kspinlock(&lock);
				return NULL;
			}
			memcpy(new_va,virtual_address,new_size);
			release_kspinlock(&lock);
			kfree(virtual_address);
			return new_va;
		}
		//shrink
		else
		{
			acquire_kspinlock(&lock);
			uint32 start=ROUNDDOWN(virtual,PAGE_SIZE);
			AllocAddressNode *node =(AllocAddressNode*)Find_Node(AllocAddressRoot, start, 2);
			if(!node||!node->area)
				{
				release_kspinlock(&lock);
				return NULL;
				}
			uint32 old_size=node->area->size;
			uint32 old_round=old_size;
			uint32 new_round=ROUNDUP(new_size,PAGE_SIZE);
			if(new_round==old_round)
			{
				release_kspinlock(&lock);
				return virtual_address;
			}

			//shrink
			if (new_round < old_round)
			{
				Tree_Remove_Area(node->area,2);
				uint32 free_start = start + new_round;
				uint32 free_size = old_round - new_round;
				if (free_start + free_size != kheapPageAllocBreak) {
					for (uint32 va = free_start; va < free_start + free_size; va += PAGE_SIZE) return_page((void*)va);
				}
				Insert_Area(free_start, free_size);
				AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
		      	if(Area==NULL)
		      		{
		      		release_kspinlock(&lock);
		      		return NULL;
		      		}
		      	Area->address=start;
		      	Area->size=new_round;
		      	Tree_Insert_Area((void*)Area,2);
		      	if (free_start + free_size == kheapPageAllocBreak) Heap_Down();
		      	release_kspinlock(&lock);
		      	return virtual_address;
			}

			//extend
			else
			{
				uint32 need = new_round - old_round;
				AddressNode *n = (AddressNode*)Find_Node(AddressRoot,start + old_round,1);
				FreeArea*Area=n->area;
				if (Area && Area->size >= need)
				{
					Tree_Remove_Area(Area,0);
					if (Area->address_in)
						Tree_Remove_Area(Area,1);
					if (Area->size == need)
						free_block(Area);
				else
				{
					Area->address += need;
					Area->size -= need;
					Tree_Insert_Area((void*)Area,0);
					Tree_Insert_Area((void*)Area,1);
				}
				for (uint32 va = start + old_round; va < start + new_round; va += PAGE_SIZE) get_page((void*)va);
		        Tree_Remove_Area(node->area,2);
		        AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
		        if(Area==NULL)
		        	{
		        	release_kspinlock(&lock);
		        	return NULL;
		        	}
		        Area->address=start;
		        Area->size=new_round;
		        Tree_Insert_Area((void*)Area,2);
		        release_kspinlock(&lock);
		        return virtual_address;
		    }
			release_kspinlock(&lock);
			void *new_va = kmalloc(new_size);
			acquire_kspinlock(&lock);
			if (new_va==NULL)
			{
				release_kspinlock(&lock);
				return NULL;
			}
			//
		    uint32 copy;
		    if(old_size < new_size)
		    	copy= old_size ;
			else copy= new_size;
		    memcpy(new_va, virtual_address, copy);
		    release_kspinlock(&lock);
		    kfree(virtual_address);
		    return new_va;
		}
		}
	}
	//Comment the following line
	//panic("krealloc() invalid address...!!");
	return NULL;
}



