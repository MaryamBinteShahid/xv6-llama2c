#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "stringlib.h"

// Union to safely convert between float and void*
typedef union {
    float f;
    void* ptr;
} float_void_union;

void* float_to_voidptr(float f) {
    float_void_union converter;
    converter.f = f;
    return converter.ptr;
}

double sum_squares(double start, double stop, double step) {
  double s = 0.0;
  for (double x = start; x <= stop + 1e-12; x += step)
    s += x * x;
  return s;
}

double sum_cubes(double start, double stop, double step) {
  double s = 0.0;
  for (double x = start; x <= stop + 1e-12; x += step)
    s += x * x * x;
  return s;
}

int main(void) {
  int pid;
  char buffer[128];
  double parent_first = sum_squares(1.0, 50.0, 0.5);

  pid = fork();
  if (pid < 0) {
    printf("fork failed\n");
    exit(1);
  } else if (pid == 0) {
    // Child process
    double c = sum_cubes(1.0, 50.0, 0.5);
    sprintf1(buffer, "Child sum of cubes = %f", float_to_voidptr((float)c));
    printf("%s\n", buffer);
    exit(0);
  } else {
    // Parent process
    double parent_second = sum_squares(50.5, 100.0, 0.5);
    double total = parent_first + parent_second;
    wait(0);
    sprintf1(buffer, "Parent total sum of squares = %f", float_to_voidptr((float)total));
    printf("%s\n", buffer);
    exit(0);
  }
}
