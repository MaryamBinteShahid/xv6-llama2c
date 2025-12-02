#ifndef XV6_STDINT
#define XV6_STDINT

typedef unsigned int uint;

#endif




#ifndef XV6_STDLIB_H
#define XV6_STDLIB_H

#include <stddef.h>  // for size_t

// calloc: allocate and zero memory
void *calloc(size_t nmemb, size_t size);

// binary search: works on sorted arrays
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *));

// quicksort
//void qsort(void *base, size_t nmemb, size_t size,
//           int (*compar)(const void *, const void *));


void qsort(void *base, int nmemb, int size,
           int (*compar)(const void *, const void *));


// convert string to int
int stdlib_atoi(const char *str);

// convert string to float
double atof(const char *str);

#endif
