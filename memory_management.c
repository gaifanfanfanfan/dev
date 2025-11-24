#include "memory_management.h"
#include <unistd.h>
#include <string.h>
#include <stdint.h>

// Global variables
block_header_t *free_list = NULL;
block_header_t *allocated_list = NULL;
void *heap_start = NULL;
size_t total_heap_size = 0;

// Alignment for memory blocks
#define ALIGNMENT 8
#define ALIGN(size) (((size) + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1))
#define HEADER_SIZE ALIGN(sizeof(block_header_t))
#define MIN_BLOCK_SIZE (HEADER_SIZE + ALIGNMENT)

void *_malloc(size_t size)
{
  if (size == 0)
  {
    return NULL;
  }

  // Calculate total size needed (header + aligned data)
  size_t total_size = ALIGN(size) + HEADER_SIZE;
  if (total_size < MIN_BLOCK_SIZE)
  {
    total_size = MIN_BLOCK_SIZE;
  }

  // Search free list for suitable block
  block_header_t *current = free_list;
  block_header_t *best_fit = NULL;

  // Best fit algorithm
  while (current != NULL)
  {
    if (current->is_free && current->size >= total_size)
    {
      if (best_fit == NULL || current->size < best_fit->size)
      {
        best_fit = current;
      }
    }
    current = current->next;
  }

  // If suitable block found in free list
  if (best_fit != NULL)
  {
    // Split block if it's significantly larger than needed
    if (best_fit->size >= total_size + MIN_BLOCK_SIZE)
    {
      split_block(best_fit, total_size);
    }

    best_fit->is_free = false;

    // Remove from free list
    if (best_fit->prev)
      best_fit->prev->next = best_fit->next;
    if (best_fit->next)
      best_fit->next->prev = best_fit->prev;
    if (free_list == best_fit)
      free_list = best_fit->next;

    // Add to allocated list
    best_fit->next = allocated_list;
    best_fit->prev = NULL;
    if (allocated_list != NULL)
    {
      allocated_list->prev = best_fit;
    }
    allocated_list = best_fit;

    return (void *)((char *)best_fit + HEADER_SIZE);
  }

  // No suitable free block found, request more memory from OS
  void *block = sbrk(total_size);
  if (block == (void *)-1)
  {
    return NULL; // sbrk failed
  }

  // Initialize new block
  block_header_t *new_block = (block_header_t *)block;
  new_block->size = total_size;
  new_block->is_free = false;
  new_block->next = allocated_list;
  new_block->prev = NULL;

  if (allocated_list != NULL)
  {
    allocated_list->prev = new_block;
  }
  allocated_list = new_block;

  // Update heap tracking
  if (heap_start == NULL)
  {
    heap_start = block;
  }
  total_heap_size += total_size;

  return (void *)((char *)new_block + HEADER_SIZE);
}

void _free(void *ptr)
{
  if (ptr == NULL)
  {
    return;
  }

  // Get block header from user pointer
  block_header_t *block = (block_header_t *)((char *)ptr - HEADER_SIZE);

  if (!block->is_free)
  {
    block->is_free = true;

    // Remove from allocated list
    if (block->prev)
      block->prev->next = block->next;
    if (block->next)
      block->next->prev = block->prev;
    if (allocated_list == block)
      allocated_list = block->next;

    // Add to free list
    block->next = free_list;
    block->prev = NULL;
    if (free_list != NULL)
    {
      free_list->prev = block;
    }
    free_list = block;

    // Merge adjacent free blocks to reduce fragmentation
    merge_blocks(block);

    // Check if we can return memory to OS (simplified approach)
    return_memory_to_os();
  }
  // If block was already free, it's undefined behavior - we do nothing
}

void split_block(block_header_t *block, size_t size)
{
  size_t remaining_size = block->size - size;
  if (remaining_size >= MIN_BLOCK_SIZE)
  {
    // Create new free block from remaining space
    block_header_t *new_block = (block_header_t *)((char *)block + size);
    new_block->size = remaining_size;
    new_block->is_free = true;
    new_block->prev = block;
    new_block->next = block->next;

    if (block->next)
    {
      block->next->prev = new_block;
    }
    block->next = new_block;
    block->size = size;

    // Add new block to free list
    new_block->next = free_list;
    if (free_list != NULL)
    {
      free_list->prev = new_block;
    }
    free_list = new_block;
  }
}

void merge_blocks(block_header_t *block)
{
  // Merge with next block if it exists and is free
  block_header_t *next_block = (block_header_t *)((char *)block + block->size);
  if (next_block != NULL && next_block->is_free)
  {
    // Remove next_block from free list
    if (next_block->prev)
      next_block->prev->next = next_block->next;
    if (next_block->next)
      next_block->next->prev = next_block->prev;
    if (free_list == next_block)
      free_list = next_block->next;

    // Merge blocks
    block->size += next_block->size;
    block->next = next_block->next;
    if (block->next)
    {
      block->next->prev = block;
    }
  }

  // Merge with previous block if it exists and is free
  if (block->prev != NULL && block->prev->is_free)
  {
    block_header_t *prev_block = block->prev;

    // Remove current block from free list
    if (block->prev)
      block->prev->next = block->next;
    if (block->next)
      block->next->prev = block->prev;
    if (free_list == block)
      free_list = block->next;

    // Merge with previous block
    prev_block->size += block->size;
    prev_block->next = block->next;
    if (prev_block->next)
    {
      prev_block->next->prev = prev_block;
    }

    block = prev_block;
  }
}

void return_memory_to_os()
{
  // Simplified approach: if the last block in heap is free and large enough,
  // return it to OS (this is a basic implementation)
  if (free_list != NULL)
  {
    block_header_t *current = free_list;
    block_header_t *last_free = NULL;

    // Find the last block in memory (simplified)
    while (current != NULL)
    {
      if (last_free == NULL || (char *)current > (char *)last_free)
      {
        last_free = current;
      }
      current = current->next;
    }

    // If last_free is at the end of heap and large enough, return it
    if (last_free != NULL && (char *)last_free + last_free->size == (char *)heap_start + total_heap_size)
    {
      if (last_free->size > 4096)
      { // Only return large blocks (1 page)
        // Remove from free list
        if (last_free->prev)
          last_free->prev->next = last_free->next;
        if (last_free->next)
          last_free->next->prev = last_free->prev;
        if (free_list == last_free)
          free_list = last_free->next;

        // Return memory to OS
        total_heap_size -= last_free->size;
        brk((char *)heap_start + total_heap_size);
      }
    }
  }
}