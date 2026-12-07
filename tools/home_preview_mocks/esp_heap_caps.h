#pragma once
#include <stddef.h>
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
#define MALLOC_CAP_DMA 4
static inline size_t heap_caps_get_largest_free_block(int c) { (void)c; return 80000; }
