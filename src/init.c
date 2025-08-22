#include "../module/engine/ya_init.h"
#include "../module/common/ya_cli.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/common/ya_log.h"
#include "../module/engine/ecs/ya_ecs.h"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>

#define YA_INIT_LOG_ERROR_NAMESPACE "YA_INIT_ERROR"
#define YA_INIT_LOG_INFO_NAMESPACE  "YA_INIT_INFO"
#define YA_INIT_LOG_TRACE_NAMESPACE "YA_INIT_TRACE"

YA_ECGEN_BODY(
    init, INIT,
    ARGUMENT_PARSING_FAILED,  "Failed to parse cli arguments.",
    LOGGING_INIT_FAILED,      "Failed to intialize logging.",
    SDL3_FAILURE,             "A SDL3 function failed.",
    INVALID_ARGUMENTS,        "Arguments given to the function were invalid."
)

struct ya_yabge_context_st yabge_context = {0};

struct ya_yabge_context_st *
ya_init_yabge_context() {return &yabge_context;}

/// Sets up yabge from cli arguments and window setup data...
[[nodiscard]]
ya_result_t
ya_init(
    YA_IN  const char *i_vargs[],
    YA_IN  size_t      i_cargs,
    YA_IN  struct ya_window_data_ast i_window_data
) {

    struct ya_cli_parsed_argument_st *arguments = nullptr;
    size_t argument_count = 0;

    /*******************
     * Parsing arguments
     ***/

    YA_RESULT_ON_ERR_EXT(
        ya_cli_parsed_arguments_from_strings_skip_unmatched(
            i_vargs,
            i_cargs,
            yabge_args,
            yabge_args_count,
            &arguments,
            &argument_count
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    bool  logging = false;
    char* logfile = nullptr;

    for(size_t i = 0; i < argument_count; i++)
    {
        struct ya_cli_parsed_argument_st arg = arguments[i];

        if(YA_CLI_PARSED_ARGUMENT_MATCH(
            arg,
            YA_CLI_ARGUMENT_ID_LOG,
            YA_CLI_ARGUMENT_SYMBOLS_YABGE
        )) {
            logging = true;
            if(arg.value.data) free(arg.value.data);
        }

        if(YA_CLI_PARSED_ARGUMENT_MATCH(
            arg,
            YA_CLI_ARGUMENT_ID_LOGFILE,
            YA_CLI_ARGUMENT_SYMBOLS_YABGE
        )) {
            if(arg.value.kind != YA_CLI_ARGUMENT_VALUE_KIND_STRING) {
                return YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_ARGUMENT_PARSING_FAILED);
            }

            logfile = YA_CLI_ARGUMENT_VALUE_KIND_STRING_GET(arg.value.data);
            if(arg.value.data) free(arg.value.data);
        }
    }

    /********
     * ya_log initiaization:
     ***/

    YA_RESULT_ON_ERR_EXT(
        ya_log_init(logging, logfile),
        result
    ) {

        YA_LOG(YA_INIT_LOG_ERROR_NAMESPACE,
            "ya_log_init() failed..."
        );

        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(
        YA_INIT_LOG_INFO_NAMESPACE,
        "Logging has been enabled, logfile if any is: `%s`", logfile ? logfile : "(none)"
    );

    if(logfile)
        free(logfile);

    /***************
     * yabge_context initiaization:
     ***/

    if( SDL_Init( SDL_INIT_VIDEO ) == false )
    {
        YA_LOG(
            YA_INIT_LOG_ERROR_NAMESPACE,
            "SDL_Init() failed... `%s`",
            SDL_GetError()
        );

        return YA_ERR_CODE_FORMAT( YA_INIT_ERROR_CODE_SDL3_FAILURE,
            "SDL_Init(...)",
            "%s",
            SDL_GetError()
        );
    }
    else
    {
        __auto_type yabge_context = ya_init_yabge_context();
        yabge_context->sdl3.window_handle = SDL_CreateWindow(
            i_window_data.title,
            i_window_data.size.width,
            i_window_data.size.height,
            i_window_data.flags
        );

        if(yabge_context->sdl3.window_handle == nullptr)
        {
            YA_LOG(
                YA_INIT_LOG_ERROR_NAMESPACE,
                "SDL_CreateWindow() failed... `%s`",
                SDL_GetError()
            );

            return YA_ERR_CODE_FORMAT( YA_INIT_ERROR_CODE_SDL3_FAILURE,
                "SDL_CreateWindow(...)",
                "%s",
                SDL_GetError()
            );
        }

        yabge_context->sdl3.screen_surface = SDL_GetWindowSurface(
            yabge_context->sdl3.window_handle
        );

        if(yabge_context->sdl3.screen_surface == nullptr)
        {

            YA_LOG(
                YA_INIT_LOG_ERROR_NAMESPACE,
                "SDL_GetWindowSurface() failed... `%s`",
                SDL_GetError()
            );

            return YA_ERR_CODE_FORMAT( YA_INIT_ERROR_CODE_SDL3_FAILURE,
                "SDL_GetWindowSurface(...)",
                "%s",
                SDL_GetError()
            );

        }
    }

    /********
     * ya_ecs initiaization:
     ***/

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_init(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(YA_INIT_LOG_INFO_NAMESPACE, "Initialization was successful!");

    return YA_OK;

}

void
ya_uninit() {

    __auto_type context = ya_init_yabge_context();
    if(context->sdl3.window_handle)
        SDL_DestroyWindow(context->sdl3.window_handle);

    context->sdl3.window_handle  = nullptr;
    context->sdl3.screen_surface = nullptr;

    SDL_Quit();

}
