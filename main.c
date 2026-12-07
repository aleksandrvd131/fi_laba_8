#include "allocator.h"
#include "list.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_fit_mode(char const *arg, allocator_fit_mode *out_mode) {
    if (strcmp(arg, "first") == 0 || strcmp(arg, "0") == 0) {
        *out_mode = ALLOCATOR_FIT_MODE_FIRST;
        return 0;
    }
    if (strcmp(arg, "best") == 0 || strcmp(arg, "1") == 0) {
        *out_mode = ALLOCATOR_FIT_MODE_BEST;
        return 0;
    }
    if (strcmp(arg, "worst") == 0 || strcmp(arg, "2") == 0) {
        *out_mode = ALLOCATOR_FIT_MODE_WORST;
        return 0;
    }
    return 1;
}

static void dump_callback(allocator_context const *custom_manager, void const *block_local_address_shift, size_t block_size,
                          allocator_block_state block_state) {
    (void)custom_manager;
    printf("[0x%zx|%zu] (%s)\n", (size_t)(uintptr_t)block_local_address_shift, block_size,
           block_state == ALLOCATOR_BLOCK_STATE_ANCILLARY ? "FREE" : "OCCUPIED");
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Использование: %s <heap_size> <first|best|worst> <commands_file>\n", argv[0]);
        return 1;
    }

    char *endptr = NULL;
    if (argv[1][0] == '-') {
        fprintf(stderr, "Размер кучи должен быть положительным числом\n");
        return 1;
    }
    size_t available_space_size = (size_t)strtoull(argv[1], &endptr, 10);
    if (*argv[1] == '\0' || *endptr != '\0' || available_space_size == 0) {
        fprintf(stderr, "Некорректный размер кучи: %s\n", argv[1]);
        return 1;
    }

    allocator_fit_mode fit_mode;
    if (parse_fit_mode(argv[2], &fit_mode) != 0) {
        fprintf(stderr, "Некорректный режим поиска (ожидается first/best/worst или 0/1/2): %s\n", argv[2]);
        return 1;
    }

    char const *filepath = argv[3];
}
