// kernel/shared_mem.h
#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include "types.h"

#define MAX_SHARED_REGIONS 2

struct spinlock;

struct shared_region {
  char *data;
  int size;
  int npages;
  char checksum[32];
  int refcount;
  int valid;
  struct spinlock *lock;
};

#define REGION_MODEL_WEIGHTS 0
#define REGION_TOKENIZER 1

void shared_mem_init(void);
int shared_mem_store(int region_id, char *data, int size, char *checksum);
int shared_mem_is_cached(int region_id);
int shared_mem_get(int region_id, char **data_out, int *size_out, char *checksum_out);
int shared_mem_copy_to_user(int region_id, uint64 user_addr);
void shared_mem_release(int region_id);

#endif
