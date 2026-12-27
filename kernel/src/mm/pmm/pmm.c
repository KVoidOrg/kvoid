#include <mm/pmm/pmm.h>
#include <mm/pmm/bitmap.h>
#include <mm/hhdm.h>
#include <arch/mmu.h>
#include <kernel/printk.h>
#include <lib/align.h>
#include <lib/string.h>

static uint8_t *pmm_bitmap;
static uint8_t *pmm_managed_bitmap;
static uintptr_t pmm_total_pages;
static uintptr_t last_free_page;

static uintptr_t get_max_pfn(struct limine_memmap_response *memmap)
{
    uintptr_t max_pfn = 0;

    for (uintptr_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];

        if (entry->length == 0) {
            continue;
        }

        if (entry->base > UINT64_MAX - entry->length) {
            return 0;
        }

        uintptr_t end = entry->base + entry->length;
        uintptr_t end_pfn = end / PAGE_SIZE;

        if (end % PAGE_SIZE != 0) {
            end_pfn++;
        }

        if (end_pfn > max_pfn) {
            max_pfn = end_pfn;
        }
    }

    return max_pfn;
}

static int find_bitmap_region(
    struct limine_memmap_response *memmap,
    uintptr_t bitmap_size,
    uintptr_t *result
)
{
    uintptr_t allocation_size = align_up(bitmap_size, PAGE_SIZE);

    for (uintptr_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE) {
            continue;
        }

        if (entry->length == 0) {
            continue;
        }

        if (entry->base > UINT64_MAX - entry->length) {
            continue;
        }

        uintptr_t start = align_up(entry->base, PAGE_SIZE);
        uintptr_t end = entry->base + entry->length;

        if (start >= end) {
            continue;
        }

        uintptr_t available = end - start;

        if (allocation_size > available) {
            continue;
        }

        *result = start;
        return 0;
    }

    return -1;
}

static void mark_pages(
    struct limine_memmap_response *memmap,
    uintptr_t bitmap_start_pfn,
    uintptr_t bitmap_end_pfn
)
{
    for (uintptr_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE) {
            continue;
        }

        if (entry->length == 0) {
            continue;
        }

        if (entry->base > UINT64_MAX - entry->length) {
            continue;
        }
        
        uintptr_t first_pfn = entry->base / PAGE_SIZE;
        if (entry->base % PAGE_SIZE != 0) {
            first_pfn++;
        }
        
        uintptr_t end = entry->base + entry->length;
        uintptr_t end_pfn = end / PAGE_SIZE;

        if (first_pfn >= end_pfn) {
            continue;
        }

        if (end_pfn > pmm_total_pages) {
            end_pfn = pmm_total_pages;
        }

        for (uintptr_t pfn = first_pfn; pfn < end_pfn; pfn++) {
            if (pfn >= bitmap_start_pfn && pfn < bitmap_end_pfn) {
                continue;
            }

            bitmap_clear(pmm_bitmap, pfn);
            bitmap_set(pmm_managed_bitmap, pfn);
        }
    }
}

int pmm_init(struct limine_memmap_response *memmap)
{
    if (memmap == NULL) {
        return -1;
    }

    uintptr_t max_pfn = get_max_pfn(memmap);
    if (max_pfn == 0) {
        return -1;
    }

    pmm_total_pages = max_pfn;
    last_free_page = 1;

    uintptr_t bitmap_size = (max_pfn + 7) / 8;
    uintptr_t total_bitmap_size = bitmap_size * 2;
    uintptr_t bitmap_pages = (total_bitmap_size + PAGE_SIZE - 1) / PAGE_SIZE;

    uintptr_t bitmap_phys = 0;
    if (find_bitmap_region(memmap, total_bitmap_size, &bitmap_phys) < 0) {
        return -1;
    }

    pmm_bitmap = phys_to_virt(bitmap_phys);
    pmm_managed_bitmap = phys_to_virt(bitmap_phys + bitmap_size);

    memset(pmm_bitmap, 0xFF, bitmap_size);
    memset(pmm_managed_bitmap, 0x00, bitmap_size);

    uintptr_t bitmap_start_pfn = bitmap_phys / PAGE_SIZE;
    uintptr_t bitmap_end_pfn = bitmap_start_pfn + bitmap_pages;

    mark_pages(memmap, bitmap_start_pfn, bitmap_end_pfn);

    bitmap_set(pmm_bitmap, 0);
    bitmap_clear(pmm_managed_bitmap, 0);

    return 0;
}

int pmm_alloc_page(uintptr_t *out_phys)
{
    if (pmm_total_pages == 0 || out_phys == NULL) {
        return -1;
    }

    for (uintptr_t count = 0; count < pmm_total_pages; count++) {
        uintptr_t index = (last_free_page + count) % pmm_total_pages;

        if (!bitmap_test(pmm_bitmap, index)) {
            bitmap_set(pmm_bitmap, index);

            last_free_page = (index + 1) % pmm_total_pages;

            *out_phys = (uintptr_t)index * PAGE_SIZE;
            return 0;
        }
    }

    return -1;
}

int pmm_free_page(uintptr_t address)
{
    if (address % PAGE_SIZE != 0) {
        return -1;
    }

    uintptr_t page = address / PAGE_SIZE;

    if (page >= pmm_total_pages) {
        return -1;
    }

    if (!bitmap_test(pmm_managed_bitmap, page)) {
        return -1;
    }

    if (!bitmap_test(pmm_bitmap, page)) {
        return -1;
    }

    bitmap_clear(pmm_bitmap, page);

    if (page < last_free_page) {
        last_free_page = page;
    }

    return 0;
}
