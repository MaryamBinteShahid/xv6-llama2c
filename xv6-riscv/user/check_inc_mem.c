#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int megabytes = 200;   
  int bytes = megabytes * 1024 * 1024;

  char *p = sbrk(bytes);
  if(p == (char*)-1){
    printf("Allocation of %d MB failed\n", megabytes);
  } else {
    printf("Successfully allocated %d MB!\n", megabytes);
  }
  exit(0);
}
