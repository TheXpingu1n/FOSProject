#include <inc/lib.h>
//name variable structs and lists and roots each word start with capital and no '_' and members in small and function each word start with capital using '_'
//any function for tree contain parameter type bool 0 for size 1 for address
//structs code
//1 FreeArea under the break
typedef struct FreeArea
{
	uint32 address;
	uint32 size;
	struct FreeArea* next;
	struct FreeArea* prev;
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
	uint32 address;
	uint32 size;
	struct AllocArea* next;
}AllocArea;
//4 addressnode in address tree to store and find area in AllocArea by address
typedef struct AddressNode {
	uint32 address;
	FreeArea* area;
	struct AddressNode *left, *right;
	int level;
} AddressNode;

//initial lists and roots
static SizeNode *SizeRoot;
static AddressNode *AddressRoot;
static AllocArea* AllocList;
static FreeArea* FreeList ;
static FreeArea* FreeTail;

//arrays of address to give address to item before add it to list "instead of alloc_blk"
static SizeNode SNArr[2000];
static int SNArrVisited[2000]={0};
static int SNTop=0;

static int FArrVisited[2000]={0};
static FreeArea FArr[2000];
static int FTop=0;

static AllocArea AArr[2000];
static int AArrVisited[2000]={0};
static int ATop=0;

static AddressNode ANArr[2000];
static int ANArrVisited[2000];
static int ANTop=0;

//functions for initialize the array address and to allocate or free it by return it to member of struct
static void Initiallize_Array_Size_Node(void) {
    if (SNTop != 0) return;
    for (int i = 0; i < 2000; ++i) SNArrVisited[i] = 1999 - i;
    SNTop = 2000;
}
static void Initiallize_Array_Free_Area(void) {
    if (FTop != 0) return;
    for (int i = 0; i < 2000; ++i) FArrVisited[i] = 1999 - i;
    FTop = 2000;
}
static void Initiallize_Array_Alloc_Area(void) {
    if (ATop != 0) return;
    for (int i = 0; i < 2000; ++i) AArrVisited[i] =1999 - i;
    ATop = 2000;
}
static void Initiallize_Array_Address_Node(void){
if (ANTop != 0) return;
for (int i=0;i<2000;++i) ANArrVisited[i]=1999 - i;
ANTop = 2000;
}

static void* Alloc_Node(bool b){
	if(b==0){
		if(SNTop==0)
			return NULL;
		SNTop--;
		int idx=SNArrVisited[SNTop];
		SNArr[idx].size=0;
		SNArr[idx].area=NULL;
		SNArr[idx].left=NULL;
		SNArr[idx].right=NULL;
		SNArr[idx].level=1;
		return (void*)&SNArr[idx];
	}
	else{
		if (ANTop==0)
			return NULL;
		ANTop--;
		int idx = ANArrVisited[ANTop];
		ANArr[idx].address = 0;
		ANArr[idx].area = NULL;
		ANArr[idx].left =NULL;
		ANArr[idx].right = NULL;
		ANArr[idx].level = 1;
		return (void*)&ANArr[idx];
	}

}
static void Free_Node(void *n,bool b){
	if(b==0){
		if(!n)
			return;
		SizeNode *node=(SizeNode*)n;
		int idx=(int)(node-&SNArr[0]);
		if(idx>=0 && idx<2000){
			SNArrVisited[SNTop++]=idx;
			node->size=0;
			node->area=NULL;
			node->left=NULL;
			node->right=NULL;
			node->level=0;
		}
	}
	else{
		if (!n)
			return;
		AddressNode *node=(AddressNode*)n;
		int idx = (int)(node - &ANArr[0]);
		if (idx >=0 && idx < 2000){
			ANArrVisited[ANTop++] = idx;
			node->address = 0;
			node->area = NULL;
			node->left =NULL;
			node->right = NULL;
			node->level = 0;
		}
	}
	return ;
}


static AllocArea* Alloc_Area_Item(void){
	if(ATop==0)
		return NULL;
	ATop--;
	int idx=AArrVisited[ATop];
	AArr[idx].address=0;
	AArr[idx].size=0;
	AArr[idx].next=NULL;
	return &AArr[idx];

}
static FreeArea* Free_Area_Item(void)
{
	if(FTop==0)
		return NULL;
	FTop--;
	int idx=FArrVisited[FTop];
	FArr[idx].address=0;
	FArr[idx].size=0;
	FArr[idx].size_in=0;
	FArr[idx].next=NULL;
	FArr[idx].prev=NULL;
	FArr[idx].next_size=NULL;
	FArr[idx].address_in=0;
	//cprintf_colored(TEXT_cyan,"\n found idx to allocate FArr[%p] = %p and i= %d \n",&FArr[i],FArr[i],i);
	return &FArr[idx];

	//cprintf_colored(TEXT_cyan,"\n not find and will return NULL = %p \n",FreeList)
}

static void Free_Alloc_Area_item(AllocArea *item){
	if(!item)
		return;
	int idx=(int)(item-&AArr[0]);
	if(idx>=0&&idx<2000){
		AArrVisited[ATop++]=idx;
		item->address=0;
		item->size=0;
		item->next=NULL;
		return;
	}
}
static void Free_Free_Area_Item(FreeArea *item){
    if (!item)
        return;
    int idx = (int)(item - &FArr[0]);
    if (idx >= 0 && idx < 2000) {
        FArrVisited[FTop++] = idx;
        item->address = 0;
        item->size = 0;
        item->next = NULL;
        item->size_in=0;
        item->next_size=NULL;
        item->prev=NULL;
        item->address_in=0;
        return;
    }
}

static int Node_Level(void *n,bool b)
{
	if(b==0){
		SizeNode*node=(SizeNode*)n;
		if(node!=NULL){
			return node->level;
		}
		else return 0;
	}
	else{
		AddressNode* node=(AddressNode*)n;
		if(node!=NULL)
			return node->level;
		else return 0;
	}
}
static void Update_Level(void *n,bool b){
	if(b==0){
		SizeNode* node=(SizeNode*)n;
		if(node){
			if(Node_Level((void*)node->left,b)>Node_Level((void*)node->right,b))
				node->level=1+(Node_Level((void*)node->left,b));
			else
				node->level=1+(Node_Level((void*)node->right,b));
		}
	}
	else{
		AddressNode* node=(AddressNode*)n;
		if(node){
			if(Node_Level((void*)node->left,b)>Node_Level((void*)node->right,b))
				node->level=1+(Node_Level((void*)node->left,b));
			else
				node->level=1+(Node_Level((void*)node->right,b));
		}
	}
}
static void* Rotate_Yamen(void *node,bool b){
	if(b==0){
		SizeNode*y=(SizeNode*)node;
		SizeNode *x = y->left;
		SizeNode *T2 = x->right;
		x->right = y;
		y->left = T2;
		Update_Level((void*)y,b);
		Update_Level((void*)x,b);
		return (void*)x;
	}
	else{
		AddressNode*y=(AddressNode*)node;
		AddressNode *x = y->left;
		AddressNode *T2 = x->right;
		x->right = y;
		y->left = T2;
		Update_Level((void*)y,b);
		Update_Level((void*)x,b);
		return (void*)x;
	}
}
static void* Rotate_Yasar(void *node,bool b){
	if(b==0){
		SizeNode*x=(SizeNode*)node;
		SizeNode *y = x->right;
		SizeNode *T2 = y->left;
		y->left = x;
		x->right = T2;
		Update_Level((void*)x,b);
		Update_Level((void*)y,b);
		return (void*)y;
	}
	else{
		AddressNode*x=(AddressNode*)node;
		AddressNode *y = x->right;
		AddressNode *T2 = y->left;
		y->left = x;
		x->right = T2;
		Update_Level((void*)x,b);
		Update_Level((void*)y,b);
		return (void*)y;
	}
}
static void* AVL(void *node,bool b){
	if(b==0){
		SizeNode*n=(SizeNode*)node;
		if(!n) return NULL;
		Update_Level(node,b);
		int bf = Node_Level((void*)n->left,b) - Node_Level((void*)n->right,b);
		if (bf > 1){
			if (Node_Level((void*)n->left->left,b) < Node_Level((void*)n->left->right,b))
				n->left = (SizeNode*)Rotate_Yasar((void*)n->left,b);
			return Rotate_Yamen((void*)n,b);
		}
		if (bf < -1){
			if (Node_Level((void*)n->right->right,b) < Node_Level((void*)n->right->left,b))
				n->right = (SizeNode*)Rotate_Yamen((void*)n->right,b);
			return Rotate_Yasar((void*)n,b);
		}
		return (void*)n;
	}
	else
	{
		AddressNode*n=(AddressNode*)node;
		if(!n) return NULL;
		Update_Level(node,b);
		int bf = Node_Level((void*)n->left,b) - Node_Level((void*)n->right,b);
		if (bf > 1){
			if (Node_Level((void*)n->left->left,b) < Node_Level((void*)n->left->right,b))
				n->left =(AddressNode*) Rotate_Yasar((void*)n->left,b);
				return Rotate_Yamen((void*)n,b);
			}
			if (bf < -1){
				if (Node_Level((void*)n->right->right,b) < Node_Level((void*)n->right->left,b))
					n->right = (AddressNode*)Rotate_Yamen((void*)n->right,b);
					return Rotate_Yasar((void*)n,b);
				}
		return (void*)n;
	}
}


static void* Find_Node(void *r, uint32 key,bool b){
	if(b==0){
		SizeNode *cur = (SizeNode*)r;
		while(cur){
			if (key < cur->size) cur = cur->left;
			else if (key > cur->size) cur = cur->right;
			else return (void*)cur;
		}
    return NULL;
	}
	else{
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
}

static SizeNode* Find_Max_Size(SizeNode *r){
    if (!r) return NULL;
    SizeNode *cur = r;
    while(cur->right) cur = cur->right;
    return cur;
}

static void* Insert_Node(void *root, void *node,bool b){
	if(b==0){
		SizeNode* r=(SizeNode*)root;
		SizeNode* n=(SizeNode*)node;
		if (!r) return node;
		if (n->size < r->size) r->left = (SizeNode*)Insert_Node((void*)r->left, (void*)n,b);
		else r->right = (SizeNode*)Insert_Node((void*)r->right, (void*)n,b);
		return AVL((void*)r,b);
	}
	else{
		AddressNode*r=(AddressNode*)root;
		AddressNode*n=(AddressNode*)node;
		if(!r) return node;
		if (n->address < r->address) r->left = (AddressNode*)Insert_Node((void*)r->left,(void*) n,b);
		else r->right = (AddressNode*)Insert_Node((void*)r->right, (void*)n,b);
		return AVL((void*)r,b);
	}
}

static void* Remove_Node(void *root, uint32 key,bool b){
	if(b==0){
		SizeNode* r=(SizeNode*)root;
		if (!r) return NULL;
		if (key < r->size) r->left = (SizeNode*)Remove_Node((void*)r->left, key,b);
    else if (key > r->size) r->right =(SizeNode*) Remove_Node((void*)r->right, key,b);
    else {
        if (!r->left || !r->right){
            SizeNode *tmp = r->left ? r->left : r->right;

            Free_Node((void*)r,b);
            return (void*)tmp;
        } else {
            SizeNode *succ = r->right;
            while (succ->left) succ = succ->left;
            r->size = succ->size;
            r->area = succ->area;
            r->right = (SizeNode*)Remove_Node((void*)r->right, succ->size,b);
        }
    }
    return AVL((void*)r,b);
	}
	else{
		AddressNode* r=(AddressNode*)root;
		if(!r) return NULL;
		if (key < r->address) r->left = (AddressNode*)Remove_Node((void*)r->left, key,b);
		else if (key > r->address) r->right = (AddressNode*)Remove_Node((void*)r->right, key,b);
		else {
			if(!r->left || !r->right){
				AddressNode *tmp = r->left ? r->left : r->right;
				Free_Node((void*)r,b);
				return(void*) tmp;
			} else {
				AddressNode *succ = r->right;
				while(succ->left) succ = succ->left;
				r->address = succ->address;
				r->area = succ->area;
				r->right = (AddressNode*)Remove_Node((void*)r->right, succ->address,b);
			}
		}
		return AVL((void*)r,b);
	}
}

static SizeNode* size_node_create(uint32 size, FreeArea *Area){
    SizeNode *n = (SizeNode*)Alloc_Node(0);
    if (!n) panic("size_node_create kmalloc failed");
    n->size = size;
    n->area = Area;
    n->left = n->right = NULL;
    n->level = 1;
    return n;
}

static void Tree_Insert_Area(FreeArea *Area,bool b){
	if(b==0){
		if(!Area) return;
		if (Area->size_in) return;
		SizeNode *n = (SizeNode*)Find_Node((void*)SizeRoot, Area->size,b);
    if (n){
        /* push block into SizeNode->blocks FreeList */
        Area->next_size = n->area;
        n->area = Area;
        Area->size_in = 1;
        return;
    }
    Area->next_size = NULL;
    Area->size_in = 1;
    SizeNode *newn = size_node_create(Area->size, Area);
    SizeRoot =(SizeNode*) Insert_Node((void*)SizeRoot,(void*) newn,b);
	}
	else{

		if(!Area) return;
		if (Area->address_in) return;
		AddressNode *n = (AddressNode*)Alloc_Node(b);
		if(!n) panic("addr SizeNode alloc failed");
		n->address = Area->address;
		n->area = Area;
		n->left = n->right = NULL;
		n->level = 1;
		AddressRoot =(AddressNode*) Insert_Node((void*)AddressRoot, (void*)n,b);
		Area->address_in = 1;
	}
}
/* helper to remove an AVL SizeNode by key (used when SizeNode's blocks FreeList becomes empty) */

/* remove single FreeArea from tree (by pointer) */
static void Tree_Remove_Area(FreeArea *Area,bool b){
	if(b==0){
    if (!Area || !Area->size_in) return;
    SizeNode *n = (SizeNode*)Find_Node((void*)SizeRoot, Area->size,b);
    if (!n) { Area->size_in = 0; Area->next_size = NULL; return; }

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
	}
	else{
		if(!Area || !Area->address_in) return;
		AddressRoot = (AddressNode*)Remove_Node((void*)AddressRoot, Area->address,b);
		Area->address_in = 0;
	}

}

/* find exact-size block (returns first FreeArea* or NULL) */
static FreeArea* Tree_Find_Exact(uint32 key,bool b){
	if(b==0){
    SizeNode *n = (SizeNode*)Find_Node((void*)SizeRoot, key,b);
    if (!n) return NULL;
    return n->area;
	}
	else{
		 AddressNode *n = (AddressNode*)Find_Node((void*)AddressRoot, key,b);
		    if (!n) return NULL;
		    return n->area;
	}
}

static FreeArea* Find_Worst_Size(uint32 req_size){
    FreeArea *blk = Tree_Find_Exact(req_size,0);
    if (blk) return blk;
    SizeNode *maxn = Find_Max_Size(SizeRoot);
    if (maxn && maxn->size >= req_size){
        return maxn->area;
    }
    return NULL;
}


static FreeArea* Tree_Find_Prev_Addr(uint32 address){
	/* floor: largest key < address */
	AddressNode *cur = AddressRoot;
	AddressNode *cand = NULL;
	while(cur){
		if (address <= cur->address)
			cur = cur->left;
		else {
			cand = cur;
			cur = cur->right;
		}
	}
	return cand ? cand->area : NULL;
}
static FreeArea* Tree_Find_Next_Addr(uint32 address){
	AddressNode *cur = AddressRoot;
	AddressNode *cand = NULL;
	while(cur)
	{
		if (address >= cur->address)
			cur = cur->right;
		else {
			cand = cur;
			cur = cur->left;
		}
	}
	return cand ? cand->area : NULL;
}

static FreeArea* find_freeblock_by_address(uint32 address) {
 return Tree_Find_Exact(address,1);
}

static void Insert_Area(uint32 address,uint32 size)
 {
	//cprintf_colored(TEXT_cyan,"\n inside insert block \n",FreeList);
	if(size==0) return;
	FreeArea *new_item=Free_Area_Item();
	if(!new_item) return;
	new_item->address = address;
	new_item->size = size;
	new_item->next = NULL;
	new_item->address_in=0;
	new_item->next_size=NULL;
	new_item->prev=NULL;
	new_item->size_in=0;
	FreeArea *pred = Tree_Find_Prev_Addr(address);
	FreeArea *succ = Tree_Find_Next_Addr(address);
	if (!pred) {
	/* insert at head */
	new_item->next = FreeList;
	if (FreeList) FreeList->prev = new_item;
	FreeList = new_item;
	if (!FreeTail) FreeTail = new_item;
	} else {
	new_item->next = pred->next;
	new_item->prev = pred;
	pred->next = new_item;
	if (new_item->next) new_item->next->prev = new_item; else FreeTail = new_item;
	}
	if(!new_item->address_in) Tree_Insert_Area(new_item,1);
	FreeArea *left = new_item->prev;
	FreeArea *right = new_item->next;
	if (left && (left->address + left->size == new_item->address)) {
	if (left->size_in) Tree_Remove_Area(left,0);
	if (new_item->size_in) Tree_Remove_Area(new_item,0);
	if (left->address_in) Tree_Remove_Area(left,1);
	if (new_item->address_in) Tree_Remove_Area(new_item,1);
	left->size += new_item->size;
	left->next = new_item->next;
	if (new_item->next) new_item->next->prev = left;
	if (new_item == FreeTail) FreeTail = left;
	Free_Free_Area_Item(new_item);
	if(!left->size_in) Tree_Insert_Area(left,0);
	if(!left->address_in) Tree_Insert_Area(left,1);
	new_item = left;
	}
	right = new_item->next; /* recompute since new_item may have been left */
	if (right && (new_item->address + new_item->size == right->address)) {
	if (new_item->size_in) Tree_Remove_Area(new_item,0);
	if (right->size_in) Tree_Remove_Area(right,0);
	if (new_item->address_in) Tree_Remove_Area(new_item,1);
	if (right->address_in) Tree_Remove_Area(right,1);
	new_item->size += right->size;
	new_item->next = right->next;
	if (right->next) right->next->prev = new_item;
	if (right == FreeTail) FreeTail = new_item;
	Free_Free_Area_Item(right);
	if(!new_item->size_in) Tree_Insert_Area(new_item,0);
	if(!new_item->address_in) Tree_Insert_Area(new_item,1);
	}
	if (!new_item->size_in) Tree_Insert_Area(new_item,0);
	return;
 }

static void Insert_Alloc_List(uint32 address, uint32 size)
{
    if (size == 0) return;
    AllocArea *SizeNode = Alloc_Area_Item();
    if (!SizeNode) return;
    SizeNode->address = address;
    SizeNode->size = size;
    SizeNode->next = NULL;

    if (!AllocList) {
        AllocList = SizeNode;
        return;
    }
    if (address < AllocList->address) {
        SizeNode->next = AllocList;
        AllocList = SizeNode;
        return;
    }
    AllocArea *cur = AllocList;
    while (cur->next && cur->next->address <= address)
        cur = cur->next;
    SizeNode->next = cur->next;
    cur->next = SizeNode;
}
static uint32 Remove_Alloc_List(uint32 address)
{
	AllocArea *cur = AllocList, *prev = NULL;
    while (cur) {
        if (cur->address == address) {
            uint32 size = cur->size;
            if (prev) prev->next = cur->next;
            else AllocList = cur->next;
            Free_Alloc_Area_item(cur);
            return size;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}
static AllocArea* find_alloc_record_by_address(uint32 address) {
    AllocArea *cur = AllocList;
    while (cur) {
        if (cur->address == address) return cur;
        cur = cur->next;
    }
    return NULL;
}
static FreeArea *Custom_Fit(uint32 Requested_Size, FreeArea **Previos_Pointer) {
    if (Requested_Size == 0) {
        if (Previos_Pointer) *Previos_Pointer = NULL;
        return NULL;
    }
    FreeArea *blk = Tree_Find_Exact(Requested_Size,0);
    if (blk) {
        if (Previos_Pointer) *Previos_Pointer = blk->prev;
        return blk;
    }
    SizeNode *maxn = Find_Max_Size(SizeRoot);
    if (maxn && maxn->size >= Requested_Size) {
        FreeArea *candidate = maxn->area;
        if (Previos_Pointer) *Previos_Pointer = candidate->prev;
        return candidate;
    }
    if (Previos_Pointer) *Previos_Pointer = NULL;
    return NULL;
}

static int Heap_Up_user(uint32 bytes) {
    if (bytes == 0) return -1;
    uint32 Start = uheapPageAllocBreak;
    uint32 End;
    /* USER_HEAP_MAX should be defined in your headers */
    if (USER_HEAP_MAX - Start < bytes) return -1;
    End = Start + bytes;

    /* Ask kernel to reserve that VA range. We pass Start as hint. Kernel should mark PTEs with PERM_UHPAGE
       (do NOT actually allocate frames here). sys_allocate_user_mem returns 0 on success, <0 on failure. */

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
		Initiallize_Array_Size_Node();
		Initiallize_Array_Free_Area();
		Initiallize_Array_Alloc_Area();
		FreeList = NULL;
		AllocList = NULL;
		SizeRoot = NULL;
		FreeTail = NULL;
		AddressRoot = NULL;
		Initiallize_Array_Address_Node();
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
	FreeArea *previos=NULL;
	FreeArea *block=Custom_Fit(rounded,&previos);
	if(!block){
		int allocated=Heap_Up_user(rounded);
		if(allocated<0)
			return NULL;
		block=Custom_Fit(rounded,&previos);
		if(!block)
			return NULL;
	}
	uint32 address=block->address;
	uint32 sizeleft=block->size-rounded;
	if(sizeleft>0){
		Tree_Remove_Area(block,0);
		if(block->address_in) Tree_Remove_Area(block,1);
		block->address+=rounded;
		block->size=sizeleft;
		Tree_Insert_Area(block,0);
		if(!block->address_in) Tree_Insert_Area(block,1);
	}
	else{
		Tree_Remove_Area(block,0);
		if(block->address_in) Tree_Remove_Area(block,1);
		if(block==FreeTail)FreeTail=previos;
		if(previos)previos->next=block->next;
		else FreeList=block->next;
		if(block->next)block->next->prev=previos;
		if(!FreeList)FreeTail=NULL;
		Free_Free_Area_Item(block);
	}
	sys_allocate_user_mem(address,rounded);
	Insert_Alloc_List(address,rounded);

	return (void*)address;
}

static void Heap_Down_user() {
    if (!FreeList) return;
    /* We assume that pages are already released via sys_free_user_mem in free(), so here
       we only adjust uheapPageAllocBreak and remove free-block metadata at FreeTail. */
    while (FreeTail && (FreeTail->address + FreeTail->size == uheapPageAllocBreak)) {
        FreeArea* cur = FreeTail;
        if(cur->size_in)
        	Tree_Remove_Area(cur,0);
        if(cur->address_in) Tree_Remove_Area(cur,1);
        uint32 start=cur->address;
        uint32 end=cur->address+cur->size;
        sys_free_user_mem(start,cur->size);
        uheapPageAllocBreak = cur->address;
        FreeTail=cur->prev;
        if(FreeTail)
        	FreeTail->next=NULL;
        else FreeList=NULL;
        Free_Free_Area_Item(cur);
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
	if(virtual>=USER_HEAP_START&&virtual<=dynAllocEnd){
		free_block(virtual_address);
		return;
	}

	if (virtual >= uheapPageAllocStart && virtual < uheapPageAllocBreak) {
		uint32 start = ROUNDDOWN(virtual, PAGE_SIZE);
	    uint32 allocated = Remove_Alloc_List(start);
	    if (allocated > 0) {
	    /* Ask kernel to free pages & remove pagefile entries.
	               We expect sys_free_user_mem to return freed size (>0) on success or <0 on error.
	               The kernel will unmap resident frames and remove pagefile entries. */
	    	if(start+allocated!=uheapPageAllocBreak){
	    		sys_free_user_mem(start,allocated);
	    	}

	    /* Insert freed space into user free-FreeList (metadata). Use the reported freed size if provided,
	               otherwise fall back to 'allocated'. Prefer using `freed` if >0. */

	    Insert_Area(start, allocated);
	    /* shrink top-of-heap metadata if needed */
	    if (start + allocated == uheapPageAllocBreak) {
	         Heap_Down_user();
	     }
	        return;
	  }
	    panic("invalid address");
}
}

//=================================
// [3] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #2 smalloc
	//Your code is here
	//Comment the following line
	panic("smalloc() is not implemented yet...!!");
}

//========================================
// [4] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #4 sget
	//Your code is here
	//Comment the following line
	panic("sget() is not implemented yet...!!");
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
	panic("realloc() is not implemented yet...!!");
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
