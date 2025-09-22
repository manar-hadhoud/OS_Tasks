
/*
 * dyn_block_management.c
 *
 *  Created on: Sep 21, 2022
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"

//global pointer
struct MemBlock* elementToAlloc = NULL;
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//===========================
// PRINT MEM BLOCK LISTS:
//===========================
void print_mem_block_lists()
{
	cprintf("\n=========================================\n");
	struct MemBlock* blk ;
	struct MemBlock* lastBlk = NULL ;
	cprintf("\nFreeMemBlocksList:\n");
	uint8 sorted = 1 ;
	LIST_FOREACH(blk, &FreeMemBlocksList)
	{
		if (lastBlk && blk->sva < lastBlk->sva + lastBlk->size)
			sorted = 0 ;
		cprintf("[%x, %x)-->", blk->sva, blk->sva + blk->size) ;
		lastBlk = blk;
	}
	if (!sorted)	cprintf("\nFreeMemBlocksList is NOT SORTED!!\n") ;

	lastBlk = NULL ;
	cprintf("\nAllocMemBlocksList:\n");
	sorted = 1 ;
	LIST_FOREACH(blk, &AllocMemBlocksList)
	{
		if (lastBlk && blk->sva < lastBlk->sva + lastBlk->size)
			sorted = 0 ;
		cprintf("[%x, %x)-->", blk->sva, blk->sva + blk->size) ;
		lastBlk = blk;
	}
	if (!sorted)	cprintf("\nAllocMemBlocksList is NOT SORTED!!\n") ;
	cprintf("\n=========================================\n");

}

//********************************************************************************//
//********************************************************************************//

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//===============================
// [1] INITIALIZE AVAILABLE LIST:
//===============================
void initialize_MemBlocksList(uint32 numOfBlocks)
{
	LIST_INIT(&(AvailableMemBlocksList));
	for(int i=0;i<numOfBlocks;i++)
	{
		LIST_INSERT_HEAD(&(AvailableMemBlocksList), &(MemBlockNodes[i]));
	}
}
//done
//===============================
// [2] FIND BLOCK:
//===============================
struct MemBlock *find_block(struct MemBlock_List *blockList, uint32 va)
{
	struct MemBlock *element = LIST_FIRST(blockList);
	LIST_FOREACH(element, blockList)
	{
		if(va == element->sva){
			return element;
		}
	}
	return NULL;
}
//DONE
//=========================================
// [3] INSERT BLOCK IN ALLOC LIST [SORTED]:
//=========================================
void insert_sorted_allocList(struct MemBlock *blockToInsert)
{
	struct MemBlock *last_element = LIST_LAST(&(AllocMemBlocksList));
	struct MemBlock* first_element = LIST_FIRST(&(AllocMemBlocksList));
	struct MemBlock* next_element;
	if(first_element == NULL || first_element->sva > blockToInsert->sva){
	    LIST_INSERT_HEAD(&(AllocMemBlocksList),blockToInsert);
	}
	else if(blockToInsert->sva > last_element->sva){
	    LIST_INSERT_TAIL(&(AllocMemBlocksList),blockToInsert);
	}
	else{
		struct MemBlock *element;
		LIST_FOREACH(element, &(AllocMemBlocksList))
		{
			next_element = LIST_NEXT(element);
			if(blockToInsert->sva > element->sva && blockToInsert->sva < next_element->sva){
			    LIST_INSERT_AFTER(&AllocMemBlocksList,element,blockToInsert);
		    }
	    }
	}
}
//DONE
//=========================================
// [4] ALLOCATE BLOCK BY FIRST FIT:
//=========================================

//extra function for greater than size case.
struct MemBlock *blockDivide(uint32 size, struct MemBlock *allocated){
	uint32 updated_size = (allocated->size) - size;  //block new size
    struct MemBlock* remain_Block = allocated;
    allocated = LIST_FIRST(&(AvailableMemBlocksList)); //returned block ..new block problem
	LIST_REMOVE(&(AvailableMemBlocksList), allocated);
	allocated->size = size;
	allocated->sva = remain_Block->sva;
	remain_Block->size = updated_size;  //updated block
	remain_Block->sva += size;
	return allocated;
}

struct MemBlock *alloc_block_FF(uint32 size)
{
	struct MemBlock* element = LIST_FIRST(&FreeMemBlocksList);
	//check for block with free block size >= size
	LIST_FOREACH(element, &(FreeMemBlocksList)){
		if(size <= element->size){
			//first case:same size
			if(size == element->size){
				LIST_REMOVE(&(FreeMemBlocksList), element);
				return element;
			//third case: free block size > size divide into two blocks
			}else{
				element = blockDivide(size,element);
				return element;
			}
		}
	}
	return NULL;
		//second case: no block
}
//DONE
//=========================================
// [5] ALLOCATE BLOCK BY BEST FIT:
//=========================================

struct MemBlock *alloc_block_BF(uint32 size)
{
	//find block with the minimum size that could be >= given size
	struct MemBlock* element;
	struct MemBlock* returnElement;
	uint32 minSize = 4294967295;
	int found = 0;
	LIST_FOREACH(element, &(FreeMemBlocksList)){
		if(element->size > size){
			if(element->size < minSize){
			    minSize = element->size;
			    returnElement = element;
				found = 1;
			}
		}else if(element->size == size){
			//first case:same size
			returnElement = element;
			LIST_REMOVE(&(FreeMemBlocksList), returnElement);
			return returnElement;
		}
    }
	if(returnElement == NULL){
		return NULL;
	}
	//third case: free block size > size divide into two blocks
	if(found == 1){
		returnElement = blockDivide(size,returnElement);
	    return returnElement;
	}else{
		return NULL;
	}
}
//DONE
//=========================================
// [7] ALLOCATE BLOCK BY NEXT FIT:
//=========================================

struct MemBlock *alloc_block_NF(uint32 size)
{
	struct MemBlock* element;
	// case1:if first time in NF,allocate as FF.
	if(elementToAlloc == NULL){
		LIST_FOREACH(element, &(FreeMemBlocksList)){
			if(size <= element->size){
				//first case:same size
				if(size == element->size){
					elementToAlloc = element;
					LIST_REMOVE(&(FreeMemBlocksList), element);
					return element;
				//third case: free block size > size divide into two blocks
				}else{
					elementToAlloc = blockDivide(size,element);
					return elementToAlloc;
				}
			}
		}
		return NULL;
	}
	//case2: next fit block.
	LIST_FOREACH(element, &(FreeMemBlocksList)){
		if(element->sva > elementToAlloc->sva){
			if(element->size > size){ // in case greater size
				elementToAlloc = blockDivide(size,element);
	     		return elementToAlloc;
			}
			else if(element->size == size){ //in case equal size.
				elementToAlloc = element;
				LIST_REMOVE(&(FreeMemBlocksList), element);
				return element;
			}
		}else{
			continue;
		}
	}
	LIST_FOREACH(element, &(FreeMemBlocksList)){
		if(element->sva < elementToAlloc->sva){
		    if(element->size > size){
		    	elementToAlloc = blockDivide(size,element);
		    	return elementToAlloc;
		    }else if(element->size == size){
			    elementToAlloc = element;
			    LIST_REMOVE(&(FreeMemBlocksList), element);
			    return element;
		    }
		}else{
			break;
		}
	}
	return NULL;
}

//===================================================
// [8] INSERT BLOCK (SORTED WITH MERGE) IN FREE LIST:
//===================================================
void insert_sorted_with_merge_freeList(struct MemBlock *blockToInsert)
{
	struct MemBlock* first_element;
	struct MemBlock *last_element ;
	//TODO : Scenario 1: CASE 0 - Insert BLOCK_1 in the empty FreeMemBlocksList
	if( LIST_SIZE(&(FreeMemBlocksList)) == 0)
	{
		LIST_INSERT_HEAD(&(FreeMemBlocksList), blockToInsert);
	}
	else
	{
		first_element = LIST_FIRST(&(FreeMemBlocksList));
		last_element = LIST_LAST(&(FreeMemBlocksList));
		//TODO : Insert (AT THE TAIL)
		if(last_element->sva < blockToInsert->sva)
		{
			//TODO :Scenario 2: CASE 1 - Insert with NO MERGE in the FreeMemBlocksList (AT THE TAIL)
			if(  blockToInsert->sva > (last_element->sva + last_element->size))
			{
				LIST_INSERT_TAIL(&(FreeMemBlocksList), blockToInsert);
			}
			//TODO :Scenario 5: CASE 2 - Merge with previous ONLY in the FreeMemBlocksList (AT the tail)
			else if(blockToInsert->sva == (last_element->sva + last_element->size))
			{
				last_element->size+=blockToInsert->size;
				blockToInsert->sva=0;
				blockToInsert->size=0;
				LIST_INSERT_TAIL(&(AvailableMemBlocksList),blockToInsert);
			}
		}
		//TODO : Insert (AT THE HEAD)
	    else if(first_element->sva > blockToInsert->sva)
		{
			//TODO : Scenario 3: CASE 1 - Insert with NO MERGE in the FreeMemBlocksList (AT THE HEAD)
            if( (blockToInsert->sva + blockToInsert->size) < first_element->sva)
		    {
	       	    LIST_INSERT_HEAD(&(FreeMemBlocksList), blockToInsert);
            }
	       //TODO : Scenario 7: CASE 3 - Merge with next ONLY in the FreeMemBlocksList (AT the head)
            else
		    {
	       	    blockToInsert->size += first_element->size;
             	LIST_REMOVE(&(FreeMemBlocksList),first_element);
		        first_element->sva=0;
          	    first_element->size=0;
		        LIST_INSERT_TAIL(&(AvailableMemBlocksList),first_element);
		        LIST_INSERT_HEAD(&(FreeMemBlocksList), blockToInsert);
		     }
		 }
		 else
		 {
			struct MemBlock *element;
			struct MemBlock*next_element;
			LIST_FOREACH(element, &(FreeMemBlocksList))
			{
				next_element = LIST_NEXT(element);
				if (element->sva <= blockToInsert->sva && next_element->sva >= blockToInsert->sva)
				{
					int prev_marg= element->sva + element->size ;
					int next_marg= blockToInsert->sva + blockToInsert->size ;
					if(prev_marg != blockToInsert->sva && next_marg!= next_element->sva)
					{
						LIST_INSERT_AFTER(&(FreeMemBlocksList), element , blockToInsert);
						break;
					}
					else if(prev_marg == blockToInsert->sva && next_marg!= next_element->sva)
					{
						element->size+=blockToInsert->size;
						blockToInsert->sva=0;
						blockToInsert->size=0;
						LIST_INSERT_TAIL(&(AvailableMemBlocksList),blockToInsert);
						break;
					}
					else if(prev_marg != blockToInsert->sva && next_marg== next_element->sva)
					{
						blockToInsert->size+=next_element->size;
						LIST_INSERT_AFTER(&(FreeMemBlocksList), element , blockToInsert);
						LIST_REMOVE(&(FreeMemBlocksList),next_element);
						next_element->sva=0;
						next_element->size=0;
						LIST_INSERT_TAIL(&(AvailableMemBlocksList),next_element);
						break;
					}
					else
					{
						element->size+=blockToInsert->size;
						element->size+=next_element->size;
						LIST_REMOVE(&(FreeMemBlocksList),next_element);
						next_element->sva=0;
						next_element->size=0;
						blockToInsert->sva=0;
						blockToInsert->size=0;
						LIST_INSERT_TAIL(&(AvailableMemBlocksList),next_element);
						LIST_INSERT_TAIL(&(AvailableMemBlocksList),blockToInsert);
						break;
					}
				}
			}
		}
	}
	//cprintf("\nAFTER INSERT with MERGE:\n=====================\n");
	//print_mem_block_lists();
}
//DONE
