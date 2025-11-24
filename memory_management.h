#ifndef MEMORY_MANAGEMENT_H
#define MEMORY_MANAGEMENT_H

#include <stddef.h>
#include <stdbool.h>
#include <time.h>
// Memory block header structure
typedef struct block_header
{
  size_t size;
  struct block_header *next;
  struct block_header *prev;
  bool is_free;
} block_header_t;

// Function prototypes
void *_malloc(size_t size);
void _free(void *ptr);

// Helper functions
void initialize_memory_pool();
void split_block(block_header_t *block, size_t size);
void merge_blocks(block_header_t *block);
void return_memory_to_os();

// Global variables
extern block_header_t *free_list;
extern block_header_t *allocated_list;
extern void *heap_start;
extern size_t total_heap_size;

#endif