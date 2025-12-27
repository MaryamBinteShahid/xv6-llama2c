#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

// Thread stack size (1 page = 4096 bytes)
#define THREAD_STACK_SIZE 4096

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

//rdtime
uint64
sys_gettime(void)
{
  return rdtime();
}

uint64
sys_thread_create(void)
{
  uint64 fcn, arg;
  
  argaddr(0, &fcn);
  argaddr(1, &arg);
  
  return thread_create((void(*)(void*))fcn, (void*)arg);
}

uint64
sys_thread_join(void)
{
  int thread_id;
  
  argint(0, &thread_id);
  
  return thread_join(thread_id);
}

uint64
sys_thread_exit(void)
{
  thread_exit();
  return 0;  // never reached
}

uint64
sys_mutex_init(void)
{
  uint64 addr;
  
  argaddr(0, &addr);
  
  return mutex_init((int*)addr);
}

uint64
sys_mutex_lock(void)
{
  uint64 addr;
  
  argaddr(0, &addr);
  
  mutex_lock((int*)addr);
  return 0;
}

uint64
sys_mutex_unlock(void)
{
  uint64 addr;
  
  argaddr(0, &addr);
  
  mutex_unlock((int*)addr);
  return 0;
}

// Semaphore syscalls
uint64
sys_sem_init(void)
{
  uint64 addr;
  int initial_value;
  
  argaddr(0, &addr);
  argint(1, &initial_value);
  
  struct semaphore *s = (struct semaphore*)addr;
  return sem_init(s, initial_value);
}

uint64
sys_sem_wait(void)
{
  uint64 addr;
  
  argaddr(0, &addr);
  
  struct semaphore *s = (struct semaphore*)addr;
  sem_wait(s);
  return 0;
}

uint64
sys_sem_post(void)
{
  uint64 addr;
  
  argaddr(0, &addr);
  
  struct semaphore *s = (struct semaphore*)addr;
  sem_post(s);
  return 0;
}
