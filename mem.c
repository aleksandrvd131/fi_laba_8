//
// Created by slava on 28.11.2026.
//
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum allocator_fit_mode { ALLOCATOR_FIT_MODE_FIRST, ALLOCATOR_FIT_MODE_BEST, ALLOCATOR_FIT_MODE_WORST } allocator_fit_mode;

typedef void *(*allocate_implementation)(void *buffer, size_t block_size);
typedef void (*deallocate_implementation)(void *buffer, void *to_deallocate);

typedef enum allocator_block_state { ALLOCATOR_BLOCK_STATE_ANCILLARY, ALLOCATOR_BLOCK_STATE_OCCUPIED } allocator_block_state;

typedef void *allocator_context;
typedef void *allocator_block;

#pragma region ADDRESS BLOCK

static allocator_context *get_sorted_list_allocator_parent_context_addr(allocator_context target_manager) {
    return (allocator_context *)target_manager; // возвращаем указатель на память с мета данными
}

static void **get_sorted_list_allocator_first_block_addr(allocator_context target_manager) {
    return (void **)(get_sorted_list_allocator_parent_context_addr(target_manager) + 1); // возвращает указатель
}

static allocate_implementation *get_sorted_list_allocator_allocate_impl_addr(allocator_context target_manager) {
    return (allocate_implementation *)(get_sorted_list_allocator_first_block_addr(target_manager) + 1);
}

static deallocate_implementation *get_sorted_list_allocator_deallocate_impl_addr(allocator_context target_manager) {
    return (deallocate_implementation *)(get_sorted_list_allocator_allocate_impl_addr(target_manager) + 1);
}

static size_t get_sorted_list_allocator_meta_size() {
    return sizeof(allocator_context)            // откуда взяли память под текущий контекст
           + sizeof(void *)                     // указатель на начало списка свободных блоков
           + sizeof(allocate_implementation)    // указатель на функцию выделения
           + sizeof(deallocate_implementation); // указатель на функцию очищения
}

#pragma endregion ADDRESS BLOCK

#pragma region ANCILLARY BLOCK

static size_t get_ancillary_block_meta_size() { return sizeof(size_t) + sizeof(void *); }

static size_t *get_ancillary_block_size_addr(allocator_block block) { return (size_t *)block; }

static void **get_ancillary_block_next_block_addr_addr(allocator_block block) {
    return (void **)(get_ancillary_block_size_addr(block) + 1);
}

#pragma endregion ANCILLARY BLOCK

#pragma region OCCUPIED BLOCK

static size_t get_occupied_block_meta_size() { return sizeof(size_t) + sizeof(void *); }

#pragma endregion OCCUPIED BLOCK

int allocator_init(allocator_context init_context,       // откуда выделяем
                   allocator_context *to_init,           // под что выделяем
                   allocate_implementation allocate,     // реализация выделения блока
                   deallocate_implementation deallocate, // реализация освобождения блока
                   size_t available_space_size,          // сколько памяти доступно
                   allocator_fit_mode initial_fit_mode)  // 老师，我做这道题的时候很累, 我请你别打我
{
    void *allocator_placement;
    if (to_init == NULL) {
        return 1;
    }
    if (allocate == NULL) {
        return 2;
    }
    if (deallocate == NULL) {
        return 3;
    }
    if (get_ancillary_block_meta_size() > available_space_size) {
        return 4;
    }
    if (initial_fit_mode > 2 || initial_fit_mode < 0) {
        return 5;
    }
    allocator_placement =
        (init_context == NULL
             ? malloc(available_space_size + get_sorted_list_allocator_meta_size())
             : (*get_sorted_list_allocator_allocate_impl_addr(init_context))(
                   init_context,
                   available_space_size + get_sorted_list_allocator_meta_size())); // мне очень жаль что вам приходится это проверять
    if (allocator_placement == NULL) {
        return 6;
    }
    // init allocator meta data
    *get_sorted_list_allocator_parent_context_addr(allocator_placement) = init_context;
    *get_sorted_list_allocator_first_block_addr(allocator_placement) = (char *)allocator_placement + get_sorted_list_allocator_meta_size();
    *get_sorted_list_allocator_allocate_impl_addr(allocator_placement) = allocate;
    *get_sorted_list_allocator_deallocate_impl_addr(allocator_placement) = deallocate;

    // init first block meta data
    *get_ancillary_block_next_block_addr_addr(*get_sorted_list_allocator_first_block_addr(allocator_placement)) = NULL;
    *get_ancillary_block_size_addr(*get_sorted_list_allocator_first_block_addr(allocator_placement)) =
        available_space_size - get_ancillary_block_meta_size();
    *to_init = allocator_placement;
    return 0;
}

int allocator_deinit(allocator_context *to_deinit) {
    if (to_deinit == NULL || *to_deinit == NULL) {
        return 1;
    }
    allocator_context parent_context = *get_sorted_list_allocator_parent_context_addr(*to_deinit);
    if (parent_context == NULL) {
        free(*to_deinit);
    } else {
        (*get_sorted_list_allocator_deallocate_impl_addr(parent_context))(parent_context, *to_deinit);
    }
    *to_deinit = NULL;
    return 0;
}

int allocator_malloc(allocator_context context,      // where to take block
                     size_t block_size,              // size of using block
                     allocator_block *result_target) // where to write address
{
    if (context == NULL) {
        return 1;
    }
    if (result_target == NULL) {
        return 2;
    }
    allocate_implementation allocate_impl = *get_sorted_list_allocator_allocate_impl_addr(context);
    if (allocate_impl == NULL) {
        return 3;
    }
    *result_target = allocate_impl(context, block_size);
    if (*result_target == NULL) {
        return 4;
    }
    return 0;
}

int allocator_free(allocator_context context, allocator_block *to_deallocate) { return 0; }

int allocator_dump(allocator_context const custom_manager,
                   void (*block_dump_callback)(allocator_context const custom_manager, void const *block_local_address_shift,
                                               size_t block_size, allocator_block_state block_state));

int allocator_set_fit_mode(allocator_context target, allocator_fit_mode to_set);

void *allocator_sorted_list_allocate(void *buffer, size_t block_size) {
    (void)buffer;
    (void)block_size;
    printf("PRIVET");
    return NULL;
    a
}

void allocator_sorted_list_deallocate(void *buffer, void *to_deallocate) {
    (void)buffer;
    (void)to_deallocate;
}
int main() {
    allocator_context context = NULL;
    allocator_block block = NULL;
    int err;

    err = allocator_init(NULL, &context, allocator_sorted_list_allocate, allocator_sorted_list_deallocate, 1000, ALLOCATOR_FIT_MODE_FIRST);
    if (err != 0) {
        fprintf(stderr, "allocator_init failed with code %d\n", err);
        return err;
    }
    err = allocator_malloc(context, 100, &block);
    if (err != 0) {
        fprintf(stderr, "allocator_malloc failed with code %d\n", err);
        allocator_deinit(&context);
        return err;
    }
    err = allocator_free(context, &block);
    if (err != 0) {
        fprintf(stderr, "allocator_free failed with code %d\n", err);
        allocator_deinit(&context);
        return err;
    }
    err = allocator_deinit(&context);
    if (err != 0) {
        fprintf(stderr, "allocator_deinit failed with code %d\n", err);
        return err;
    }
    return 0;
}
