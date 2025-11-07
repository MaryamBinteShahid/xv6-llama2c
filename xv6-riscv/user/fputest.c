#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// Sum of squares
double sum_squares(double start, double stop, double step) {
  double s = 0.0;
  for (double x = start; x <= stop + 1e-12; x += step)
    s += x * x;
  return s;
}

// Sum of cubes
double sum_cubes(double start, double stop, double step) {
  double s = 0.0;
  for (double x = start; x <= stop + 1e-12; x += step)
    s += x * x * x;
  return s;
}

int
main(void)
{
  int pid;
  double parent_first = sum_squares(1.0, 50.0, 0.5);

  pid = fork();
  if (pid < 0) {
    printf("fork failed\n");
    exit(1);
  } else if (pid == 0) {
    // Child process
    double c = sum_cubes(1.0, 50.0, 0.5);
    printf("Child sum of cubes = %f\n", c);
    exit(0);
  } else {
    // Parent process
    double parent_second = sum_squares(50.5, 100.0, 0.5);
    double total = parent_first + parent_second;
    wait(0);
    printf("Parent total sum of squares = %f\n", total);

    exit(0);
  }
}

