/*
    Copyright 2026 Kashi

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    =========== VMM ===========

    VMM serves as the manager for KAOS' virtual memory.
    It is responsible for calculating, allocating, and freeing virtual memory.

    ===========================
*/
#include "include/vmm.hh"

using namespace kaos;

/**
 * utility to create a new address space
 * @return a pointer to the new address space structure, or nullptr if allocation failed
 */
address_space_t* vmm::create_address_space() {
    // allocate a new page directory
    auto* pd = pmm::alloc_page();
    if(!pd) return nullptr; // no free pages available

    // zero it
    pmm::memset(pd, 0, PAGE_SIZE);

    // create the address space structure
    //auto* as = new address_space_t();
    //as->page_directory = reinterpret_cast<uint32_t*>(pd);

    //return as;
    return 0;
}

/**
 * utility to destroy an address space and free its resources
 * @param as the address space to destroy
 */
void vmm::destroy_address_space(address_space_t* as) {
    if(!as) return;

    // free the page directory
    pmm::free_page(reinterpret_cast<void*>(as->page_directory));
}

/**
 * initializes the VMM
 * @return the address of the kernel's page directory
 */
uint32_t vmm::init() {
    // create the kernel's page directory
    uint32_t kpd = (uint32_t)(pmm::alloc_page());

    if(!kpd) {
        // no free pages available
        __asm__ volatile("hlt");
        return 0;
    }

    // zero it
    pmm::memset(reinterpret_cast<void*>(kpd), 0, PAGE_SIZE);

    // set page directory as active
    set_page_directory(kpd);

    // identity map the first 4MB of memory
    identity_map(0x00000000, 0x00400000, P | W);

    return kpd;
}

/**
 * identity maps a range of virtual addresses to physical addresses
 * @param start the starting virtual address
 * @param end the ending virtual address
 * @param flags the flags to set for the PTE
 */
void vmm::identity_map(uint32_t start, uint32_t end, uint32_t flags) {
    // get the page directory
    auto* pd = get_page_directory();

    // loop through the range of addresses
    for(uint32_t addr = start; addr < end; addr += PAGE_SIZE) {
        // get the page directory index and page table index
        uint32_t pd_index = (addr >> 22) & 0x3FF;
        uint32_t pt_index = (addr >> 12) & 0x3FF;

        // check if the page table exists
        if(!(pd[pd_index] & P)) {
            // allocate a new page table
            uint32_t pt = (uint32_t)(pmm::alloc_page());
            pmm::memset(reinterpret_cast<void*>(pt), 0, PAGE_SIZE);

            // set the page directory entry
            pd[pd_index] = pt | P | W;
        }

        // set the page table entry
        auto* pt = reinterpret_cast<uint32_t*>(pd[pd_index] & 0xFFFFF000);
        pt[pt_index] = (addr & 0xFFFFF000) | flags;
    }
}

/**
 * maps a virtual address to a physical address with given flags
 * @param vaddr the virtual address
 * @param paddr the physical address
 * @param flags the flags to set for the PTE
 * @param as the address space to map the virtual address in
 */
void vmm::map(uint32_t vaddr, uint32_t paddr, uint32_t flags, address_space_t* as) {
    // extract pd and pt indices
    uint32_t pd_index = (vaddr >> 22) & 0x3FF; // first 10 bits
    uint32_t pt_index = (vaddr >> 12) & 0x3FF; // middle 10 bits

    // get the page directory and check if pde[pd_index] is present
    auto* physical_pd = as->page_directory;

    if(!(physical_pd[pd_index] & P)) {
        // allocate a new page table
        auto* pt = pmm::alloc_page();
        pmm::memset(pt, 0, PAGE_SIZE);

        uint32_t pde_flags = P | W; // present and writable

        if(flags & PTE_U) {
            pde_flags |= U; // user accessible
        }

        // set the page directory entry with the new page table
        physical_pd[pd_index] = (uint32_t)pt | pde_flags; // present and writable
    }

    // get page table
    uint32_t* pt = reinterpret_cast<uint32_t*>(physical_pd[pd_index] & 0xFFFFF000);
    pt[pt_index] = (paddr & 0xFFFFF000) | flags; // set the page table entry

    // invalidate the TLB for this virtual address
    flush_tlb(vaddr, as);
}

/**
 * maps a virtual address to a big physical page (4MB) with given flags
 * @param vaddr the virtual address
 * @param paddr the physical address
 * @param flags the flags to set for the PDE
 * @param as the address space to map the virtual address in
 * @note vaddr and paddr MUST be aligned to 4MB
 */
void vmm::map4m(uint32_t vaddr, uint32_t paddr, uint32_t flags, address_space_t* as) {
    // extract pd index
    uint32_t pd_index = (vaddr >> 22) & 0x3FF; // first 10 bits
    auto* physical_pd = as->page_directory;

    // paddr must be aligned to 4MB
    physical_pd[pd_index] = (paddr & 0xFFC00000) | flags | PS; // set the page directory entry with 4MB page size
    flush_tlb(vaddr, as);
}

/**
 * unmaps a virtual address
 * basically removes the mapping from the page table and invalidates the TLB for that address
 * @param vaddr the virtual address to unmap
 * @param as the address space to unmap the virtual address in
 * @note this does not free the physical page, it just removes the mapping
 * @note if your goal is to free the physical page as well, `pmm::free_page(vaddr)` should be called after this function
 */
void vmm::unmap(uint32_t vaddr, address_space_t* as) {
    // extract pd and pt indices
    uint32_t pd_index = (vaddr >> 22) & 0x3FF; // first 10 bits
    uint32_t pt_index = (vaddr >> 12) & 0x3FF; // middle 10 bits

    // get the page directory and check if pde[pd_index] is present
    auto* physical_pd = as->page_directory;

    if(!(physical_pd[pd_index] & P)) return; // page table not present, nothing to unmap

    // get page table
    uint32_t* pt = reinterpret_cast<uint32_t*>(physical_pd[pd_index] & 0xFFFFF000);
    pt[pt_index] = 0; // clear the page table entry

    // invalidate the TLB for this virtual address
    flush_tlb(vaddr, as);
}

/* --- UTILITIES --- */

/**
 * gets the physical address corresponding to a virtual address
 */
uint32_t vmm::get_paddr(uint32_t vaddr, address_space_t* as) {
    // extract pd and pt indices
    uint32_t pd_index = (vaddr >> 22) & 0x3FF; // first 10 bits
    uint32_t pt_index = (vaddr >> 12) & 0x3FF; // middle 10 bits

    // get the page directory and check if pde[pd_index] is present
    auto* physical_pd = as ? as->page_directory : get_page_directory();

    if(!(physical_pd[pd_index] & P)) return 0; // page table not present

    // get page table
    uint32_t* pt = reinterpret_cast<uint32_t*>(physical_pd[pd_index] & 0xFFFFF000);
    if(!(pt[pt_index] & P)) return 0; // page not present

    return pt[pt_index] & 0xFFFFF000; // return the physical address
}

/**
 * assembly wrapper over invlpg to invalidate the TLB for a specific virtual address
 */
void vmm::flush_tlb(uint32_t vaddr, address_space_t* as) {
    __asm__ volatile("invlpg (%0)" ::"r"(vaddr) : "memory");
}

/**
 * save page directory to CR3
 */
void vmm::set_page_directory(uint32_t pd) {
    // set the page directory by writing to CR3
    __asm__ volatile("mov %0, %%cr3" :: "r"(pd));
}

/**
 * gets the page directory from CR3
 */
uint32_t* vmm::get_page_directory() {
    uint32_t pd;
    __asm__ volatile("mov %%cr3, %0" : "=r"(pd));
    return reinterpret_cast<uint32_t*>(pd);
}

/**
 * simple utility to enable paging once ready
 */
void vmm::enable_paging() {
    // enable paging by setting CR0.PG (31st bit) to 1
    uint32_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));      // get current cr0
    cr0 |= 0x80000000;                                  // 31st bit
    __asm__ volatile("mov %0, %%cr0" :: "r"(cr0));
}

/**
 * utility to switch to a different address space (for processes)
 */
void vmm::switch_as(address_space_t* as) {
    if(!as || !as->page_directory) return; // invalid address space

    // set the page directory to the new address space
    set_page_directory(reinterpret_cast<uint32_t>(as->page_directory));
}

// C wrappers of the C++ functions
extern "C" {
    // main methods
    uint32_t vmm_init() { return vmm::init(); }
    void vmm_identity_map(uint32_t start, uint32_t end, uint32_t flags) { vmm::identity_map(start, end, flags); }
    void vmm_map(uint32_t vaddr, uint32_t paddr, uint32_t flags, address_space_t* as) { vmm::map(vaddr, paddr, flags, as); }
    void vmm_map4m(uint32_t vaddr, uint32_t paddr, uint32_t flags, address_space_t* as) { vmm::map4m(vaddr, paddr, flags, as); }
    void vmm_unmap(uint32_t vaddr, address_space_t* as) { vmm::unmap(vaddr, as); }

    // utilities
    address_space_t* vmm_create_address_space() { return vmm::create_address_space(); }
    void vmm_destroy_address_space(address_space_t* as) { vmm::destroy_address_space(as); }
    uint32_t vmm_get_paddr(uint32_t vaddr, address_space_t* as) { return vmm::get_paddr(vaddr, as); }
    uint32_t* vmm_get_page_directory() { return vmm::get_page_directory(); }
    void vmm_set_page_directory(uint32_t pd) { vmm::set_page_directory(pd); }
    void vmm_enable_paging() { vmm::enable_paging(); }
    void vmm_flush_tlb(uint32_t vaddr, address_space_t* as) { vmm::flush_tlb(vaddr, as); }
    void vmm_switch_as(address_space_t* as) { vmm::switch_as(as); }
}