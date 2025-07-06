#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <stdarg.h>

#include "../module/ya_arg_io.h"
#include "../module/ya_result.h"

static _Atomic bool ya_log_is_active_variable = 0;
static FILE *ya_log_stream = nullptr;
static pthread_mutex_t ya_log_stream_mutex = PTHREAD_MUTEX_INITIALIZER;

static inline void 
ya_set_logging_enabled(
    YA_IN bool i_enabled
) {
    atomic_store(&ya_log_is_active_variable, i_enabled);
}

static inline bool 
ya_is_logging_enabled(void) 
{
    return atomic_load(&ya_log_is_active_variable);
}

static inline void 
ya_set_logging_stream(
    YA_IN FILE *iOPT_stream
) {
    pthread_mutex_lock(&ya_log_stream_mutex);
    ya_log_stream = (FILE*)iOPT_stream;
    pthread_mutex_unlock(&ya_log_stream_mutex);
}

static inline FILE* 
ya_get_logging_stream(void) 
{
    pthread_mutex_lock(&ya_log_stream_mutex);
    FILE *_ya_log_stream = ya_log_stream;
    pthread_mutex_unlock(&ya_log_stream_mutex);
    return _ya_log_stream;
}

#define YA_LOG_PRINTER(i_stream, i_namespace, i_fmt) \
    fprintf(i_stream, "%20s: ", i_namespace); \
    va_list list; va_start(list); /* for some reason, in c23 we dont need narg */ \
    vfprintf(i_stream, i_fmt, list); \
    va_end(list); \
    fprintf(i_stream, "\n");


__attribute__((format(printf, 2, 3)))
void 
ya_log(
    YA_IN const char* __restrict i_namespace, 
    YA_IN const char* __restrict i_fmt, 
    ...
) {
    FILE *log_stream = ya_get_logging_stream();

    if(log_stream != nullptr) {
        pthread_mutex_lock(&ya_log_stream_mutex);
        YA_LOG_PRINTER(log_stream, i_namespace, i_fmt);
        pthread_mutex_unlock(&ya_log_stream_mutex);
    }

    YA_LOG_PRINTER(stdout, i_namespace, i_fmt);
}

ya_result
ya_log_init(
    YA_IN bool i_enabled,
    YA_IN const char *iOPT_log_file
) {
    ya_set_logging_enabled(i_enabled);
    if(iOPT_log_file != nullptr) {
        FILE *stream = nullptr;
        if((stream = fopen(iOPT_log_file, "w")) == nullptr) {
            return YA_ERR(
                "fopen() failed while initializing logging",
                "fopen(\"%s\", \"w\") returned a nullptr",
                iOPT_log_file
            );
        }
        ya_set_logging_stream(stream);
    }
    return YA_OK;
}

void
ya_log_uninit() 
{
    ya_set_logging_enabled(false);
    FILE *stream = ya_get_logging_stream();
    ya_set_logging_stream(nullptr);
    fclose(stream);
}