#pragma once
#include <stddef.h>

/*
    This file is written for there is no string.h in this kernel.
    Normally in C++ project once you include <string.h> your PC 
    has libc or libc++ but this kernel has not.
    For that purpose we will need to write some part of libc to
    handle these kind of missing parts.
    We make it with extern C and at objdump you can see them with
    exact name. As you know cpp gives random name for that.
*/


#ifdef __cplusplus
extern "C" {
#endif

void* memset(void* dest, int val, size_t n);
void* memcpy(void* dest, const void* src, size_t n);
void* memmove(void* dest, const void* src, size_t n);
int   memcmp(const void* a, const void* b, size_t n);

size_t strlen(const char* s);
char*  strcpy(char* dest, const char* src);
char*  strncpy(char* dest, const char* src, size_t n);
int    strcmp(const char* a, const char* b);
int    strncmp(const char* a, const char* b, size_t n);
char*  strcat(char* dest, const char* src);

#ifdef __cplusplus
}
#endif
