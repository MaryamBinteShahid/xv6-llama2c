// xv6_maths.h - Mathematical functions for xv6
#ifndef XV6_MATHS_H
#define XV6_MATHS_H

// Constants
#define XV6_PI 3.14159265358979323846f
#define XV6_E 2.71828182845904523536f
#define XV6_INFINITY (1.0f / 0.0f)
#define XV6_NAN (0.0f / 0.0f)
#define XV6_EPSILON 1e-7f

// Check for special values
int xv6_isnan(float x);
int xv6_isinf(float x);

// Mathematical functions
float xv6_fabsf(float x);
float xv6_sqrtf(float x);
float xv6_expf(float x);
float xv6_powf(float base, float exp);
float xv6_sinf(float x);
float xv6_cosf(float x);

// Helper functions (optional, can be static in .c file)
float xv6_fmodf(float x, float y);
float xv6_floorf(float x);

#endif // XV6_MATHS_H