#include <mm/pmm/pmm.h>
#include <mm/pmm/bitmap.h>
#include <kernel/printk.h>
#include <lib/string.h>

static uint8_t *pmm_bitmap;
static uint8_t *pmm_managed_bitmap;
static uint64_t pmm_total_pages;
static uint64_t last_free_page;

static bool align_up(
    uint64_t value,
    uint64_t alignment,
    uint64_t *result)
{
    if (result == NULL || alignment == 0 || 
        (alignment & (alignment - 1)) != 0) {
        return false;
    }

    if (value > UINT64_MAX - (alignment - 1)) {
        return false;
    }

    *result = (value + alignment - 1) & ~(alignment - 1);

    return true;
}

static uint64_t get_max_pfn(struct limine_memmap_response *memmap)
{
    uint64_t max_pfn = 0;

    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];

        if (entry->length == 0) {
            continue;
        }

        if (entry->base > UINT64_MAX - entry->length) {
            return 0;
        }

        uint64_t end = entry->base + entry->length;
        uint64_t end_pfn = end / PAGE_SIZE;

        if (end % PAGE_SIZE != 0) {
            end_pfn++;
        }

        if (end_pfn > max_pfn) {
            max_pfn = end_pfn;
        }
    }

    return max_pfn;
}

static void *phys_to_virt(uint64_t phys, struct limine_hhdm_response *hhdm)
{
    return (void *)(uintptr_t)(
        hhdm->offset + phys
    );
}

static bool find_bitmap_region(
    struct limine_memmap_response *memmap,
    uint64_t bitmap_size,
    uint64_t *result
)
{
    uint64_t allocation_size;

    if (!align_up(bitmap_size, PAGE_SIZE, &allocation_size)) {
        return false;
    }

    for (uint64_t i = 0; i < memmap->entry_count; i++) {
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

        uint64_t start;

        if (!align_up(entry->base, PAGE_SIZE, &start)) {
            continue;
        }

        uint64_t end = entry->base + entry->length;

        if (start >= end) {
            continue;
        }

        uint64_t available = end - start;

        if (allocation_size > available) {
            continue;
        }

        *result = start;
        return true;
    }

    return false;
}

static void mark_pages(
    struct limine_memmap_response *memmap,
    uint64_t bitmap_start_pfn,
    uint64_t bitmap_end_pfn
)
{
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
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
        
        uint64_t first_pfn = entry->base / PAGE_SIZE;
        if (entry->base % PAGE_SIZE != 0) {
            first_pfn++;
        }
        
        uint64_t end = entry->base + entry->length;
        uint64_t end_pfn = end / PAGE_SIZE;

        if (first_pfn >= end_pfn) {
            continue;
        }

        if (end_pfn > pmm_total_pages) {
            end_pfn = pmm_total_pages;
        }

        for (uint64_t pfn = first_pfn; pfn < end_pfn; pfn++) {
            if (pfn >= bitmap_start_pfn && pfn < bitmap_end_pfn) {
                continue;
            }

            bitmap_clear(pmm_bitmap, pfn);
            bitmap_set(pmm_managed_bitmap, pfn);
        }
    }
}

bool pmm_init(
    struct limine_memmap_response *memmap,
    struct limine_hhdm_response *hhdm
)
{
    if (memmap == NULL || hhdm == NULL) {
        return false;
    }

    uint64_t max_pfn = get_max_pfn(memmap);
    if (max_pfn == 0) {
        return false;
    }

    pmm_total_pages = max_pfn;
    last_free_page = 1;

    uint64_t bitmap_size = (max_pfn + 7) / 8;
    uint64_t total_bitmap_size = bitmap_size * 2;
    uint64_t bitmap_pages = (total_bitmap_size + PAGE_SIZE - 1) / PAGE_SIZE;

    uint64_t bitmap_phys;
    if (!find_bitmap_region(memmap, total_bitmap_size, &bitmap_phys)) {
        return false;
    }

    pmm_bitmap = phys_to_virt(bitmap_phys, hhdm);
    pmm_managed_bitmap = phys_to_virt(bitmap_phys + bitmap_size, hhdm);

    memset(pmm_bitmap, 0xFF, bitmap_size);
    memset(pmm_managed_bitmap, 0x00, bitmap_size);

    uint64_t bitmap_start_pfn = bitmap_phys / PAGE_SIZE;
    uint64_t bitmap_end_pfn = bitmap_start_pfn + bitmap_pages;

    mark_pages(memmap, bitmap_start_pfn, bitmap_end_pfn);

    bitmap_set(pmm_bitmap, 0);
    bitmap_clear(pmm_managed_bitmap, 0);

    return true;
}

bool pmm_alloc_page(uint64_t *out_phys)
{
    if (pmm_total_pages == 0 || out_phys == NULL) {
        return false;
    }

    for (uint64_t count = 0; count < pmm_total_pages; count++) {
        uint64_t index = (last_free_page + count) % pmm_total_pages;

        if (!bitmap_test(pmm_bitmap, index)) {
            bitmap_set(pmm_bitmap, index);

            last_free_page = (index + 1) % pmm_total_pages;

            *out_phys = (uint64_t)index * PAGE_SIZE;
            return true;
        }
    }

    return false;
}

bool pmm_free_page(uint64_t address)
{
    if (address % PAGE_SIZE != 0) {
        return false;
    }

    uint64_t page = address / PAGE_SIZE;

    if (page >= pmm_total_pages) {
        return false;
    }

    if (!bitmap_test(pmm_managed_bitmap, page)) {
        return false;
    }

    if (!bitmap_test(pmm_bitmap, page)) {
        return false;
    }

    bitmap_clear(pmm_bitmap, page);

    if (page < last_free_page) {
        last_free_page = page;
    }

    return true;
}
