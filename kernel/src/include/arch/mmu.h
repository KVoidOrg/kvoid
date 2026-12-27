#ifndef KVOID_ARCH_MMU_H
#define KVOID_ARCH_MMU_H

#if defined(__x86_64__)
#include <arch/x86_64/mmu.h>
#endif

#include <mm/vmm/paging.h>

int mmu_get_page(
    struct pagetable_t *table, uintptr_t virt, uintptr_t *page
);
void mmu_switch_table(struct pagetable_t *table);

#endif
