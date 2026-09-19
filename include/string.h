#ifndef AMNI_STRING_H
#define AMNI_STRING_H
/* Freestanding string.h for EFI build (-nodefaultlib) */
#ifndef NULL
#define NULL ((void*)0)
#endif
#ifndef _SIZE_T_DEFINED
#define _SIZE_T_DEFINED
#ifndef __size_t
#define __size_t 1
#endif
#ifndef _SIZE_T
#define _SIZE_T 1
#endif
#if defined(__SIZE_TYPE__)
typedef __SIZE_TYPE__ size_t;
#elif defined(_WIN64) || defined(__x86_64__)
typedef unsigned long long size_t;
#else
typedef unsigned long size_t;
#endif
#endif
void* memset(void* s, int c, size_t n);
void* memcpy(void* dest, const void* src, size_t n);
void* memmove(void* dest, const void* src, size_t n);
int   memcmp(const void* a, const void* b, size_t n);
size_t strlen(const char* s);
char* strncpy(char* dest, const char* src, size_t n);
int   strcmp(const char* a, const char* b);
int   strncmp(const char* a, const char* b, size_t n);
#endif
