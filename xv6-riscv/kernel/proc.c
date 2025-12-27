#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

#define THREAD_STACK_SIZE 4096

struct cpu cpus[NCPU];

struct proc proc[NPROC];

// Global semaphore table (for user-space semaphores and mutexes)
#define MAX_SEMAPHORES 128
struct semaphore semaphores[MAX_SEMAPHORES];
struct spinlock sem_table_lock;

struct proc *initproc;

int nextpid = 1;
struct spinlock pid_lock;

extern void forkret(void);
static void freeproc(struct proc *p);

extern char trampoline[]; // trampoline.S

// helps ensure that wakeups of wait()ing
// parents are not lost. helps obey the
// memory model when using p->parent.
// must be acquired before any p->lock.
struct spinlock wait_lock;

// Allocate a page for each process's kernel stack.
// Map it high in memory, followed by an invalid
// guard page.

void
proc_mapstacks(pagetable_t kpgtbl)
{
  struct proc *p;
  
  for(p = proc; p < &proc[NPROC]; p++) {
    char *pa = kalloc();
    if(pa == 0)
      panic("kalloc");
    uint64 va = KSTACK((int) (p - proc));
    kvmmap(kpgtbl, va, (uint64)pa, PGSIZE, PTE_R | PTE_W);
  }
}

// initialize the proc table.
void
procinit(void)
{
  struct proc *p;
  
  initlock(&pid_lock, "nextpid");
  initlock(&wait_lock, "wait_lock");
  initlock(&sem_table_lock, "sem_table");
  
  // Initialize semaphore 0 as a binary semaphore for mutex use
  semaphores[0].value = 1;
  initlock(&semaphores[0].lock, "mutex_semaphore");
  
  for(p = proc; p < &proc[NPROC]; p++) {
      initlock(&p->lock, "proc");
      p->state = UNUSED;
      p->kstack = KSTACK((int) (p - proc));
  }
}

// Must be called with interrupts disabled,
// to prevent race with process being moved
// to a different CPU.
int
cpuid()
{
  int id = r_tp();
  return id;
}

// Return this CPU's cpu struct.
// Interrupts must be disabled.
struct cpu*
mycpu(void)
{
  int id = cpuid();
  struct cpu *c = &cpus[id];
  return c;
}

// Return the current struct proc *, or zero if none.
struct proc*
myproc(void)
{
  push_off();
  struct cpu *c = mycpu();
  struct proc *p = c->proc;
  pop_off();
  return p;
}

int
allocpid()
{
  int pid;
  
  acquire(&pid_lock);
  pid = nextpid;
  nextpid = nextpid + 1;
  release(&pid_lock);

  return pid;
}

// Look in the process table for an UNUSED proc.
// If found, initialize state required to run in the kernel,
// and return with p->lock held.
// If there are no free procs, or a memory allocation fails, return 0.
// Look in the process table for an UNUSED proc.
// If found, initialize state required to run in the kernel,
// and return with p->lock held.
// If there are no free procs, or a memory allocation fails, return 0.
static struct proc*
allocproc(void)
{
  struct proc *p;

  for(p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if(p->state == UNUSED) {
      goto found;
    } else {
      release(&p->lock);
    }
  }
  return 0;

found:
  p->pid = allocpid();
  p->state = USED;

  // THREAD INITIALIZATIONS
  p->is_thread = 0;
  p->parent_proc = 0;
  p->thread_id = 0;
  p->thread_stack = 0;
  p->stack_size = 0;
  p->pagetable_refcnt = 0;  // Will be set properly later

  // Allocate a trapframe page.
  if((p->trapframe = (struct trapframe *)kalloc()) == 0){
    freeproc(p);
    release(&p->lock);
    return 0;
  }

  // An empty user page table.
  p->pagetable = proc_pagetable(p);
  if(p->pagetable == 0){
    freeproc(p);
    release(&p->lock);
    return 0;
  }

  // Set up new context to start executing at forkret,
  // which returns to user space.
  memset(&p->context, 0, sizeof(p->context));
  p->context.ra = (uint64)forkret;
  p->context.sp = p->kstack + PGSIZE;
  
  // Initialize FPU state (for eager save/restore)
  for (int i = 0; i < 32; i++)
    p->context.f[i] = 0;     // clear all FP registers

  p->fcsr = 0;               // clear FP control/status register
  p->used_fpu = 0;           // mark FPU as unused initially

  return p;
}
static void
freeproc(struct proc *p)
{
  if(p->trapframe)
    kfree((void*)p->trapframe);
  p->trapframe = 0;
  
  if(p->pagetable){
    if(p->is_thread){
      // Only unmap up to the current size of the process
      // Use the global trampoline and trapframe constants
      uvmunmap(p->pagetable, 0, PGROUNDUP(p->sz)/PGSIZE, 0); 

      uvmunmap(p->pagetable, TRAMPOLINE, 1, 0);
      uvmunmap(p->pagetable, TRAPFRAME, 1, 0);

      freewalk(p->pagetable);
    } else {
      // Main process: free everything
      proc_freepagetable(p->pagetable, p->sz);
    }
  }
  
 
  p->pagetable = 0;
  p->sz = 0;
  p->pid = 0;
  p->parent = 0;
  p->name[0] = 0;
  p->chan = 0;
  p->killed = 0;
  p->xstate = 0;
  p->is_thread = 0;
  p->state = UNUSED;
}
// Create a user page table for a given process, with no user memory,
// but with trampoline and trapframe pages.
pagetable_t
proc_pagetable(struct proc *p)
{
  pagetable_t pagetable;

  // An empty page table.
  pagetable = uvmcreate();
  if(pagetable == 0)
    return 0;

  // map the trampoline code (for system call return)
  // at the highest user virtual address.
  // only the supervisor uses it, on the way
  // to/from user space, so not PTE_U.
  if(mappages(pagetable, TRAMPOLINE, PGSIZE,
              (uint64)trampoline, PTE_R | PTE_X) < 0){
    uvmfree(pagetable, 0);
    return 0;
  }

  // map the trapframe page just below the trampoline page, for
  // trampoline.S.
  if(mappages(pagetable, TRAPFRAME, PGSIZE,
              (uint64)(p->trapframe), PTE_R | PTE_W) < 0){
    uvmunmap(pagetable, TRAMPOLINE, 1, 0);
    uvmfree(pagetable, 0);
    return 0;
  }

  return pagetable;
}

// Free a process's page table, and free the
// physical memory it refers to.
void
proc_freepagetable(pagetable_t pagetable, uint64 sz)
{
  uvmunmap(pagetable, TRAMPOLINE, 1, 0);
  uvmunmap(pagetable, TRAPFRAME, 1, 0);
  uvmfree(pagetable, sz);
}

// Set up first user process.
void
userinit(void)
{
  struct proc *p;

  p = allocproc();
  initproc = p;
  
  p->cwd = namei("/");

  p->state = RUNNABLE;

  release(&p->lock);
}

// Grow or shrink user memory by n bytes.
// Return 0 on success, -1 on failure.
int
growproc(int n)
{
  uint64 sz;
  struct proc *p = myproc();

  sz = p->sz;
  if(n > 0){
    if(sz + n > TRAPFRAME) {
      return -1;
    }
    if((sz = uvmalloc(p->pagetable, sz, sz + n, PTE_W)) == 0) {
      return -1;
    }
  } else if(n < 0){
    sz = uvmdealloc(p->pagetable, sz, sz + n);
  }
  p->sz = sz;
  return 0;
}

// Create a new process, copying the parent.
// Sets up child kernel stack to return as if from fork() system call.
int
kfork(void)
{
  int i, pid;
  struct proc *np;
  struct proc *p = myproc();

  // Allocate process.
  if((np = allocproc()) == 0){
    return -1;
  }

  // Copy user memory from parent to child.
  if(uvmcopy(p->pagetable, np->pagetable, p->sz) < 0){
    freeproc(np);
    release(&np->lock);
    return -1;
  }
  np->sz = p->sz;

  // copy saved user registers.
  *(np->trapframe) = *(p->trapframe);

  // Cause fork to return 0 in the child.
  np->trapframe->a0 = 0;

  // increment reference counts on open file descriptors.
  for(i = 0; i < NOFILE; i++)
    if(p->ofile[i])
      np->ofile[i] = filedup(p->ofile[i]);
  np->cwd = idup(p->cwd);

  safestrcpy(np->name, p->name, sizeof(p->name));

  pid = np->pid;

  release(&np->lock);

  acquire(&wait_lock);
  np->parent = p;
  release(&wait_lock);

  acquire(&np->lock);
  np->state = RUNNABLE;
  release(&np->lock);

  return pid;
}

// Pass p's abandoned children to init.
// Caller must hold wait_lock.
void
reparent(struct proc *p)
{
  struct proc *pp;

  for(pp = proc; pp < &proc[NPROC]; pp++){
    if(pp->parent == p){
      pp->parent = initproc;
      wakeup(initproc);
    }
  }
}

// Exit the current process.  Does not return.
// An exited process remains in the zombie state
// until its parent calls wait().
void
kexit(int status)
{
  struct proc *p = myproc();

  if(p == initproc)
    panic("init exiting");

  // Close all open files.
  for(int fd = 0; fd < NOFILE; fd++){
    if(p->ofile[fd]){
      struct file *f = p->ofile[fd];
      fileclose(f);
      p->ofile[fd] = 0;
    }
  }

  begin_op();
  iput(p->cwd);
  end_op();
  p->cwd = 0;

  acquire(&wait_lock);

  // Give any children to init.
  reparent(p);

  // Parent might be sleeping in wait().
  wakeup(p->parent);
  
  acquire(&p->lock);

  p->xstate = status;
  p->state = ZOMBIE;

  release(&wait_lock);

  // Jump into the scheduler, never to return.
  sched();
  panic("zombie exit");
}

// Wait for a child process to exit and return its pid.
// Return -1 if this process has no children.
int
kwait(uint64 addr)
{
  struct proc *pp;
  int havekids, pid;
  struct proc *p = myproc();

  acquire(&wait_lock);

  for(;;){
    // Scan through table looking for exited children.
    havekids = 0;
    for(pp = proc; pp < &proc[NPROC]; pp++){
      if(pp->parent == p){
        // make sure the child isn't still in exit() or swtch().
        acquire(&pp->lock);

        havekids = 1;
        if(pp->state == ZOMBIE){
          // Found one.
          pid = pp->pid;
          if(addr != 0 && copyout(p->pagetable, addr, (char *)&pp->xstate,
                                  sizeof(pp->xstate)) < 0) {
            release(&pp->lock);
            release(&wait_lock);
            return -1;
          }
          freeproc(pp);
          release(&pp->lock);
          release(&wait_lock);
          return pid;
        }
        release(&pp->lock);
      }
    }

    // No point waiting if we don't have any children.
    if(!havekids || killed(p)){
      release(&wait_lock);
      return -1;
    }
    
    // Wait for a child to exit.
    sleep(p, &wait_lock);  //DOC: wait-sleep
  }
}

// Per-CPU process scheduler.
// Each CPU calls scheduler() after setting itself up.
// Scheduler never returns.  It loops, doing:
//  - choose a process to run.
//  - swtch to start running that process.
//  - eventually that process transfers control
//    via swtch back to the scheduler.
void
scheduler(void)
{
  struct proc *p;
  struct cpu *c = mycpu();

  c->proc = 0;
  for(;;){
    // The most recent process to run may have had interrupts
    // turned off; enable them to avoid a deadlock if all
    // processes are waiting. Then turn them back off
    // to avoid a possible race between an interrupt
    // and wfi.
    intr_on();
    intr_off();

    int found = 0;
    for(p = proc; p < &proc[NPROC]; p++) {
      acquire(&p->lock);
      if(p->state == RUNNABLE) {
        // Switch to chosen process.  It is the process's job
        // to release its lock and then reacquire it
        // before jumping back to us.
        p->state = RUNNING;
        c->proc = p;
        swtch(&c->context, &p->context);

        // Process is done running for now.
        // It should have changed its p->state before coming back.
        c->proc = 0;
        found = 1;
      }
      release(&p->lock);
    }
    if(found == 0) {
      // nothing to run; stop running on this core until an interrupt.
      asm volatile("wfi");
    }
  }
}

// Switch to scheduler.  Must hold only p->lock
// and have changed proc->state. Saves and restores
// intena because intena is a property of this
// kernel thread, not this CPU. It should
// be proc->intena and proc->noff, but that would
// break in the few places where a lock is held but
// there's no process.
void
sched(void)
{
  int intena;
  struct proc *p = myproc();

  if(!holding(&p->lock))
    panic("sched p->lock");
  if(mycpu()->noff != 1)
    panic("sched locks");
  if(p->state == RUNNING)
    panic("sched RUNNING");
  if(intr_get())
    panic("sched interruptible");

  intena = mycpu()->intena;
  swtch(&p->context, &mycpu()->context);
  mycpu()->intena = intena;
}

// Give up the CPU for one scheduling round.
void
yield(void)
{
  struct proc *p = myproc();
  acquire(&p->lock);
  p->state = RUNNABLE;
  sched();
  release(&p->lock);
}

// A fork child's very first scheduling by scheduler()
// will swtch to forkret.
void
forkret(void)
{
  extern char userret[];
  static int first = 1;
  struct proc *p = myproc();

  // Still holding p->lock from scheduler.
  release(&p->lock);

  if (first) {
    // File system initialization must be run in the context of a
    // regular process (e.g., because it calls sleep), and thus cannot
    // be run from main().
    fsinit(ROOTDEV);

    first = 0;
    // ensure other cores see first=0.
    __sync_synchronize();

    // We can invoke kexec() now that file system is initialized.
    // Put the return value (argc) of kexec into a0.
    p->trapframe->a0 = kexec("/init", (char *[]){ "/init", 0 });
    if (p->trapframe->a0 == -1) {
      panic("exec");
    }
  }

  // return to user space, mimicing usertrap()'s return.
  prepare_return();
  uint64 satp = MAKE_SATP(p->pagetable);
  uint64 trampoline_userret = TRAMPOLINE + (userret - trampoline);
  ((void (*)(uint64))trampoline_userret)(satp);
}

// Sleep on channel chan, releasing condition lock lk.
// Re-acquires lk when awakened.
void
sleep(void *chan, struct spinlock *lk)
{
  struct proc *p = myproc();
  
  // Must acquire p->lock in order to
  // change p->state and then call sched.
  // Once we hold p->lock, we can be
  // guaranteed that we won't miss any wakeup
  // (wakeup locks p->lock),
  // so it's okay to release lk.

  acquire(&p->lock);  //DOC: sleeplock1
  release(lk);

  // Go to sleep.
  p->chan = chan;
  p->state = SLEEPING;

  sched();

  // Tidy up.
  p->chan = 0;

  // Reacquire original lock.
  release(&p->lock);
  acquire(lk);
}

// Wake up all processes sleeping on channel chan.
// Caller should hold the condition lock.
void
wakeup(void *chan)
{
  struct proc *p;

  for(p = proc; p < &proc[NPROC]; p++) {
    if(p != myproc()){
      acquire(&p->lock);
      if(p->state == SLEEPING && p->chan == chan) {
        p->state = RUNNABLE;
      }
      release(&p->lock);
    }
  }
}

// Kill the process with the given pid.
// The victim won't exit until it tries to return
// to user space (see usertrap() in trap.c).
int
kkill(int pid)
{
  struct proc *p;

  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid){
      p->killed = 1;
      if(p->state == SLEEPING){
        // Wake process from sleep().
        p->state = RUNNABLE;
      }
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

void
setkilled(struct proc *p)
{
  acquire(&p->lock);
  p->killed = 1;
  release(&p->lock);
}

int
killed(struct proc *p)
{
  int k;
  
  acquire(&p->lock);
  k = p->killed;
  release(&p->lock);
  return k;
}

// Copy to either a user address, or kernel address,
// depending on usr_dst.
// Returns 0 on success, -1 on error.
int
either_copyout(int user_dst, uint64 dst, void *src, uint64 len)
{
  struct proc *p = myproc();
  if(user_dst){
    return copyout(p->pagetable, dst, src, len);
  } else {
    memmove((char *)dst, src, len);
    return 0;
  }
}

// Copy from either a user address, or kernel address,
// depending on usr_src.
// Returns 0 on success, -1 on error.
int
either_copyin(void *dst, int user_src, uint64 src, uint64 len)
{
  struct proc *p = myproc();
  if(user_src){
    return copyin(p->pagetable, dst, src, len);
  } else {
    memmove(dst, (char*)src, len);
    return 0;
  }
}

// Print a process listing to console.  For debugging.
// Runs when user types ^P on console.
// No lock to avoid wedging a stuck machine further.
void
procdump(void)
{
  static char *states[] = {
  [UNUSED]    "unused",
  [USED]      "used",
  [SLEEPING]  "sleep ",
  [RUNNABLE]  "runble",
  [RUNNING]   "run   ",
  [ZOMBIE]    "zombie"
  };
  struct proc *p;
  char *state;

  printf("\n");
  for(p = proc; p < &proc[NPROC]; p++){
    if(p->state == UNUSED)
      continue;
    if(p->state >= 0 && p->state < NELEM(states) && states[p->state])
      state = states[p->state];
    else
      state = "???";
    printf("%d %s %s", p->pid, state, p->name);
    printf("\n");
  }
}

void thread_start(void) {
    struct proc *p = myproc();
    void (*f)(void*) = (void (*)(void*))p->trapframe->a0;
    void *arg = (void*)p->trapframe->a1;
    f(arg);
    thread_exit();
}


// Create a new thread
// Create a new thread
int
thread_create(void (*start_routine)(void*), void *arg)
{
  struct proc *np;
  struct proc *p = myproc();
  uint64 sz;

  // 1. Allocate a proc struct (gives the thread its own physical Trapframe)
  if((np = allocproc()) == 0)
    return -1;

  // 2. Map the parent's current memory into the thread's new pagetable
  // We use the same physical pages (shallow copy)
  if(thread_uvmcopy(p->pagetable, np->pagetable, p->sz) < 0){
    freeproc(np);
    release(&np->lock);
    return -1;
  }

  // 3. Allocate a new User Stack
  acquire(&p->lock);
  sz = PGROUNDUP(p->sz);
  
  // Allocate in parent's page table first
  if(uvmalloc(p->pagetable, sz, sz + PGSIZE, PTE_W) == 0){
    release(&p->lock);
    return -1;
  }
  
  // 4. CRITICAL: Map that same physical stack into the THREAD's page table
  uint64 pa = walkaddr(p->pagetable, sz);
  if(mappages(np->pagetable, sz, PGSIZE, pa, PTE_R|PTE_W|PTE_U) != 0){
    // If this fails, the address space is corrupted; simpler to panic in dev
    panic("thread_create: mappages");
  }

  // Synchronize the size across the process group
  p->sz = sz + PGSIZE;
  np->sz = p->sz;
  release(&p->lock);

  // 5. Setup registers for the thread
*(np->trapframe) = *(p->trapframe);   // Copy parent state
  np->trapframe->epc = (uint64)start_routine; 
  np->trapframe->sp = sz + PGSIZE;      // Top of new stack
  np->trapframe->a0 = (uint64)arg;      // Argument for increment(void *arg)
  
  // Cause the "return value" of the system call in the CHILD thread 
  // to not overwrite our start_routine or args
  // (In fork, this is np->trapframe->a0 = 0)

  np->is_thread = 1;
  np->parent_proc = p;
  np->parent = p;

  // Copy housekeeping info
  for(int i = 0; i < NOFILE; i++)
    if(p->ofile[i])
      np->ofile[i] = filedup(p->ofile[i]);
  np->cwd = idup(p->cwd);
  safestrcpy(np->name, p->name, sizeof(p->name));

  np->is_thread = 1;
  np->parent_proc = p;
  np->parent = p;
  np->state = RUNNABLE;

  int tid = np->pid;
  release(&np->lock);

  return tid;
}
// Wait for thread to complete
int
thread_join(int thread_id)
{
  struct proc *np;
  struct proc *p = myproc();
  int found;
  
  acquire(&wait_lock);
  for(;;) {
    found = 0;
    for(np = proc; np < &proc[NPROC]; np++) {
      acquire(&np->lock);
      // Use np->pid here because that's what thread_create returns
      if(np->is_thread && np->parent_proc == p && np->pid == thread_id) {
        found = 1;
        if(np->state == ZOMBIE) {
          freeproc(np);
          release(&np->lock);
          release(&wait_lock);
          return 0;
        }
      }
      release(&np->lock);
    }
    if(!found || killed(p)) {
      release(&wait_lock);
      return -1;
    }
    sleep(p, &wait_lock);
  }
}
// Exit current thread
void
thread_exit(void)
{
  struct proc *p = myproc();
  
  if(!p->is_thread) {
    panic("thread_exit called on non-thread");
  }
  
  // Close all open files
  for(int i = 0; i < NOFILE; i++) {
    if(p->ofile[i]) {
      struct file *f = p->ofile[i];
      fileclose(f);
      p->ofile[i] = 0;
    }
  }
  
  begin_op();
  iput(p->cwd);
  end_op();
  p->cwd = 0;

  acquire(&wait_lock);
  
  // Wake up parent (the main process)
  wakeup(p->parent_proc);
  
  acquire(&p->lock);

  p->xstate = 0;
  p->state = ZOMBIE;

  release(&wait_lock);

  // Jump into the scheduler
  sched();
  
  panic("thread_exit: zombie exit");
}

int
mutex_init(int *m)
{
  struct proc *p = myproc();
  int zero = 0;
  
  // Copy semaphore index to user space (for now, use -1 for "uninitialized")
  // In a real implementation, we'd allocate from semaphore table
  return copyout(p->pagetable, (uint64)m, (char*)&zero, sizeof(int));
}

// Improved mutex using semaphore-based synchronization
// The mutex is implemented as a binary semaphore (value 1 = unlocked, 0 = locked)
void
mutex_lock(int *m)
{
  struct proc *p = myproc();
  uint64 pa = walkaddr(p->pagetable, (uint64)m);
  if(pa == 0) panic("mutex_lock: address not mapped");

  // Create a binary semaphore embedded with the mutex
  // We use the global sem_table_lock for synchronization
  struct semaphore *binary_sem = &semaphores[0];  // Use first semaphore as mutex
  
  // Wait on the binary semaphore (P operation)
  sem_wait(binary_sem);
}

void
mutex_unlock(int *m)
{
  struct proc *p = myproc();
  uint64 pa = walkaddr(p->pagetable, (uint64)m);
  if(pa == 0) panic("mutex_unlock: address not mapped");

  // Release the binary semaphore (V operation)
  struct semaphore *binary_sem = &semaphores[0];  // Use first semaphore as mutex
  sem_post(binary_sem);
}

// Semaphore implementation
// Allocates and initializes a semaphore with initial value
int
sem_init(struct semaphore *s, int initial_value)
{
  initlock(&s->lock, "semaphore");
  s->value = initial_value;
  return 0;
}

// Semaphore wait (P operation)
// Decrements the semaphore value
// If value becomes negative, the calling process sleeps
void
sem_wait(struct semaphore *s)
{
  acquire(&s->lock);
  
  // Decrement semaphore value
  s->value--;
  
  // If value is negative, sleep on this semaphore
  if(s->value < 0) {
    sleep((void*)s, &s->lock);
  }
  
  release(&s->lock);
}

// Semaphore post (V operation)
// Increments the semaphore value
// If there are waiting processes, wakes one up
void
sem_post(struct semaphore *s)
{
  acquire(&s->lock);
  
  s->value++;
  
  // Wake up one waiting process if any
  if(s->value <= 0) {
    wakeup((void*)s);
  }
  
  release(&s->lock);
}