#include "allocator.h"

#include <stdint.h>
#include <stdlib.h>

typedef struct {
    allocator_context parent;
    allocator_block first_free_block;
    allocate_implementation alloc;
    deallocate_implementation dealloc;
    allocator_fit_mode fit_mode;
    size_t total_size;
} manager_meta;

typedef struct {
    size_t size;
    void *next_free_block;
} block_meta;

static size_t align_up(size_t size, size_t align) { return (size + align - 1) / align * align; }

static size_t get_manager_meta_size(void) { return align_up(sizeof(manager_meta), sizeof(block_meta)); }

int allocator_init(allocator_context init_context, allocator_context *to_init, allocate_implementation allocate,
                   deallocate_implementation deallocate, size_t available_space_size, allocator_fit_mode initial_fit_mode) {
    if (to_init == NULL) {
        return 1;
    }
    if (allocate == NULL) {
        return 2;
    }
    if (deallocate == NULL) {
        return 3;
    }

    size_t meta_size = get_manager_meta_size();
    if (available_space_size < sizeof(block_meta) || available_space_size > SIZE_MAX - meta_size) {
        return 4;
    }

    if (initial_fit_mode != ALLOCATOR_FIT_MODE_FIRST && initial_fit_mode != ALLOCATOR_FIT_MODE_BEST &&
        initial_fit_mode != ALLOCATOR_FIT_MODE_WORST) {
        return 5;
    }

    size_t total_alloc_size = available_space_size + meta_size;
    void *allocator_placement = NULL;

    if (init_context == NULL) {
        allocator_placement = malloc(total_alloc_size);
    } else {
        manager_meta *parent_meta = (manager_meta *)init_context;
        allocator_placement = parent_meta->alloc(init_context, total_alloc_size);
    }

    if (allocator_placement == NULL) {
        return 6;
    }

    manager_meta *meta = (manager_meta *)allocator_placement;
    block_meta *first_block = (block_meta *)((char *)allocator_placement + meta_size);

    meta->parent = init_context;
    meta->first_free_block = first_block;
    meta->alloc = allocate;
    meta->dealloc = deallocate;
    meta->fit_mode = initial_fit_mode;
    meta->total_size = available_space_size;

    first_block->size = available_space_size - sizeof(block_meta);
    first_block->next_free_block = NULL;

    *to_init = allocator_placement;
    return 0;
}

int allocator_deinit(allocator_context *to_deinit) {
    if (to_deinit == NULL || *to_deinit == NULL) {
        return 1;
    }

    manager_meta *meta = (manager_meta *)(*to_deinit);
    allocator_context parent_context = meta->parent;

    if (parent_context == NULL) {
        free(*to_deinit);
    } else {
        manager_meta *parent_meta = (manager_meta *)parent_context;
        parent_meta->dealloc(parent_context, *to_deinit);
    }

    *to_deinit = NULL;
    return 0;
}

int allocator_malloc(allocator_context context, size_t block_size, allocator_block *result_target) {
    if (context == NULL) {
        return 1;
    }
    if (result_target == NULL) {
        return 2;
    }

    manager_meta *meta = (manager_meta *)context;
    *result_target = meta->alloc(context, block_size);
    if (*result_target == NULL) {
        return 3;
    }

    return 0;
}

int allocator_free(allocator_context context, allocator_block *to_deallocate) {
    if (context == NULL) {
        return 1;
    }
    if (to_deallocate == NULL || *to_deallocate == NULL) {
        return 2;
    }

    manager_meta *meta = (manager_meta *)context;
    meta->dealloc(context, *to_deallocate);
    *to_deallocate = NULL;

    return 0;
}

int allocator_dump(allocator_context const custom_manager,
                   void (*block_dump_callback)(allocator_context const *custom_manager, void const *block_local_address_shift,
                                               size_t block_size, allocator_block_state block_state)) {
    if (custom_manager == NULL) {
        return 1;
    }
    if (block_dump_callback == NULL) {
        return 2;
    }

    manager_meta const *meta = (manager_meta const *)custom_manager;
    char const *heap_start = (char const *)custom_manager + get_manager_meta_size();
    char const *heap_end = heap_start + meta->total_size;

    block_meta const *cur = (block_meta const *)heap_start;
    block_meta const *free_cur = (block_meta const *)meta->first_free_block;

    while ((char const *)cur < heap_end) {
        if ((char const *)cur + sizeof(block_meta) > heap_end || (char const *)cur + sizeof(block_meta) + cur->size > heap_end) {
            return 3;
        }

        allocator_block_state state;
        if (cur == free_cur) {
            state = ALLOCATOR_BLOCK_STATE_ANCILLARY;
            free_cur = (block_meta const *)free_cur->next_free_block;
        } else {
            state = ALLOCATOR_BLOCK_STATE_OCCUPIED;
        }

        void const *shift = (void const *)(uintptr_t)((char const *)cur - heap_start);
        block_dump_callback(&custom_manager, shift, cur->size, state);

        cur = (block_meta const *)((char const *)cur + sizeof(block_meta) + cur->size);
    }

    return 0;
}

int allocator_set_fit_mode(allocator_context target, allocator_fit_mode to_set) {
    if (target == NULL) {
        return 1;
    }
    if (to_set != ALLOCATOR_FIT_MODE_FIRST && to_set != ALLOCATOR_FIT_MODE_BEST && to_set != ALLOCATOR_FIT_MODE_WORST) {
        return 2;
    }

    manager_meta *meta = (manager_meta *)target;
    meta->fit_mode = to_set;
    return 0;
}

void *allocator_sorted_list_allocate(void *buffer, size_t block_size) {
    if (buffer == NULL) {
        return NULL;
    }

    size_t align = sizeof(allocator_block);
    if (block_size > SIZE_MAX - align) {
        return NULL;
    }
    // Если нужен точный размер без выравнивания — замените на: size_t needed_size = block_size;
    size_t needed_size = align_up(block_size, align);

    manager_meta *meta = (manager_meta *)buffer;

    block_meta *cur_prev = NULL;
    block_meta *cur = (block_meta *)meta->first_free_block;

    block_meta *best_prev = NULL;
    block_meta *best = NULL;

    while (cur != NULL) {
        if (cur->size >= needed_size) {
            if (meta->fit_mode == ALLOCATOR_FIT_MODE_FIRST) {
                best_prev = cur_prev;
                best = cur;
                break;
            } else if (meta->fit_mode == ALLOCATOR_FIT_MODE_BEST) {
                if (best == NULL || cur->size < best->size) {
                    best_prev = cur_prev;
                    best = cur;
                    if (best->size == needed_size) {
                        break;
                    }
                }
            } else {
                if (best == NULL || cur->size > best->size) {
                    best_prev = cur_prev;
                    best = cur;
                }
            }
        }

        cur_prev = cur;
        cur = (block_meta *)cur->next_free_block;
    }

    if (best == NULL) {
        return NULL;
    }

    size_t remaining = best->size - needed_size;

    if (remaining >= sizeof(block_meta)) {
        block_meta *new_free = (block_meta *)((char *)best + sizeof(block_meta) + needed_size);
        new_free->size = remaining - sizeof(block_meta);
        new_free->next_free_block = best->next_free_block;

        if (best_prev == NULL) {
            meta->first_free_block = new_free;
        } else {
            best_prev->next_free_block = new_free;
        }

        best->size = needed_size;
    } else {
        if (best_prev == NULL) {
            meta->first_free_block = best->next_free_block;
        } else {
            best_prev->next_free_block = best->next_free_block;
        }
    }

    best->next_free_block = buffer;
    return (void *)(best + 1);
}

void allocator_sorted_list_deallocate(void *buffer, void *to_deallocate) {
    if (buffer == NULL || to_deallocate == NULL) {
        return;
    }

    manager_meta *meta = (manager_meta *)buffer;
    char *heap_start = (char *)buffer + get_manager_meta_size();
    char *heap_end = heap_start + meta->total_size;

    block_meta *block = (block_meta *)to_deallocate - 1;

    if ((uintptr_t)block < (uintptr_t)heap_start || (uintptr_t)block + sizeof(block_meta) > (uintptr_t)heap_end) {
        return;
    }

    if (block->next_free_block != buffer) {
        return;
    }

    block_meta *prev = NULL;
    block_meta *next = (block_meta *)meta->first_free_block;

    while (next != NULL && (uintptr_t)block > (uintptr_t)next) {
        prev = next;
        next = (block_meta *)next->next_free_block;
    }

    if (next == block) {
        return;
    }

    block->next_free_block = next;
    if (prev == NULL) {
        meta->first_free_block = block;
    } else {
        prev->next_free_block = block;
    }

    if (next != NULL && (char *)block + sizeof(block_meta) + block->size == (char *)next) {
        block->next_free_block = next->next_free_block;
        block->size += sizeof(block_meta) + next->size;
    }

    if (prev != NULL && (char *)prev + sizeof(block_meta) + prev->size == (char *)block) {
        prev->next_free_block = block->next_free_block;
        prev->size += sizeof(block_meta) + block->size;
    }
}
