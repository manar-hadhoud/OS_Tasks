/*
 * chunk_operations.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include <kern/trap/fault_handler.h>
#include <kern/disk/pagefile_manager.h>
#include "kheap.h"
#include "memory_manager.h"


/******************************/
/*[1] RAM CHUNKS MANIPULATION */
/******************************/

//===============================
// 1) CUT-PASTE PAGES IN RAM:
//===============================
//This function should cut-paste the given number of pages from source_va to dest_va
//if the page table at any destination page in the range is not exist, it should create it
//Hint: use ROUNDDOWN/ROUNDUP macros to align the addresses
int cut_paste_pages(uint32* page_directory, uint32 source_va, uint32 dest_va, uint32 num_of_pages)
{
	///TODO: [PROJECT MS2] [CHUNK OPERATIONS] cut_paste_pages
	// Write your code here, remove the panic and write your code
	uint32 start_dest=ROUNDDOWN(dest_va,PAGE_SIZE);
	uint32 start_src=ROUNDDOWN(source_va,PAGE_SIZE);
	uint32 current_dest_add=start_dest;
	uint32 current_src_add=start_src;
	for(uint32 l = 0; l < num_of_pages; l++)
	{
		uint32 *ptr_page_table = NULL;
		struct FrameInfo *ptr_Frame_Info = get_frame_info(page_directory, current_dest_add, &ptr_page_table);
		if(ptr_Frame_Info != NULL) {return -1;}
		current_dest_add+=PAGE_SIZE;
	}
	uint32 current_dest=start_dest;
	uint32 current_src=start_src;
	for(uint32 j = 0; j < num_of_pages; j++)
	{
		uint32 *ptr_page_table_dest=NULL;
		int table = get_page_table(page_directory, current_dest_add, &ptr_page_table_dest);
		if(table != TABLE_IN_MEMORY)
		{
			ptr_page_table_dest = create_page_table(page_directory, current_dest_add);
		}
		uint32 *ptr_page_tablesrc=NULL;
		struct FrameInfo *frame_info = get_frame_info(page_directory, current_src, &ptr_page_tablesrc);
		map_frame(page_directory, frame_info, current_dest, pt_get_page_permissions(page_directory,current_src));
		unmap_frame(page_directory,current_src);

		current_dest+=PAGE_SIZE;
		current_src+=PAGE_SIZE;
	}
	return 0;
}

//===============================
// 2) COPY-PASTE RANGE IN RAM:
//===============================
//This function should copy-paste the given size from source_va to dest_va
//if the page table at any destination page in the range is not exist, it should create it
//Hint: use ROUNDDOWN/ROUNDUP macros to align the addresses
int copy_paste_chunk(uint32* page_directory, uint32 source_va, uint32 dest_va, uint32 size)
{
	uint32 source = source_va;
	for(uint32 d = dest_va; d < dest_va+size; d+=PAGE_SIZE)
	{
		uint32 *ptr_page_table_dest=NULL;
		int table = get_page_table(page_directory, d, &ptr_page_table_dest);
		//ptr_page_table_dest points on page table
		if(table != TABLE_IN_MEMORY)
		{
			//if no page table create one
			ptr_page_table_dest = create_page_table(page_directory, d);
		}
		struct FrameInfo *ptr_Frame_Info = get_frame_info(page_directory, d, &ptr_page_table_dest);
		if(ptr_Frame_Info == NULL){
			int ret = allocate_frame(&ptr_Frame_Info);
			int s_permission = pt_get_page_permissions(page_directory,source);
			int new_permission = s_permission | PERM_WRITEABLE;
			map_frame(page_directory, ptr_Frame_Info, d, new_permission);
		}
		int d_permission = pt_get_page_permissions(page_directory,d);
		int test = (d_permission&PERM_WRITEABLE);
		//check if it's read-only
		if(test == 0){
			return -1;
		}
		source +=PAGE_SIZE;

	}
	//if frame doesn't exist create one with permissions
	uint8 *d = (uint8*)dest_va;
	uint8 *s = (uint8*)source_va;
	for(uint32 j = 0; j < size; j++)
	{
		//just copy
		d[j] = s[j];
	}
	return 0;
}

//===============================
// 3) SHARE RANGE IN RAM:
//===============================
//This function should share the given size from dest_va with the source_va
//Hint: use ROUNDDOWN/ROUNDUP macros to align the addresses
int share_chunk(uint32* page_directory, uint32 source_va,uint32 dest_va, uint32 size, uint32 perms)
{
	uint32 start_d=ROUNDDOWN(dest_va,PAGE_SIZE);
	uint32 end_d=ROUNDUP((dest_va + size),PAGE_SIZE);
	uint32 start_s=ROUNDDOWN(source_va,PAGE_SIZE);
	uint32 end_s=ROUNDUP((source_va + size),PAGE_SIZE);
	for(uint32 l = start_d; l < end_d; l+=PAGE_SIZE)
	{
		uint32 *ptr_page_table2=NULL;
		int table = get_page_table(page_directory, l, &ptr_page_table2);
		if(table != TABLE_IN_MEMORY)
		{
			ptr_page_table2 = create_page_table(page_directory, l);
		}
		struct FrameInfo *ptr_Frame_Info = get_frame_info(page_directory, l, &ptr_page_table2);
		if(ptr_Frame_Info != NULL) {return -1;}
	}
	uint32 source=start_s;
	for(uint32 j = start_d; j < end_d; j+=PAGE_SIZE)
	{
		uint32 *ptr_page_table2=NULL;
		uint32 *ptr_page_table1=NULL;
		int table = get_page_table(page_directory, source, &ptr_page_table2);
		//get_page_table(page_directory, source, &ptr_page_table1);
		struct FrameInfo *ptr_Frame_Info_source = get_frame_info(page_directory, source, &ptr_page_table2);
		map_frame(page_directory, ptr_Frame_Info_source, j, perms);
		source+=PAGE_SIZE;
		//return 0;
    }
	return 0;
}

//===============================
// 4) ALLOCATE CHUNK IN RAM:
//===============================
//This function should allocate in RAM the given range [va, va+size)
//Hint: use ROUNDDOWN/ROUNDUP macros to align the addresses
int allocate_chunk(uint32* page_directory, uint32 va, uint32 size, uint32 perms)
{
	uint32 start = ROUNDDOWN(va, PAGE_SIZE);
	uint32 end = ROUNDUP((va + size), PAGE_SIZE);
	for(uint32 i = start; i < end; i+=PAGE_SIZE)
	{
		uint32 *ptr_page_table = NULL ;
		struct FrameInfo *ptr_Frame_Info = get_frame_info(page_directory, i, &ptr_page_table);
		// this frame alloc
		if (ptr_Frame_Info != NULL) {return -1 ;}
		int table = get_page_table(page_directory, i, &ptr_page_table);
		int ret;
		if(table == TABLE_IN_MEMORY)
		{
			// allocate frame
			ret = allocate_frame(&ptr_Frame_Info);
			//no space in memory
			if (ret == E_NO_MEM) {return -1 ;}
		}
		else
		{
			//create table
			ptr_page_table = create_page_table(page_directory, i);
			// allocate frame
			ret = allocate_frame(&ptr_Frame_Info);
		}
		// map to RAM
		//ret = map_frame(page_directory, ptr_Frame_Info, va, perms);
		map_frame(page_directory, ptr_Frame_Info, i, perms);
		ptr_Frame_Info->va = i;
	}
	return 0 ;
}

/*BONUS*/
//=====================================
// 5) CALCULATE ALLOCATED SPACE IN RAM:
//=====================================
void calculate_allocated_space(uint32* page_directory, uint32 sva, uint32 eva, uint32 *num_tables, uint32 *num_pages)
{
	//TODO: [PROJECT MS2 - BONUS] [CHUNK OPERATIONS] calculate_allocated_space
	// Write your code here, remove the panic and write your code
	//panic("calculate_allocated_space() is not implemented yet...!!");
	//num of allocate page.
	uint32 start = ROUNDDOWN(sva, PAGE_SIZE);
	uint32 end = ROUNDUP(eva, PAGE_SIZE);
	uint32 num_allocated_pages=0;
	for(uint32 i = start; i < end; i+=PAGE_SIZE)
	{
		uint32*ptr_page_table=NULL;
		struct FrameInfo *ptr_Frame_Info = get_frame_info(page_directory, i, &ptr_page_table);
		if(ptr_Frame_Info != NULL){num_allocated_pages++;}
	}
	*num_pages = num_allocated_pages;
	//num of allocate tables.
	start = ROUNDDOWN(sva,PAGE_SIZE*1024);
	end = ROUNDUP(eva,PAGE_SIZE*1024);
	uint32 num_allocated_tables=0;
	for(uint32 i = start; i < end; i+=(PAGE_SIZE*1024))
	{
		uint32*ptr_page_table=NULL;
		get_page_table(page_directory, i, &ptr_page_table);
		if(ptr_page_table != NULL){num_allocated_tables++;}
	}
	*num_tables = num_allocated_tables;
}
/*BONUS*/
//=====================================
// 6) CALCULATE REQUIRED FRAMES IN RAM:
//=====================================
// calculate_required_frames:
// calculates the new allocation size required for given address+size,
// we are not interested in knowing if pages or tables actually exist in memory or the page file,
// we are interested in knowing whether they are allocated or not.
uint32 calculate_required_frames(uint32* page_directory, uint32 sva, uint32 size)
{
	//TODO: [PROJECT MS2 - BONUS] [CHUNK OPERATIONS] calculate_required_frames
	// Write your code here, remove the panic and write your code
	//panic("calculate_required_frames() is not implemented yet...!!");

	uint32 num_pages = 0;
	uint32 start_size = ROUNDDOWN(sva,PAGE_SIZE);
	uint32 end_size = ROUNDUP(sva+size,PAGE_SIZE);
	for(uint32 i = start_size; i< end_size; i+=PAGE_SIZE)
	{

		uint32*ptr_page_table = NULL;
		struct FrameInfo *ptr_Frame_Info = get_frame_info(page_directory, i, &ptr_page_table);
		if(ptr_Frame_Info == NULL){num_pages++;}
	}
	uint32 num_tables = 0;
	start_size = ROUNDDOWN(sva,PAGE_SIZE*1024);
	end_size = ROUNDUP(sva+size,PAGE_SIZE*1024);
	for(uint32 i = start_size; i < end_size; i+=PAGE_SIZE*1024)
	{
		uint32*ptr_page_table=NULL;
		get_page_table(page_directory, i, &ptr_page_table);
		if(ptr_page_table==NULL){num_tables++;}
	}
	return (num_tables + num_pages);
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
// 1) ALLOCATE USER MEMORY:
//=====================================
void allocate_user_mem(struct Env* e, uint32 virtual_address, uint32 size)
{
	// Write your code here, remove the panic and write your code
	panic("allocate_user_mem() is not implemented yet...!!");
}

//=====================================
// 2) FREE USER MEMORY:
//=====================================
//done
void free_user_mem(struct Env* e, uint32 virtual_address, uint32 size)
{
	uint32 start_va = ROUNDDOWN(virtual_address,PAGE_SIZE);
	//This function should:
	//1. Free ALL pages of the given range from the Page File
	for(uint32 i = start_va; i<start_va+size; i+=PAGE_SIZE){
		pf_remove_env_page(e, i);
		env_page_ws_invalidate(e, i);
		unmap_frame(e->env_page_directory,i);
	}
	//2. Free ONLY pages that are resident in the working set from the memory
	//3. Removes ONLY the empty page tables (i.e. not used) (no pages are mapped in the table)
	uint32 end_va= ROUNDUP(virtual_address+size,PAGE_SIZE);
	for(uint32 i = start_va; i < end_va; i+=PAGE_SIZE)
	{
		uint32*ptr_page_table=NULL;
		//ptr_page_table[PTX(i)]=0;
		int notEmpty = 0;
		get_page_table(e->env_page_directory, i, &ptr_page_table);
		if(ptr_page_table != NULL){
			for(uint32 j =0; j<1024; j++){
				if(ptr_page_table[j]!=0){
					notEmpty = 1;
					break;
				}else{
					notEmpty = 0;
				}
			}
		}
		if(notEmpty == 0){
			kfree(ptr_page_table);
			ptr_page_directory[PDX(i)]= 0;
			e->env_page_directory[PDX(i)] = 0;
		}
	}
}




//=====================================
// 2) FREE USER MEMORY (BUFFERING):
//=====================================
void __free_user_mem_with_buffering(struct Env* e, uint32 virtual_address, uint32 size)
{
	// your code is here, remove the panic and write your code
	panic("__free_user_mem_with_buffering() is not implemented yet...!!");

	//This function should:
	//1. Free ALL pages of the given range from the Page File
	//2. Free ONLY pages that are resident in the working set from the memory
	//3. Free any BUFFERED pages in the given range
	//4. Removes ONLY the empty page tables (i.e. not used) (no pages are mapped in the table)
}

//=====================================
// 3) MOVE USER MEMORY:
//=====================================
void move_user_mem(struct Env* e, uint32 src_virtual_address, uint32 dst_virtual_address, uint32 size)
{
	//TODO: [PROJECT MS3 - BONUS] [USER HEAP - KERNEL SIDE] move_user_mem
	//your code is here, remove the panic and write your code
	panic("move_user_mem() is not implemented yet...!!");

	// This function should move all pages from "src_virtual_address" to "dst_virtual_address"
	// with the given size
	// After finished, the src_virtual_address must no longer be accessed/exist in either page file
	// or main memory

	/**/
}

//=================================================================================//
//========================== END USER CHUNKS MANIPULATION =========================//
//=================================================================================//

