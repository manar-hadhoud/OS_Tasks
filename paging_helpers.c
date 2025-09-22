
/*
 * paging_helpers.c
 *
 *  Created on: Sep 30, 2022
 *      Author: HP
 */
#include "memory_manager.h"

/*[2.1] PAGE TABLE ENTRIES MANIPULATION */
inline void pt_set_page_permissions(uint32* page_directory, uint32 virtual_address, uint32 permissions_to_set, uint32 permissions_to_clear)
{
	uint32 *ptr_page_table = NULL;
	int ret = get_page_table(page_directory, virtual_address, &ptr_page_table);
	if (ret ==  TABLE_IN_MEMORY)
	{
		ptr_page_table[PTX(virtual_address)]|=permissions_to_set;
		ptr_page_table[PTX(virtual_address)]&=(~permissions_to_clear);
		void tlb_invalidate(uint32 *page_directory, void *virtual_address);
	}
	else
	{
		panic("This virtual address not exist");
	}
}

inline int pt_get_page_permissions(uint32* page_directory, uint32 virtual_address )
{
	uint32 *ptr_page_table=NULL;
	int ret = get_page_table(page_directory, virtual_address, &ptr_page_table);
	if (ret ==  TABLE_IN_MEMORY)
	{
		uint32 per = ptr_page_table[PTX(virtual_address)] << 20;
		return (per>>20);
	}
	else
	{
		return -1;
	}
}

inline void pt_clear_page_table_entry(uint32* page_directory, uint32 virtual_address)
{
	//TODO: [PROJECT MS2] [PAGING HELPERS] pt_clear_page_table_entry
	// Write your code here, remove the panic and write your code
	//panic("pt_clear_page_table_entry() is not implemented yet...!!");
	//check if the page table is exit or not.
	uint32 * ptr_page_table=NULL;
	int exist=get_page_table(page_directory, virtual_address, &ptr_page_table);
	if(exist==TABLE_IN_MEMORY)
	{
		unmap_frame(page_directory, virtual_address);
		void tlb_invalidate(uint32 *page_directory, void *virtual_address);
	}
	else
	{
		panic("This va not exist & has no table");
	}

}

/***********************************************************************************************/

/*[2.2] ADDRESS CONVERTION*/
inline int virtual_to_physical(uint32* page_directory, uint32 virtual_address)
{
	//TODO: [PROJECT MS2] [PAGING HELPERS] virtual_to_physical
	// Write your code here, remove the panic and write your code
	//panic("virtual_to_physical() is not implemented yet...!!");
	uint32 *ptr_page_table = NULL;
	int ret = get_page_table(page_directory, virtual_address, &ptr_page_table);
	if (ret == TABLE_IN_MEMORY)
	{
		uint32 table_entry = ptr_page_table [PTX(virtual_address)];
		int fram=table_entry >> 12;
		uint32 physical_addresse=fram*PAGE_SIZE;
		return physical_addresse;
	}
	else
	{
		return -1;
	}
}

/***********************************************************************************************/

/***********************************************************************************************/
/***********************************************************************************************/
/***********************************************************************************************/
/***********************************************************************************************/
/***********************************************************************************************/

///============================================================================================
/// Dealing with page directory entry flags

inline uint32 pd_is_table_used(uint32* page_directory, uint32 virtual_address)
{
	return ( (page_directory[PDX(virtual_address)] & PERM_USED) == PERM_USED ? 1 : 0);
}

inline void pd_set_table_unused(uint32* page_directory, uint32 virtual_address)
{
	page_directory[PDX(virtual_address)] &= (~PERM_USED);
	tlb_invalidate((void *)NULL, (void *)virtual_address);
}

inline void pd_clear_page_dir_entry(uint32* page_directory, uint32 virtual_address)
{
	page_directory[PDX(virtual_address)] = 0 ;
	tlbflush();
}
