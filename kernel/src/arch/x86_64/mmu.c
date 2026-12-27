#include <arch/mmu.h>
#include <mm/pmm/pmm.h>
#include <mm/hhdm.h>
#include <lib/string.h>

static int mmu_new_level(
    uintptr_t **level, uintptr_t entry
)
{
    uintptr_t *new_level = NULL;
    if (pmm_alloc_page((uintptr_t*)&new_level) < 0) {
        return -1;
    }

    memset(phys_to_virt((uintptr_t)new_level), 0, PAGE_SIZE);
    (*level)[entry] = (uintptr_t)new_level | MAP_READ | MAP_WRITE | MAP_USER;

    *level = phys_to_virt((uintptr_t)new_level);

    return 0;
}

int mmu_get_page(
    struct pagetable_t *table, uintptr_t virt, uintptr_t *page
)
{
    uintptr_t *level = table->top_level;
    uintptr_t entry = 0;
    if (level == NULL) {
        return -1;
    }

    for (size_t idx = 3; idx > 0; idx--) {
        entry = ((virt >> (12 + 9 * idx)) & 0x1FF);
        uintptr_t *next_level = (uintptr_t *)level[entry];

        if (((uintptr_t)next_level & MAP_READ) == 0) {
            if (mmu_new_level(&level, entry) < 0) {
                return -1;
            }
            // mmu_new_level sets level to the next level.
        } else {
            level = phys_to_virt((uintptr_t)next_level & PAGE_MASK);
        }
    }

    entry = (virt >> 12) & 0x1FF;
    *page = (uintptr_t)&level[entry];

    return 0;
}

void mmu_switch_table(struct pagetable_t *table)
{
    uintptr_t phys = (uintptr_t)virt_to_phys((uintptr_t)table->top_level);

    __asm__ volatile (
        "mov %0, %%cr3"
        : : "r"(phys)
    );
}
