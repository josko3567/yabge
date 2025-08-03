#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/cdefs.h>
#include "../module/common/ya_io.h"

__attribute__((format(printf, 1, 2)))
__attribute__((__warn_unused_result__))
char*
ya_format(
    YA_IN const char *__restrict i_fmt, 
    ...
) { 

    if(i_fmt == nullptr)
        return nullptr;

    va_list list;

    va_start(list);
    // Thank the gods this accepts NULL and returns the size.
    int size = vsnprintf(NULL, 0, i_fmt, list); 
    va_end(list);

    if(size <= 0) {
        int size  = (strlen(i_fmt) + 1);
        char* ret = (char*)calloc(size, sizeof(char));
        memcpy(ret, i_fmt, size);
        return ret;
    }

    size++;
    char* ret = (char*)calloc(size, sizeof(char));
    va_start(list);
    vsnprintf(ret, size, i_fmt, list);
    va_end(list);

    return ret;

}