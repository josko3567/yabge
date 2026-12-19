#include <handleapi.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdarg.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_mutex.h>

#include "../module/common/ya_platform.h"
#include "../module/common/ya_io.h"
#include "../module/common/ya_ansi.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_log.h"
#include "../module/xmva/ya_ecgen_body.h"

#ifdef YA_PLATFORM_WINDOWS
#include <windows.h>
#include <consoleapi.h>
#endif


YA_ECGEN_BODY(
    log,
    LOG,
    SET_LOGGING_FILE_FAILED, "Failed to set the logging file."
)


static _Atomic bool ya_log_is_active_variable = 0;
static SDL_IOStream *ya_log_stream       = nullptr;
static SDL_Mutex    *ya_log_stream_mutex = nullptr;

void
ya_set_logging_enabled(
    YA_IN bool i_enabled
) {
    atomic_store(&ya_log_is_active_variable, i_enabled);
}

bool
ya_is_logging_enabled(void)
{
    return atomic_load(&ya_log_is_active_variable);
}

ya_log_result_t
ya_set_logging_stream(
    YA_IN char *i0_log_file
) {

    ya_log_result_t result = YA_OK;

    SDL_LockMutex(ya_log_stream_mutex);

    // Create new file.
    if(i0_log_file != nullptr)
    {
        SDL_IOStream *stream = SDL_IOFromFile(
            i0_log_file,
            "w"
        );

        if (!stream) {
            result = YA_ERR_CODE_FORMAT(
                YA_LOG_ERROR_CODE_SET_LOGGING_FILE_FAILED,
                "SDL_IOFromFile failed: ",
                "SDL_GerError: %s", SDL_GetError()
            );
        }

        ya_log_stream = stream;
    }
    else
    {
        ya_log_stream = nullptr;
    }

    SDL_UnlockMutex(ya_log_stream_mutex);

    return result;
}

SDL_IOStream*
ya_get_logging_stream(void)
{
    SDL_LockMutex(ya_log_stream_mutex);
    SDL_IOStream *_ya_log_stream = ya_log_stream;
    SDL_UnlockMutex(ya_log_stream_mutex);
    return _ya_log_stream;
}



#define YA_LOG_PREFIX_FORMAT_CONSOLE \
    YA_ANSI_FOREGROUND_COLOR(YA_ANSI_COLOR_BRIGHT_GREEN) "%s" \
    YA_ANSI_GRAPHICS_MODE_RESET \
    YA_ANSI_GRAPHICS_MODE_DIM_START " (in function " \
    YA_ANSI_GRAPHICS_MODE_ITALIC_START YA_ANSI_FOREGROUND_COLOR(YA_ANSI_COLOR_MAGENTA) "%s" \
    YA_ANSI_GRAPHICS_MODE_RESET \
    YA_ANSI_GRAPHICS_MODE_DIM_START \
    ")" \
    YA_ANSI_GRAPHICS_MODE_RESET \
    YA_ANSI_GRAPHICS_MODE_BOLD_START \
    ": " \
    YA_ANSI_GRAPHICS_MODE_RESET


#define YA_LOG_PREFIX_FORMAT_FILE \
    "%s (in function %s): "


__attribute__((format(printf, 3, 4)))
void
ya_log(
    YA_IN const char* __restrict i_function,
    YA_IN const char* __restrict i_namespace,
    YA_IN const char* __restrict i_fmt,
    ...
) {

    SDL_IOStream *log_stream = ya_get_logging_stream();

    if(log_stream != nullptr) {

        SDL_LockMutex(ya_log_stream_mutex);

        SDL_IOprintf(
            log_stream,
            YA_LOG_PREFIX_FORMAT_FILE,
            i_namespace,
            i_function
        );

        va_list list;
        va_start(list);

        SDL_IOvprintf(
            log_stream,
            i_fmt,
            list
        );

        va_end(list);


        SDL_IOprintf(
            log_stream,
            "\n"
        );

        SDL_UnlockMutex(ya_log_stream_mutex);
    }

#ifdef YA_PLATFORM_LINUX

    printf(YA_LOG_PREFIX_FORMAT_CONSOLE,
        i_namespace,
        i_function
    );

    va_list list;
    va_start(list);

    vprintf(i_fmt, list);

    va_end(list);
    printf("\n");

#elifdef YA_PLATFORM_WINDOWS

    HANDLE con_buffer_handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if(
        con_buffer_handle == INVALID_HANDLE_VALUE
     || con_buffer_handle == nullptr
    ) return;

    { // Log prefix.

        int buffer_minimum_size = 0;
        {
            va_list list;
            va_start(list);

            buffer_minimum_size = snprintf( // Returns characters
                nullptr,                    // written without '\0'
                0, YA_LOG_PREFIX_FORMAT_CONSOLE,
                i_namespace,
                i_function
            );

            va_end(list);
        }

        if(buffer_minimum_size > 0 && (buffer_minimum_size+1) > 0) {

            char output[buffer_minimum_size+1];
            output[buffer_minimum_size] = '\0';

            va_list(list);
            va_start(list);

            int check = snprintf( // Returns characters
                output,                    // written without '\0'
                buffer_minimum_size+1,
                YA_LOG_PREFIX_FORMAT_CONSOLE,
                i_namespace,
                i_function
            );

            va_end(list);

            if(check > 0) {
                WriteConsoleA(
                    con_buffer_handle,
                    output,
                    buffer_minimum_size,
                    nullptr,
                    nullptr
                );
            }
        }
    }

    { // Log message.

        int buffer_minimum_size = 0;
        {
            va_list list;
            va_start(list);

            buffer_minimum_size = vsnprintf( // Returns characters
                nullptr,                     // written without '\0'
                0, i_fmt,
                list
            );

            va_end(list);
        }

        // Check for overflow.
        if(buffer_minimum_size > 0 && (buffer_minimum_size+1) > 0) {

            char output[buffer_minimum_size+1];
            output[buffer_minimum_size] = '\0';

            va_list(list);
            va_start(list);

            int check = vsnprintf(
                output,
                buffer_minimum_size+1,
                i_fmt,
                list
            );

            va_end(list);

            if(check > 0) {
                WriteConsoleA(
                    con_buffer_handle,
                    output,
                    buffer_minimum_size,
                    nullptr,
                    nullptr
                );
            }
        }
    }

    WriteConsoleA(
        con_buffer_handle,
        "\n", 1, nullptr, nullptr
    );

#endif

}

ya_result_t
ya_log_init(
    YA_IN bool i_enabled,
    YA_IN char *i0_log_file
) {

    if(i_enabled) {

        if(ya_log_stream_mutex == nullptr)
            ya_log_stream_mutex = SDL_CreateMutex();

        ya_set_logging_enabled(i_enabled);
        ya_set_logging_stream(i0_log_file);

    }

    return YA_OK;
}

void
ya_log_uninit()
{

    ya_set_logging_enabled(false);
    SDL_IOStream *log_stream = ya_get_logging_stream();
    ya_set_logging_stream(nullptr);

    SDL_CloseIO(log_stream);
    SDL_DestroyMutex(ya_log_stream_mutex);
}
