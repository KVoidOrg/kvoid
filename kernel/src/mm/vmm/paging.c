#include <mm/vmm/paging.h>
#include <mm/pmm/pmm.h>
#include <mm/hhdm.h>
#include <arch/mmu.h>
#include <kernel/printk.h>
#include <lib/align.h>
#include <lib/string.h>

struct pagetable_t *kernel_pagetable = NULL;

extern char ld_text_start[], ld_text_end[];
extern char ld_rodata_start[], ld_rodata_end[];
extern char ld_data_start[], ld_data_end[];

int paging_init(
    struct limine_memmap_response *memmap,
    struct limine_executable_address_response *exec_addr
)
{
    uintptr_t *top_level = NULL;
    if (pmm_alloc_page((uintptr_t*)&kernel_pagetable) < 0 ||
        pmm_alloc_page((uintptr_t*)&top_level) < 0) {
        printk(LOG_FAIL, "Unable to allocate kernel page table.\n");
        return -1;
    }

    uintptr_t virt_base = exec_addr->virtual_base;
    uintptr_t phys_base = exec_addr->physical_base;

    kernel_pagetable =
        (struct pagetable_t *)phys_to_virt((uintptr_t)kernel_pagetable);

    kernel_pagetable->top_level = phys_to_virt((uintptr_t)top_level);

    memset(kernel_pagetable->top_level, 0, PAGE_SIZE);

    // Map ELF sections.

    uintptr_t map_table[3][3] = {
        { (uintptr_t)ld_text_start, (uintptr_t)ld_text_end,
            MAP_READ },
        { (uintptr_t)ld_rodata_start, (uintptr_t)ld_rodata_end,
            MAP_READ | MAP_NX },
        { (uintptr_t)ld_data_start, (uintptr_t)ld_data_end,
            MAP_READ | MAP_WRITE |MAP_NX }
    };

    for (int i = 0; i < 3; i++) {
        uintptr_t start = map_table[i][0];
        uintptr_t end = map_table[i][1];
        uintptr_t flags = map_table[i][2];
        for (uintptr_t addr = start; addr < end; addr += PAGE_SIZE) {
            if (paging_map(
                kernel_pagetable, addr, addr - virt_base + phys_base, flags
            ) < 0) {
                printk(LOG_FAIL, "Unable to map kernel ELF sections.\n");
                return -1;
            }
        }
    }

    // Map memory map
    for (uintptr_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];

        uintptr_t base = align_down(entry->base, PAGE_SIZE);
        uintptr_t end = align_up(entry->base + entry->length, PAGE_SIZE);

        uintptr_t virt = 0;

        for (uintptr_t phys = base; phys < end; phys += PAGE_SIZE) {
            virt = (uintptr_t)phys_to_virt(phys);
            if (paging_map(kernel_pagetable,
                virt, phys, MAP_READ | MAP_WRITE) < 0) {
                    printk(LOG_FAIL, "Unable to map memory map.\n");
                    return -1;
                }
        }
    }

    mmu_switch_table(kernel_pagetable);

    return 0;
}

int paging_map(
    struct pagetable_t *table, uintptr_t virt, uintptr_t phys,
    uintptr_t flags
)
{
    uintptr_t *page_entry = NULL;
    if (mmu_get_page(table, virt, (uintptr_t*)&page_entry) < 0) {
        return -1;
    }

    *page_entry = phys | flags;
    return 0;
}
