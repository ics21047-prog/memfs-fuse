#include "allocator.h"
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>

#define NUM_CLASSES 4
#define CHUNK_SIZE 16384u

static const size_t class_sizes[NUM_CLASSES] = {16, 512, 4096, 8192};

typedef union header {
  struct {
    size_t size;
    unsigned is_free;
    union header *next;
  } s;
  char stub[16] __attribute__((aligned(16)));
} header_t;

static header_t *free_lists[NUM_CLASSES];
static pthread_mutex_t locks[NUM_CLASSES];

static size_t get_class(size_t size) {
  for (size_t i = 0; i < NUM_CLASSES; i++) {
    if (size <= class_sizes[i])
      return i;
  }

  return NUM_CLASSES;
}

static void *get_memory(size_t length) {
  void *memory = mmap(NULL, length, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (memory == MAP_FAILED)
    return NULL;
  return memory;
}

static int refill(size_t i) {
  size_t stride = sizeof(header_t) + class_sizes[i];
  size_t numOfBlocks = CHUNK_SIZE / stride;

  char *memory = get_memory(CHUNK_SIZE);
  if (memory == NULL) {
    return 0;
  }
  for (size_t j = 0; j < numOfBlocks; j++) {
    header_t *h = (header_t *)(memory + j * stride);
    h->s.size = class_sizes[i];
    h->s.is_free = 1;
    h->s.next = NULL;
    h->s.next = free_lists[i];
    free_lists[i] = h;
  }
  return 1;
}

void *pm_malloc(size_t size) {
  if (size == 0)
    return NULL;

  size_t classIndex = get_class(size);
  // Check for bigger size than the classes
  // Use indepentend space for this
  if (classIndex == NUM_CLASSES) {
    if (size > SIZE_MAX - sizeof(header_t))
      return NULL;

    void *memory = get_memory(size + sizeof(header_t));

    if (memory == NULL)
      return NULL;

    header_t *h = (header_t *)memory;
    h->s.is_free = 0;
    h->s.next = NULL;
    h->s.size = size;
    return h + 1;
  }

  // check for empty freelist , use refill
  pthread_mutex_lock(&locks[classIndex]);
  if (free_lists[classIndex] == NULL) {
    int check = refill(classIndex);
    if (check == 0) {
      pthread_mutex_unlock(&locks[classIndex]);
      return NULL;
    }
  }
  header_t *blockForUse = free_lists[classIndex];
  free_lists[classIndex] = blockForUse->s.next;
  pthread_mutex_unlock(&locks[classIndex]);

  blockForUse->s.next = NULL;
  blockForUse->s.is_free = 0;
  return blockForUse + 1;
}

void pm_free(void *ptr) {
  if (ptr == NULL) {
    return;
  }
  header_t *h = (header_t *)ptr - 1;
  size_t classIndex = get_class(h->s.size);

  // Check if the block is already free
  if (h->s.is_free == 1) {
    return;
  }
  // check if the address is in indepentend space
  // Must deallocated the virtual memory
  if (classIndex == NUM_CLASSES) {
    if (munmap(h, sizeof(header_t) + h->s.size) == -1)
      perror("munmap");
    return;
  }

  // Classes
  pthread_mutex_lock(&locks[classIndex]);
  h->s.next = free_lists[classIndex];
  free_lists[classIndex] = h;
  h->s.is_free = 1;
  pthread_mutex_unlock(&locks[classIndex]);
  return;
}

void pm_init() {
  for (int i = 0; i < NUM_CLASSES; i++) {
    free_lists[i] = NULL;
    pthread_mutex_init(&locks[i], NULL);
  }
}
