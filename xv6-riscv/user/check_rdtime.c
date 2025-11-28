#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
    uint64 t = gettime();

    printf("time    : %lu\n", t);
    exit(0);
}