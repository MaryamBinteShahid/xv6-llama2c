#include "xv6_stdlib.h"
#include "user.h"   // for malloc/free in xv6

// ------------------- calloc -------------------
void *calloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;	// total bytes to allocate
    char *ptr = (char*)malloc(total);	// allocate memory using xv6 malloc
    if (!ptr) return NULL;		// return NULL if allocation fails
    for (size_t i = 0; i < total; i++)
        ptr[i] = 0;
    return ptr;				// return pointer to zeroed memory
}

// ------------------- bsearch -------------------
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *)) {
    size_t lo = 0, hi = nmemb;
    while (lo < hi) {
        size_t mid = lo + (hi - lo)/2;
        const void *midptr = (char*)base + mid*size;	// Calculate pointer to middle element
        int cmp = compar(key, midptr);
        if (cmp < 0) hi = mid;
        else if (cmp > 0) lo = mid + 1;
        else return (void*)midptr;			// Found: return pointer to matching element
    }
    return NULL;					 // Not found
}

// ------------------- qsort -------------------
static void swap(char *a, char *b, size_t size) {
    for (size_t i = 0; i < size; i++) {
        char tmp = a[i];
        a[i] = b[i];
        b[i] = tmp;
    }
}

//Hoare Parttion implemented
static void quicksort(char *base, size_t nmemb, size_t size,
                      int (*compar)(const void *, const void *)) {
    if (nmemb < 2) return;
    char *pivot = base + (nmemb/2)*size;	// Choose middle element as pivot
    size_t i = 0, j = nmemb-1;
    while (i <= j) {
        while (compar(base + i*size, pivot) < 0) i++;	// Move i right until element >= pivot
        while (compar(base + j*size, pivot) > 0) j--;	// Move j left until element <= pivot
        if (i <= j) {
            swap(base + i*size, base + j*size, size);
            i++; j--;
        }
    }
    if (j > 0) quicksort(base, j+1, size, compar);	// Recursively sort partitions
    quicksort(base + i*size, nmemb - i, size, compar);
}
void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *)) {
    quicksort((char*)base, nmemb, size, compar);
}



// ------------------- atof -------------------
double atof(const char *str) {
    double res = 0.0, frac = 0.0, div = 1.0;
    int sign = 1, exp_sign = 1, exponent = 0;

    while (*str == ' ' || *str == '\t') str++; // skip whitespace

    //+ or - sign
    if (*str == '-') { sign = -1; str++; }
    else if (*str == '+') str++;

    // integer part
    while (*str >= '0' && *str <= '9') {
        res = res*10 + (*str - '0');
        str++;
    }

    //decimal and fraction part
    if (*str == '.') {
        str++;
        while (*str >= '0' && *str <= '9') {
            frac = frac*10 + (*str - '0');
            div *= 10;
            str++;
        }
        res += frac/div;
    }

    // exponent
    if (*str == 'e' || *str == 'E') {
        str++;
        if (*str == '-') { exp_sign = -1; str++; }
        else if (*str == '+') str++;
        while (*str >= '0' && *str <= '9') {
            exponent = exponent*10 + (*str - '0');
            str++;
        }
        double pow10 = 1.0;
        for (int i = 0; i < exponent; i++) pow10 *= 10;
        if (exp_sign == -1) res /= pow10;
        else res *= pow10;
    }

    return sign * res;
}


// ------------------- atoi -------------------
int stdlib_atoi(const char *str) {
    int result = 0;
    int sign = 1;
    
    // Skip leading whitespace
    while (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') {
        str++;
    }
    
    // Handle optional +/- sign
    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }
    
    // Parse digits
    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }
    
    return sign * result;
}
