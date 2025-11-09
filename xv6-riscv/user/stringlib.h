#ifndef STRINGLIB_H
#define STRINGLIB_H

// Only functions NOT in xv6
// xv6 already has: memcpy, memset, strcmp, strlen, strcpy

// Character classification functions
int isprint(int c);
int isspace(int c);

// Formatted output functions
int sprintf0(char* str, const char* format);
int sprintf1(char* str, const char* format, void* arg1);
int sprintf2(char* str, const char* format, void* arg1, void* arg2);
int sprintf3(char* str, const char* format, void* arg1, void* arg2, void* arg3);

#endif
