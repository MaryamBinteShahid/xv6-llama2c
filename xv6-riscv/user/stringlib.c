#include "kernel/types.h"
#include "kernel/stat.h"
#include "user.h"

// Character classification functions (missing from xv6)
int isprint(int c) {
    return (c >= 32 && c <= 126);
}

int isspace(int c) {
    return (c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r');
}

static void reverse(char* str, int length) {
    int start = 0;
    int end = length - 1;
    while (start < end) {
        char temp = str[start];
        str[start] = str[end];
        str[end] = temp;
        start++;
        end--;
    }
}

static char* itoa(int value, char* str, int base) {
    int i = 0;
    int is_negative = 0;

    if (value == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return str;
    }

    if (value < 0 && base == 10) {
        is_negative = 1;
        value = -value;
    }

    while (value != 0) {
        int rem = value % base;
        str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        value = value / base;
    }

    if (is_negative) {
        str[i++] = '-';
    }

    str[i] = '\0';
    reverse(str, i);
    return str;
}

static char* ftoa(float value, char* str, int precision) {
    int index = 0;
    
    // Handle negative numbers
    if (value < 0) {
        str[index++] = '-';
        value = -value;
    }
    
    // Extract integer part
    int ipart = (int)value;
    float fpart = value - (float)ipart;
    
    // Convert integer part
    char int_buf[20];
    itoa(ipart, int_buf, 10);
    
    // Copy integer part
    char* p = int_buf;
    while (*p) str[index++] = *p++;
    
    // Add decimal point
    str[index++] = '.';
    
    // Extract fractional part
    for (int i = 0; i < precision; i++) {
        fpart *= 10;
        int digit = (int)fpart;
        str[index++] = digit + '0';
        fpart -= digit;
        if (fpart < 0.000001f) break; // Prevent infinite loop
    }
    
    str[index] = '\0';
    return str;
}
int sprintf0(char* str, const char* format) {
    char* s = str;
    const char* f = format;
    
    while (*f) {
        *s++ = *f++;
    }
    *s = '\0';
    return s - str;
}

int sprintf1(char* str, const char* format, void* arg1) {
    char* s = str;
    const char* f = format;
    char buffer[50];
    
    while (*f) {
        if (*f == '%' && *(f + 1) != '\0') {
            f++;
            switch (*f) {
                case 'd':
                    itoa((int)(long)arg1, buffer, 10);
                    for (char* p = buffer; *p; p++) {
                        *s++ = *p;
                    }
                    break;
                case 's':
                    for (char* p = (char*)arg1; *p; p++) {
                        *s++ = *p;
                    }
                    break;
                case 'c':
                    *s++ = (char)(long)arg1;
                    break;
                case 'f':
                    ftoa(*(float*)&arg1, buffer, 6);
                    for (char* p = buffer; *p; p++) {
                        *s++ = *p;
                    }
                    break;
                case '%':
                    *s++ = '%';
                    break;
                default:
                    *s++ = '%';
                    *s++ = *f;
                    break;
            }
            f++;
        } else {
            *s++ = *f++;
        }
    }
    *s = '\0';
    return s - str;
}

int sprintf2(char* str, const char* format, void* arg1, void* arg2) {
    char* s = str;
    const char* f = format;
    char buffer[50];
    void* args[2] = {arg1, arg2};
    int arg_count = 0;
    
    while (*f) {
        if (*f == '%' && *(f + 1) != '\0') {
            f++;
            int precision = 6;
            if (*f == '.') {
                f++;
                precision = 0;
                while (*f >= '0' && *f <= '9') {
                    precision = precision * 10 + (*f - '0');
                    f++;
                }
            }
            
            switch (*f) {
                case 'd':
                    itoa((int)(long)args[arg_count], buffer, 10);
                    for (char* p = buffer; *p; p++) {
                        *s++ = *p;
                    }
                    arg_count++;
                    break;
                case 's':
                    for (char* p = (char*)args[arg_count]; *p; p++) {
                        *s++ = *p;
                    }
                    arg_count++;
                    break;
                case 'c':
                    *s++ = (char)(long)args[arg_count];
                    arg_count++;
                    break;
                case 'f':
                    ftoa(*(float*)&args[arg_count], buffer, precision);
                    for (char* p = buffer; *p; p++) {
                        *s++ = *p;
                    }
                    arg_count++;
                    break;
                case '%':
                    *s++ = '%';
                    break;
                default:
                    *s++ = '%';
                    *s++ = *f;
                    break;
            }
            f++;
        } else {
            *s++ = *f++;
        }
    }
    *s = '\0';
    return s - str;
}

int sprintf3(char* str, const char* format, void* arg1, void* arg2, void* arg3) {
    char* s = str;
    const char* f = format;
    char buffer[50];
    void* args[3] = {arg1, arg2, arg3};
    int arg_count = 0;
    
    while (*f) {
        if (*f == '%' && *(f + 1) != '\0') {
            f++;
            int precision = 6;
            if (*f == '.') {
                f++;
                precision = 0;
                while (*f >= '0' && *f <= '9') {
                    precision = precision * 10 + (*f - '0');
                    f++;
                }
            }
            
            switch (*f) {
                case 'd':
                    itoa((int)(long)args[arg_count], buffer, 10);
                    for (char* p = buffer; *p; p++) {
                        *s++ = *p;
                    }
                    arg_count++;
                    break;
                case 's':
                    for (char* p = (char*)args[arg_count]; *p; p++) {
                        *s++ = *p;
                    }
                    arg_count++;
                    break;
                case 'c':
                    *s++ = (char)(long)args[arg_count];
                    arg_count++;
                    break;
                case 'f':
                    ftoa(*(float*)&args[arg_count], buffer, precision);
                    for (char* p = buffer; *p; p++) {
                        *s++ = *p;
                    }
                    arg_count++;
                    break;
                case '%':
                    *s++ = '%';
                    break;
                default:
                    *s++ = '%';
                    *s++ = *f;
                    break;
            }
            f++;
        } else {
            *s++ = *f++;
        }
    }
    *s = '\0';
    return s - str;
}
