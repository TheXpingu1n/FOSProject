#include <inc/lib.h>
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

static FreeArea* Tree_Find_Prev_Addr(uint32 address){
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
		return end->area;
	return NULL;
}
static FreeArea* Tree_Find_Next_Addr(uint32 address){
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
		return end->area;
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
	FreeArea *left = Tree_Find_Prev_Addr(address);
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

	FreeArea *right = Tree_Find_Next_Addr(new_item->address);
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

static int Heap_Up_user(uint32 bytes) {
    if (bytes == 0) return 0;
    uint32 Start = uheapPageAllocBreak;
    uint32 End;
    if (USER_HEAP_MAX - Start < bytes) return 0;
    End = Start + bytes;
    Insert_Area(Start, bytes);
    uheapPageAllocBreak = End;
    return bytes;
}
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//==============================================
// [1] INITIALIZE USER HEAP:
//==============================================
int __firstTimeFlag = 1;
void uheap_init()
{
	if(__firstTimeFlag)
	{
		initialize_dynamic_allocator(USER_HEAP_START, USER_HEAP_START + DYN_ALLOC_MAX_SIZE);
		uheapPlaceStrategy = sys_get_uheap_strategy();
		uheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
		uheapPageAllocBreak = uheapPageAllocStart;
		SizeRoot = NULL;
		AddressRoot = NULL;
		AllocAddressRoot=NULL;
		__firstTimeFlag = 0;
	}
}

//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va)
{
	int ret = __sys_allocate_page(ROUNDDOWN(va, PAGE_SIZE), PERM_USER|PERM_WRITEABLE|PERM_UHPAGE);
	if (ret < 0)
		panic("get_page() in user: failed to allocate page from the kernel");
	return 0;
}

//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va)
{
	int ret = __sys_unmap_frame(ROUNDDOWN((uint32)va, PAGE_SIZE));
	if (ret < 0)
		panic("return_page() in user: failed to return a page to the kernel");
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=================================
// [1] ALLOCATE SPACE IN USER HEAP:
//=================================
void* malloc(uint32 size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'25.IM#2] USER HEAP - #1 malloc
	//Your code is here
	//Comment the following line
	//panic("malloc() is not implemented yet...!!");
	if(size<=DYN_ALLOC_MAX_BLOCK_SIZE){
		return alloc_block(size);
	}
	uint32 rounded=ROUNDUP(size,PAGE_SIZE);
	FreeArea *block=Custom_Fit(rounded);
	if(!block){
		int allocated=Heap_Up_user(rounded);
		if(allocated==0)
			return NULL;
		block=Custom_Fit(rounded);
		if(!block)
			return NULL;
	}

	AllocAddressNode *n=( AllocAddressNode*)Find_Node((void*)AllocAddressRoot,block->address,2);
	if(n!=NULL)return NULL;
	uint32 address=block->address;
	uint32 sizeleft=block->size-rounded;
	if(sizeleft>0){
		Tree_Remove_Area(block,0);
		if(block->address_in)
			Tree_Remove_Area(block,1);
		block->address+=rounded;
		block->size=sizeleft;
		Tree_Insert_Area((void*)block,0);
		if(!block->address_in)
			Tree_Insert_Area((void*)block,1);
	}
	else{
		Tree_Remove_Area(block,0);
		if(block->address_in)
			Tree_Remove_Area(block,1);
		free_block((void*)block);
	}
	sys_allocate_user_mem(address,rounded);
	AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
		if(Area==NULL)return NULL;
	Area->address=address;
	Area->size=rounded;
	Tree_Insert_Area((void*)Area,2);

	return (void*)address;
}

static void Heap_Down_user() {
	FreeArea* cur = Tree_Find_Prev_Addr(uheapPageAllocBreak);
    while (cur)
    {
    	if(cur->address+cur->size!=uheapPageAllocBreak)
    		break;
        if(cur->size_in)
        	Tree_Remove_Area(cur,0);
        if(cur->address_in)
        	Tree_Remove_Area(cur,1);
        uint32 start=cur->address;
        sys_free_user_mem(start,cur->size);
        uheapPageAllocBreak = start;
        free_block((void*)cur);
        cur=Tree_Find_Prev_Addr(uheapPageAllocBreak);
    }
}
//=================================
// [2] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{
	//TODO: [PROJECT'25.IM#2] USER HEAP - #3 free
	//Your code is here
	//Comment the following line
	//panic("free() is not implemented yet...!!");
	if(virtual_address==NULL)
		return;
	uint32 virtual=(uint32)virtual_address;
	if(virtual>=USER_HEAP_START&&virtual<dynAllocEnd){
		free_block(virtual_address);
		return;
	}
	if (virtual >= uheapPageAllocStart && virtual < uheapPageAllocBreak)
	{
		uint32 start = ROUNDDOWN(virtual, PAGE_SIZE);
		AllocAddressNode *node =(AllocAddressNode*)Find_Node(AllocAddressRoot, start, 2);
		if(!node)panic("invalid");
	    uint32 allocated = Tree_Remove_Area(node->area,2);
	    if (allocated > 0) {
	    	if(start+allocated!=uheapPageAllocBreak)
	    	{
	    		sys_free_user_mem(start,allocated);
	    	}
	    	Insert_Area(start, allocated);
	    	if (start + allocated == uheapPageAllocBreak) {
	    		Heap_Down_user();
	    	}
	        return;
	    }
	}
	    panic("invalid address");
}

//=================================
// [3] ALLOCATE SHARED VARIABLE:
//=================================

void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
#if USE_KHEAP
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #2 smalloc
	//Your code is here
	//Comment the following line
	//panic("smalloc() is not implemented yet...!!");
	uint32 round = ROUNDUP(size, PAGE_SIZE);
	if (round ==0) return NULL;
	SizeNode *node = (SizeNode*)Find_Node((void*)SizeRoot, round,0);
	FreeArea *block;
	if(node!=NULL)
		block = node->area;
	else block=NULL;

	if (block == NULL) {
		block = Custom_Fit(round);
	}

	if (block == NULL) {
		int allocated = Heap_Up_user(round);
		if(allocated==0) return NULL;
		SizeNode *node = (SizeNode*)Find_Node((void*)SizeRoot, round,0);
			if(node!=NULL)
				block = node->area;
			else block = Custom_Fit(round);
		if (block == NULL) return NULL;
	}

	AllocAddressNode *n=( AllocAddressNode*)Find_Node((void*)AllocAddressRoot,block->address,2);
	if(n!=NULL)return NULL;
	uint32 addr=block->address;
	uint32 sizeleft=block->size-round;
	if(sizeleft>0){
		Tree_Remove_Area(block,0);
		if(block->address_in)
			Tree_Remove_Area(block,1);
		block->address+=round;
		block->size=sizeleft;
		Tree_Insert_Area((void*)block,0);
		if(block->address_in==0)
			Tree_Insert_Area((void*)block,1);
	}
	else
	{
		Tree_Remove_Area((void*)block, 0);

		if (block->address_in) Tree_Remove_Area((void*)block, 1);

		free_block((void*)block);
	}

	int shr = sys_create_shared_object(sharedVarName, round, isWritable, (void*)addr);

	if (shr<0)
	{
		Insert_Area(addr, round);
		return NULL;
	}
	AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
	if(Area==NULL){
		Insert_Area(addr,round);
		return NULL;
	}
	Area->address=addr;
	Area->size=round;
	Tree_Insert_Area((void*)Area,2);
	return (void*)addr;

#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//========================================
// [4] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================

void* sget(int32 ownerEnvID, char *sharedVarName)
{
#if USE_KHEAP
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #4 sget
	//Your code is here
	//Comment the following line
	//panic("sget() is not implemented yet...!!");
	if (!sharedVarName) return NULL;

	int size = sys_size_of_shared_object(ownerEnvID, sharedVarName);

	if (size <= 0) return NULL;

	uint32 rounded = ROUNDUP((uint32)size, PAGE_SIZE);
	if (rounded == 0) return NULL;
	SizeNode *node = (SizeNode*)Find_Node((void*)SizeRoot, rounded,0);
	FreeArea *block;
	if(node!=NULL)
		block=node->area;
	else block=NULL;
	if(block==NULL)
		block=Custom_Fit(rounded);
	if (!block) {
			int allocated=Heap_Up_user(rounded);
			if(allocated==0)return NULL;
			node=(SizeNode*)Find_Node((void*)SizeRoot, rounded,0);
			if(node!=NULL)
				block=node->area;
			else block=Custom_Fit(rounded);
			if(!block)
				return NULL;
		}


	uint32 block_start = block->address;
	uint32 block_size = block->size;
	uint32 block_end = block_start + block_size;

	uint32 alloc_start = ROUNDUP(block_start, PAGE_SIZE);
	uint32 alloc_end = alloc_start + rounded;

	uint32 left_size = 0;
	if (alloc_start > block_start)
		left_size = alloc_start - block_start;

	uint32 right_size = 0;
	if (alloc_end < block_end)
		right_size = block_end - alloc_end;

	if (block->size_in) Tree_Remove_Area(block, 0);
	if (block->address_in) Tree_Remove_Area(block, 1);
	free_block((void*)block);

	if (left_size > 0) {
		Insert_Area(block_start, left_size);
	}

	if (right_size > 0) {
		Insert_Area(alloc_end, right_size);
	}
	AllocAddressNode *allocNode = (AllocAddressNode*)Find_Node((void*)AllocAddressRoot, alloc_start, 2);
	if (allocNode != NULL) {
		/* conflict: rollback the allocated area region */
		Insert_Area(alloc_start, rounded);
		return NULL;
	}

	int shr = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)alloc_start);

	if (shr < 0) {
		Insert_Area(alloc_start, rounded);
		return NULL;
	}
	AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
	if(Area==NULL){
		Insert_Area(alloc_start,rounded);
		return NULL;
	}
	Area->address=alloc_start;
	Area->size=rounded;
	Tree_Insert_Area((void*)Area,2);

	return (void*)alloc_start;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}


//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//


//=================================
// REALLOC USER SPACE:
//=================================
//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to malloc().
//	A call with new_size = zero is equivalent to free().

//  Hint: you may need to use the sys_move_user_mem(...)
//		which switches to the kernel mode, calls move_user_mem(...)
//		in "kern/mem/chunk_operations.c", then switch back to the user mode here
//	the move_user_mem() function is empty, make sure to implement it.
void *realloc(void *virtual_address, uint32 new_size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================
	//panic("realloc() is not implemented yet...!!");
	uint32 virtual=(uint32)virtual_address;
	if(virtual_address==NULL){
		if(new_size==0) return NULL;
		return malloc(new_size);
	}
	if(new_size==0){
		free(virtual_address);
		return NULL;
	}
	if((virtual>=USER_HEAP_START && virtual<dynAllocEnd))
	{
		uint32 old_size=get_block_size(virtual_address);
		if(old_size==0) return NULL;
		if(new_size>DYN_ALLOC_MAX_BLOCK_SIZE){
			void* new_va=malloc(new_size);
			if(new_va==NULL) return NULL;
			memcpy(new_va,virtual_address,old_size);
			free_block(virtual_address);
			return new_va;
		}
		return realloc_block(virtual_address,new_size);
	}
	if(virtual>=uheapPageAllocStart&&virtual<uheapPageAllocBreak)
	{
		if(new_size<=DYN_ALLOC_MAX_BLOCK_SIZE){
			void* new_va=alloc_block(new_size);
			if(new_va==NULL) return NULL;
			memcpy(new_va,virtual_address,new_size);
			free(virtual_address);
			return new_va;
		}
		else
		{
			uint32 start=ROUNDDOWN(virtual,PAGE_SIZE);
			AllocAddressNode *node =(AllocAddressNode*)Find_Node(AllocAddressRoot, start, 2);
			if(!node||!node->area) return NULL;
			uint32 old_size=node->area->size;
			uint32 old_round=old_size;
			uint32 new_round=ROUNDUP(new_size,PAGE_SIZE);
			if(new_round==old_round)
				return virtual_address;
				//shrink
			if (new_round < old_round)
			{
				Tree_Remove_Area(node->area,2);
				uint32 free_start = start + new_round;
				uint32 free_size = old_round - new_round;
				if (free_start + free_size != uheapPageAllocBreak) {
					sys_free_user_mem(free_start,free_size);
				}
				Insert_Area(free_start, free_size);
				AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
			    if(Area==NULL)return NULL;
			    Area->address=start;
			    Area->size=new_round;
			    Tree_Insert_Area((void*)Area,2);
			    if (free_start + free_size == uheapPageAllocBreak) Heap_Down_user();
			     return virtual_address;
			  }

			//extend
			else{
				uint32 need = new_round - old_round;
				AddressNode *n = (AddressNode*)Find_Node(AddressRoot,start + old_round,1);
				FreeArea*neighbor=n->area;
				if (neighbor && neighbor->size >= need) {
					Tree_Remove_Area(neighbor,0);
					if (neighbor->address_in)
						Tree_Remove_Area(neighbor,1);
					if (neighbor->size == need)
					{
						free_block(neighbor);
					}
					else
					{
						neighbor->address += need;
						neighbor->size -= need;
						Tree_Insert_Area((void*)neighbor,0);
						Tree_Insert_Area((void*)neighbor,1);
					}
					sys_allocate_user_mem(start+old_round,need);
			        Tree_Remove_Area(node->area,2);
			        AllocArea *Area=(AllocArea*)alloc_block(sizeof(AllocArea));
			        if(Area==NULL)return NULL;
			        Area->address=start;
			        Area->size=new_round;
			        Tree_Insert_Area((void*)Area,2);
			        return virtual_address;
			    }
			       	void *new_va = malloc(new_size);
			        if (new_va==NULL) return NULL;
			        uint32 copy;
			        if(old_size < new_size)
			        	copy= old_size ;
					else copy= new_size;
			        sys_move_user_mem(start,(uint32)new_va,copy);
			        free(virtual_address);
			        return new_va;
			}
			}
		}
		//Comment the following line
		//panic("krealloc() invalid address...!!");
		return NULL;
}


//=================================
// FREE SHARED VARIABLE:
//=================================
//	This function frees the shared variable at the given virtual_address
//	To do this, we need to switch to the kernel, free the pages AND "EMPTY" PAGE TABLES
//	from main memory then switch back to the user again.
//
//	use sys_delete_shared_object(...); which switches to the kernel mode,
//	calls delete_shared_object(...) in "shared_memory_manager.c", then switch back to the user mode here
//	the delete_shared_object() function is empty, make sure to implement it.
void sfree(void* virtual_address)
{
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - sfree
	//Your code is here
	//Comment the following line
	panic("sfree() is not implemented yet...!!");

	//	1) you should find the ID of the shared variable at the given address
	//	2) you need to call sys_freeSharedObject()
}


//==================================================================================//
//========================== MODIFICATION FUNCTIONS ================================//
//==================================================================================//
