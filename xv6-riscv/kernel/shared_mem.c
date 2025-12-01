// kernel/shared_mem.c
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "shared_mem.h"

struct shared_region shared_regions[MAX_SHARED_REGIONS];
struct spinlock region_locks[MAX_SHARED_REGIONS];

void
shared_mem_init(void)
{
  for(int i = 0; i < MAX_SHARED_REGIONS; i++) {
    shared_regions[i].data = 0;
    shared_regions[i].size = 0;
    shared_regions[i].npages = 0;
    shared_regions[i].refcount = 0;
    shared_regions[i].valid = 0;
    shared_regions[i].lock = &region_locks[i];
    initlock(shared_regions[i].lock, "shared_region");
  }
}

int
shared_mem_store(int region_id, char *data, int size, char *checksum)
{
  if(region_id < 0 || region_id >= MAX_SHARED_REGIONS)
    return -1;
  
  if(size <= 0)
    return -1;

  struct shared_region *region = &shared_regions[region_id];
  
  acquire(region->lock);
  
  if(region->valid) {
    release(region->lock);
    return 0;
  }
  
  int npages = (size + PGSIZE - 1) / PGSIZE;
  
  char **pages = (char**)kalloc();
  if(pages == 0) {
    release(region->lock);
    return -1;
  }
  
  int i;
  for(i = 0; i < npages; i++) {
    pages[i] = kalloc();
    if(pages[i] == 0) {
      for(int j = 0; j < i; j++)
        kfree(pages[j]);
      kfree(pages);
      release(region->lock);
      return -1;
    }
  }
  
  struct proc *p = myproc();
  int copied = 0;
  for(i = 0; i < npages; i++) {
    int to_copy = size - copied;
    if(to_copy > PGSIZE)
      to_copy = PGSIZE;
    
    if(copyin(p->pagetable, pages[i], (uint64)data + copied, to_copy) < 0) {
      for(int j = 0; j <= i; j++)
        kfree(pages[j]);
      kfree(pages);
      release(region->lock);
      return -1;
    }
    
    copied += to_copy;
  }
  
  region->data = (char*)pages;
  region->size = size;
  region->npages = npages;
  
  for(i = 0; i < 32; i++)
    region->checksum[i] = checksum[i];
  
  region->valid = 1;
  region->refcount = 0;
  
  release(region->lock);
  return 0;
}

int
shared_mem_is_cached(int region_id)
{
  if(region_id < 0 || region_id >= MAX_SHARED_REGIONS)
    return 0;
  
  struct shared_region *region = &shared_regions[region_id];
  
  acquire(region->lock);
  int cached = region->valid;
  release(region->lock);
  
  return cached;
}

int
shared_mem_get(int region_id, char **data_out, int *size_out, char *checksum_out)
{
  if(region_id < 0 || region_id >= MAX_SHARED_REGIONS)
    return -1;
  
  struct shared_region *region = &shared_regions[region_id];
  
  acquire(region->lock);
  
  if(!region->valid) {
    release(region->lock);
    return -1;
  }
  
  *data_out = region->data;
  *size_out = region->size;
  
  for(int i = 0; i < 32; i++)
    checksum_out[i] = region->checksum[i];
  
  region->refcount++;
  
  release(region->lock);
  return 0;
}

int
shared_mem_copy_to_user(int region_id, uint64 user_addr)
{
  if(region_id < 0 || region_id >= MAX_SHARED_REGIONS)
    return -1;
  
  struct shared_region *region = &shared_regions[region_id];
  
  acquire(region->lock);
  
  if(!region->valid) {
    release(region->lock);
    return -1;
  }
  
  int size = region->size;
  int npages = region->npages;
  char **pages = (char**)region->data;
  
  release(region->lock);
  
  struct proc *p = myproc();
  int copied = 0;
  
  for(int i = 0; i < npages; i++) {
    int to_copy = size - copied;
    if(to_copy > PGSIZE)
      to_copy = PGSIZE;
    
    if(copyout(p->pagetable, user_addr + copied, pages[i], to_copy) < 0) {
      return -1;
    }
    
    copied += to_copy;
  }
  
  return 0;
}

void
shared_mem_release(int region_id)
{
  if(region_id < 0 || region_id >= MAX_SHARED_REGIONS)
    return;
  
  struct shared_region *region = &shared_regions[region_id];
  
  acquire(region->lock);
  if(region->refcount > 0)
    region->refcount--;
  release(region->lock);
}
