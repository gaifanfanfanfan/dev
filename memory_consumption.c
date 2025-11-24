#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include "memory_management.h"

void print_memory_info()
{
  printf("Memory usage information:\n");

  // Using system calls to get memory info
  FILE *status = fopen("/proc/self/status", "r");
  if (status)
  {
    char line[128];
    while (fgets(line, sizeof(line), status))
    {
      if (strstr(line, "VmSize") || strstr(line, "VmRSS") || strstr(line, "VmData"))
      {
        printf("%s", line);
      }
    }
    fclose(status);
  }
  printf("\n");
}

int main(int argc, char *argv[])
{
  if (argc != 3)
  {
    printf("Usage: %s <memory_in_mb> <duration_in_seconds>\n", argv[0]);
    return 1;
  }

  int memory_mb = atoi(argv[1]);
  int duration = atoi(argv[2]);

  if (memory_mb <= 0 || duration <= 0)
  {
    printf("Please provide positive values for memory and duration\n");
    return 1;
  }

  printf("Allocating %d MB of memory for %d seconds...\n", memory_mb, duration);

  size_t array_size = (size_t)memory_mb * 1024 * 1024;
  size_t elements = array_size / sizeof(int);

  // Allocate large array
  int *memory_block = (int *)_malloc(array_size);
  if (memory_block == NULL)
  {
    printf("Failed to allocate memory!\n");
    return 1;
  }

  printf("Memory allocated successfully at %p\n", (void *)memory_block);

  // Continuously access memory to keep it resident
  time_t start_time = time(NULL);
  time_t current_time = start_time;

  while (current_time - start_time < duration)
  {
    // Stream through array to simulate memory usage
    for (size_t i = 0; i < elements; i++)
    {
      memory_block[i] = (int)(i % 256);
    }

    // Read back to ensure memory is accessed
    int sum = 0;
    for (size_t i = 0; i < elements; i += 1000)
    {
      sum += memory_block[i];
    }

    sleep(1);
    current_time = time(NULL);

    if (current_time - start_time == duration / 2)
    {
      printf("Halfway through - current memory usage:\n");
      print_memory_info();
    }
  }

  // Free memory
  _free(memory_block);

  printf("Memory freed. Final memory usage:\n");
  print_memory_info();

  return 0;
}