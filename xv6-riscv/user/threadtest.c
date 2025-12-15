#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int counter = 0;
int lock;


void increment(void *arg) {
    for (int i = 0; i < 1000; i++) {
        mutex_lock(&lock);
        counter++;
        mutex_unlock(&lock);
    }
    thread_exit();
}

int main(int argc, char *argv[]) {
    printf("Thread test starting...\n");
    
    mutex_init(&lock);
    
    printf("Creating threads...\n");
    int t1 = thread_create(increment, 0);
    int t2 = thread_create(increment, 0);
    
    if(t1 < 0 || t2 < 0) {
        printf("Thread creation failed\n");
        exit(1);
    }
    
    printf("Threads created: %d, %d\n", t1, t2);
    printf("Waiting for threads...\n");
    
    thread_join(t1);
    thread_join(t2);
    
    printf("Counter: %d (should be 2000)\n", counter);
    
    if(counter == 2000) {
        printf("TEST PASSED!\n");
    } else {
        printf("TEST FAILED!\n");
    }
    
    exit(0);
}
