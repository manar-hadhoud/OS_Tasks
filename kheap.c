

#include "kheap.h"
#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include "memory_manager.h"

//==================================================================//
//==================================================================//
//NOTE: All kernel heap allocations are multiples of PAGE_SIZE (4KB)//
//==================================================================//
//==================================================================//

void initialize_dyn_block_system()
{
	//TODO: [PROJECT MS2] [KERNEL HEAP] initialize_dyn_block_system
	// your code is here, remove the panic and write your code
	//kpanic_into_prompt("initialize_dyn_block_system() is not implemented yet...!!");
	//[1] Initialize two lists (AllocMemBlocksList & FreeMemBlocksList) [Hint: use LIST_INIT()]
	LIST_INIT(&(AllocMemBlocksList));
	LIST_INIT(&(FreeMemBlocksList));
#if STATIC_MEMBLOCK_ALLOC

#else
	MAX_MEM_BLOCK_CNT = (KERNEL_HEAP_MAX - KERNEL_HEAP_START) / PAGE_SIZE;
	uint32 size = ROUNDUP(MAX_MEM_BLOCK_CNT * sizeof(struct MemBlock), PAGE_SIZE);
	allocate_chunk(ptr_page_directory, KERNEL_HEAP_START, size,  PERM_WRITEABLE);
#endif
	MemBlockNodes = (struct MemBlock*)KERNEL_HEAP_START;
	initialize_MemBlocksList(MAX_MEM_BLOCK_CNT);
	uint32 start = ROUNDDOWN(KERNEL_HEAP_START, PAGE_SIZE);
	uint32 end = ROUNDUP(KERNEL_HEAP_MAX, PAGE_SIZE);
	struct MemBlock *block = LIST_FIRST(&AvailableMemBlocksList);
	LIST_REMOVE(&AvailableMemBlocksList, block);
	LIST_INSERT_HEAD(&FreeMemBlocksList, block);
	block->size = KERNEL_HEAP_MAX - KERNEL_HEAP_START - ROUNDUP(MAX_MEM_BLOCK_CNT * sizeof(struct MemBlock), PAGE_SIZE);
	block->sva = KERNEL_HEAP_START + ROUNDUP(MAX_MEM_BLOCK_CNT * sizeof(struct MemBlock), PAGE_SIZE);
}

void* kmalloc(unsigned int size)
{
	//kpanic_into_prompt("kmalloc() is not implemented yet...!!");
	uint32 p_size = ROUNDUP((uint32)size, PAGE_SIZE);
	if((uint32)size < KERNEL_HEAP_MAX){
		if(isKHeapPlacementStrategyFIRSTFIT())
		{
		    struct MemBlock* block = alloc_block_FF(p_size);
			if(block != NULL){
				uint32 returned_va = block->sva;
				int res = allocate_chunk(ptr_page_directory, returned_va, p_size,PERM_PRESENT| PERM_WRITEABLE);
				if(res == -1)
				{
					return NULL;
				}
				else
				{
				    insert_sorted_allocList(block);
					return (void*)(returned_va);
				}
			 }
		}
		else if(isKHeapPlacementStrategyNEXTFIT())
		{
			struct MemBlock* block = alloc_block_NF(p_size);
			if(block != NULL){
			    uint32 returned_va = block->sva;
			 	int res = allocate_chunk(ptr_page_directory, returned_va, p_size,PERM_PRESENT| PERM_WRITEABLE);
			 	if(res == -1)
			 	{
			 		return NULL;
			 	}
			 	else
			    {
					insert_sorted_allocList(block);
			 		return (void*)(returned_va);
			 	}
			}
		}
		else if(isKHeapPlacementStrategyBESTFIT()){
			struct MemBlock* block = alloc_block_BF(p_size);
			if(block != NULL){
				uint32 returned_va = block->sva;
				int res = allocate_chunk(ptr_page_directory, returned_va, p_size,PERM_PRESENT| PERM_WRITEABLE);
				if(res == -1)
				{
					return NULL;
				}
				else
				{
					insert_sorted_allocList(block);
					return (void*)(returned_va);
				}
			}
		}

	}
	return NULL;
}

void kfree(void* virtual_address)
{
	//kpanic_into_prompt("initialize_dyn_block_system() is not implemented yet...!!");
	//TODO: [PROJECT MS2] [KERNEL HEAP] kfree
	// Write your code here, remove the panic and write your code
	struct MemBlock *the_block= find_block(&AllocMemBlocksList,(uint32)virtual_address);
	if(the_block!=NULL)
	{
		LIST_REMOVE(&AllocMemBlocksList, the_block);
		uint32 sa=ROUNDDOWN((uint32)virtual_address,PAGE_SIZE);
		uint32 ea=ROUNDUP((uint32)virtual_address+sizeof(the_block),PAGE_SIZE);
		for(uint32 i =sa; i<sa+the_block->size; i+=PAGE_SIZE)
		{
			unmap_frame(ptr_page_directory,i);
		}
		insert_sorted_with_merge_freeList(the_block);
	}
}

unsigned int kheap_virtual_address(unsigned int physical_address)
{
	//kpanic_into_prompt("initialize_dyn_block_system() is not implemented yet...!!");
	//get frame object
	struct FrameInfo* returned_frame = to_frame_info(physical_address);
	unsigned int va = returned_frame->va;
	return va;
}

unsigned int kheap_physical_address(unsigned int virtual_address)
{
	//kpanic_into_prompt("initialize_dyn_block_system() is not implemented yet...!!");
	return virtual_to_physical(ptr_page_directory, (uint32) virtual_address);
}


void kfreeall()
{
	panic("Not implemented!");

}

void kshrink(uint32 newSize)
{
	panic("Not implemented!");
}

void kexpand(uint32 newSize)
{
	panic("Not implemented!");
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
	new_size=ROUNDUP(new_size,PAGE_SIZE);
	if(virtual_address == NULL&&new_size == 0){return NULL;}
	else if(virtual_address == NULL){
		return kmalloc(new_size);
	}else if(new_size == 0){
		kfree(virtual_address);
		return NULL;
	}
	struct MemBlock *block = find_block(&(AllocMemBlocksList), (uint32)virtual_address);
	if(block == NULL){
		return kmalloc(new_size);
	}
	uint32 size = ROUNDUP(block->size,PAGE_SIZE);
	if(new_size <= size){
		return virtual_address;
	}
	uint32 remain_size = (new_size -size);
	int ret = allocate_chunk(ptr_page_directory, (uint32)virtual_address+size, remain_size,PERM_WRITEABLE);
	if(ret != -1){
		block->size = new_size;
		return virtual_address;
	}else{
		struct MemBlock *restOfBlock = alloc_block_BF(new_size);
		if(restOfBlock == NULL){
			return NULL;
		}else{
			LIST_INSERT_HEAD(&FreeMemBlocksList, restOfBlock);
			uint32 num_of_pages = ROUNDUP(block->size / PAGE_SIZE,PAGE_SIZE);
			int result = cut_paste_pages(ptr_page_directory, (uint32)virtual_address, (uint32)restOfBlock->sva, num_of_pages);
			int ret = allocate_chunk(ptr_page_directory,(uint32)block->sva+size , remain_size,PERM_WRITEABLE);
			kfree(virtual_address);
			restOfBlock->size = new_size;
			return (void*)restOfBlock->sva;
		}
	}
	return NULL;
}






