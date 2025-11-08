// xv6_maths.c - Mathematical function implementations for xv6
#include "xv6_math.h"

// ============ Helper Functions ============

// Check if value is NaN
int xv6_isnan(float x) {
    return x != x;
}

// Check if value is infinity
int xv6_isinf(float x) {
    return x == XV6_INFINITY || x == -XV6_INFINITY;
}

// Absolute value
float xv6_fabsf(float x) {
    if (x < 0.0f)
        return -x;
    return x;
}

// Floor function
float xv6_floorf(float x) {
    if (x >= 0.0f) {
        return (float)(int)x;
    } else {
        int i = (int)x;
        return (x == (float)i) ? x : (float)(i - 1);
    }
}

// Floating-point modulo
float xv6_fmodf(float x, float y) {
    if (y == 0.0f || xv6_isnan(x) || xv6_isinf(x))
        return XV6_NAN;
    
    float quotient = x / y;
    float truncated = (float)(int)quotient;
    return x - truncated * y;
}

// ============ Square Root (Newton-Raphson Method) ============
float xv6_sqrtf(float x) {
    // Handle edge cases
    if (x < 0.0f)
        return XV6_NAN;
    if (x == 0.0f || xv6_isinf(x))
        return x;
    if (xv6_isnan(x))
        return XV6_NAN;
    
    // Newton-Raphson: x_new = 0.5 * (x_old + n/x_old)
    float guess = x;
    float prev;
    
    // Initial guess using bit manipulation approximation
    if (x > 1.0f)
        guess = x / 2.0f;
    else if (x < 1.0f)
        guess = x * 2.0f;
    
    // Iterate until convergence
    int iterations = 0;
    do {
        prev = guess;
        guess = 0.5f * (guess + x / guess);
        iterations++;
    } while (xv6_fabsf(guess - prev) > XV6_EPSILON && iterations < 20);
    
    return guess;
}

// ============ Exponential (Taylor Series) ============
float xv6_expf(float x) {
    // Handle edge cases
    if (xv6_isnan(x))
        return XV6_NAN;
    if (x > 88.0f)  // Overflow threshold for float
        return XV6_INFINITY;
    if (x < -88.0f)  // Underflow threshold
        return 0.0f;
    
    // For negative values, use exp(-x) = 1/exp(x)
    int negate = 0;
    if (x < 0.0f) {
        x = -x;
        negate = 1;
    }
    
    // Argument reduction: exp(x) = exp(n*ln(2) + r) = 2^n * exp(r)
    // where |r| < ln(2)/2
    int n = (int)(x / 0.693147180559945309417f + 0.5f);
    float r = x - n * 0.693147180559945309417f;
    
    // Taylor series for exp(r): 1 + r + r^2/2! + r^3/3! + ...
    float result = 1.0f;
    float term = 1.0f;
    
    for (int i = 1; i <= 20; i++) {
        term *= r / (float)i;
        result += term;
        if (xv6_fabsf(term) < XV6_EPSILON)
            break;
    }
    
    // Multiply by 2^n using bit shifting equivalent
    // For simplicity, use repeated multiplication
    if (n > 0) {
        for (int i = 0; i < n; i++)
            result *= 2.0f;
    } else if (n < 0) {
        for (int i = 0; i > n; i--)
            result *= 0.5f;
    }
    
    if (negate)
        result = 1.0f / result;
    
    return result;
}

// ============ Power Function ============
float xv6_powf(float base, float exp) {
    // Handle special cases
    if (xv6_isnan(base) || xv6_isnan(exp))
        return XV6_NAN;
    
    // x^0 = 1 (even for 0^0, following C standard)
    if (exp == 0.0f)
        return 1.0f;
    
    // 0^y cases
    if (base == 0.0f) {
        if (exp < 0.0f)
            return XV6_INFINITY;
        return 0.0f;
    }
    
    // 1^y = 1
    if (base == 1.0f)
        return 1.0f;
    
    // (-1)^infinity cases
    if (base == -1.0f && xv6_isinf(exp))
        return 1.0f;
    
    // x^1 = x
    if (exp == 1.0f)
        return base;
    
    // Handle negative base with fractional exponent
    float exp_frac = exp - xv6_floorf(exp);
    if (base < 0.0f && xv6_fabsf(exp_frac) > XV6_EPSILON) {
        return XV6_NAN;  // Negative base with non-integer exponent
    }
    
    // For integer exponents, use repeated multiplication
    int is_int_exp = (xv6_fabsf(exp_frac) < XV6_EPSILON);
    
    if (is_int_exp && xv6_fabsf(exp) < 100.0f) {
        float result = 1.0f;
        int int_exp = (int)exp;
        int neg_exp = (int_exp < 0);
        if (neg_exp)
            int_exp = -int_exp;
        
        float base_temp = base;
        
        // Fast exponentiation by squaring
        while (int_exp > 0) {
            if (int_exp & 1)
                result *= base_temp;
            base_temp *= base_temp;
            int_exp >>= 1;
        }
        
        if (neg_exp)
            result = 1.0f / result;
        
        return result;
    }
    
    // General case: x^y = exp(y * ln(x))
    // ln(x) approximation using log properties
    // We'll use a simplified approach: x^y = exp(y * ln(x))
    
    int sign = 1;
    if (base < 0.0f) {
        base = -base;
        if (((int)exp) & 1)  // Odd integer exponent
            sign = -1;
    }
    
    // Natural log approximation using series
    // ln(x) = 2 * [(x-1)/(x+1) + 1/3*((x-1)/(x+1))^3 + ...]
    float ln_base;
    if (base > 0.5f && base < 2.0f) {
        float y = (base - 1.0f) / (base + 1.0f);
        float y_sq = y * y;
        ln_base = 2.0f * y * (1.0f + y_sq * (1.0f/3.0f + y_sq * (1.0f/5.0f + y_sq/7.0f)));
    } else {
        // Scale to [0.5, 2) range
        int exp_adj = 0;
        while (base >= 2.0f) {
            base *= 0.5f;
            exp_adj++;
        }
        while (base < 0.5f) {
            base *= 2.0f;
            exp_adj--;
        }
        
        float y = (base - 1.0f) / (base + 1.0f);
        float y_sq = y * y;
        ln_base = 2.0f * y * (1.0f + y_sq * (1.0f/3.0f + y_sq * (1.0f/5.0f + y_sq/7.0f)));
        ln_base += exp_adj * 0.693147180559945309417f;  // Add ln(2) * exp_adj
    }
    
    return sign * xv6_expf(exp * ln_base);
}

// ============ Sine (Taylor Series with Argument Reduction) ============
float xv6_sinf(float x) {
    if (xv6_isnan(x) || xv6_isinf(x))
        return XV6_NAN;
    
    // Argument reduction to [-PI, PI]
    x = xv6_fmodf(x, 2.0f * XV6_PI);
    
    if (x > XV6_PI)
        x -= 2.0f * XV6_PI;
    else if (x < -XV6_PI)
        x += 2.0f * XV6_PI;
    
    // Further reduce to [-PI/2, PI/2] using sin(x) = sin(PI - x)
    //int negate = 0;
    if (x > XV6_PI / 2.0f) {
        x = XV6_PI - x;
    } else if (x < -XV6_PI / 2.0f) {
        x = -XV6_PI - x;
    }
    
    // Taylor series: sin(x) = x - x^3/3! + x^5/5! - x^7/7! + ...
    float x_sq = x * x;
    float term = x;
    float result = x;
    
    for (int i = 1; i <= 10; i++) {
        term *= -x_sq / ((2 * i) * (2 * i + 1));
        result += term;
        if (xv6_fabsf(term) < XV6_EPSILON)
            break;
    }
    
    return result;
}

// ============ Cosine (Taylor Series with Argument Reduction) ============
float xv6_cosf(float x) {
    if (xv6_isnan(x) || xv6_isinf(x))
        return XV6_NAN;
    
    // Argument reduction to [-PI, PI]
    x = xv6_fmodf(x, 2.0f * XV6_PI);
    
    if (x > XV6_PI)
        x -= 2.0f * XV6_PI;
    else if (x < -XV6_PI)
        x += 2.0f * XV6_PI;
    
    // Use cos(x) = sin(x + PI/2) identity, or use direct Taylor series
    // Direct approach is more accurate
    
    // Reduce to [0, PI/2] using symmetry
    int negate = 0;
    if (x < 0.0f)
        x = -x;
    
    if (x > XV6_PI / 2.0f) {
        x = XV6_PI - x;
        negate = 1;
    }
    
    // Taylor series: cos(x) = 1 - x^2/2! + x^4/4! - x^6/6! + ...
    float x_sq = x * x;
    float term = 1.0f;
    float result = 1.0f;
    
    for (int i = 1; i <= 10; i++) {
        term *= -x_sq / ((2 * i - 1) * (2 * i));
        result += term;
        if (xv6_fabsf(term) < XV6_EPSILON)
            break;
    }
    
    if (negate)
        result = -result;
    
    return result;
}