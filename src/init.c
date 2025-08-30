#include "../module/engine/ya_init.h"
#include "../module/common/ya_cli.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/common/ya_log.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/common/ya_errors.h"
#include "../module/engine/ya_event.h"
#include "../module/engine/ya_render.h"
#include "../module/engine/ya_keyboard.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_render.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <limits.h>

#define YA_INIT_LOG_NAMESPACE_ERROR "YA_INIT_ERROR"
#define YA_INIT_LOG_NAMESPACE_INFO  "YA_INIT_INFO"
#define YA_INIT_LOG_NAMESPACE_TRACE "YA_INIT_TRACE"

YA_ECGEN_BODY(
    init, INIT,
    ARGUMENT_PARSING_FAILED,  "Failed to parse cli arguments.",
    LOGGING_INIT_FAILED,      "Failed to intialize logging.",
    INVALID_ARGUMENTS,        "Arguments given to the function were invalid.",
    YABGE_UNINITIALZIED,      "Ran yabge functionality without initializing the engine."
)

struct ya_yabge_context_st yabge_context = {0};

struct ya_yabge_context_st *
ya_init_yabge_context() {return &yabge_context;}

bool ya_is_initialized_value = false;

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
    __auto_type yabge_context = ya_init_yabge_context();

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

    free(arguments);

    /********
     * ya_log initiaization:
     ***/

    YA_RESULT_ON_ERR_EXT(
        ya_log_init(logging, logfile),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_INFO,
        "Logging has been enabled, logfile if any is: `%s`", logfile ? logfile : "(none)"
    );

    if(logfile)
        free(logfile);

    /***************
     * yabge_context initiaization:
     ***/

     YA_LOG(
         YA_INIT_LOG_NAMESPACE_TRACE,
         "Initializing the yabge context..."
     );

    if( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_AUDIO ) == false )
    {
        YA_LOG(
            YA_INIT_LOG_NAMESPACE_TRACE,
            "SDL_Init() failed... `%s`",
            SDL_GetError()
        );

        return YA_ERR_CODE_FORMAT( YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_Init(...)",
            "%s",
            SDL_GetError()
        );
    }

    if(
        SDL_CreateWindowAndRenderer (
            i_window_data.title,
            i_window_data.size.width,
            i_window_data.size.height,
            i_window_data.flags,
            &(yabge_context->sdl3.window_handle),
            &(yabge_context->sdl3.renderer)
        ) == false
    ) {
        YA_LOG(
            YA_INIT_LOG_NAMESPACE_TRACE,
            "SDL_CreateWindowAndRenderer() failed... `%s`",
            SDL_GetError()
        );

        return YA_ERR_CODE_FORMAT( YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_CreateWindowAndRenderer() failed...",
            "SDL_GetError: '%s'",
            SDL_GetError()
        );
    }

    if(TTF_Init() == false)
    {
        YA_LOG(
            YA_INIT_LOG_NAMESPACE_TRACE,
            "TTF_Init() failed... `%s`",
            SDL_GetError()
        );

        return YA_ERR_CODE_FORMAT( YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "TTF_Init() failed...",
            "SDL_GetError: '%s'",
            SDL_GetError()
        );
    }

    SDL_AudioSpec spec = {
        .channels = YA_INIT_AUDIO_CHANNELS,
        .format   = YA_INIT_AUDIO_FORMAT,
        .freq     = YA_INIT_AUDIO_FREQUENCY
    };

    yabge_context->sdl3.audio_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);

    if (yabge_context->sdl3.audio_device == 0) {
        return YA_ERR_CODE_FORMAT( YA_COMMON_ERROR_CODE_SDL3_FAILURE,
            "SDL_OpenAudioDevice() failed...",
            "SDL_GetError: '%s'",
            SDL_GetError()
        );
    }

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_TRACE,
        "Succsessfully initialized the yabge context!"
    );

/********
 * ya_ecs initiaization:
 ***/

     YA_LOG(
         YA_INIT_LOG_NAMESPACE_TRACE,
         "Initializing ECS."
     );

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_init(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_TRACE,
        "Succsessfully initialized ECS!"
    );

/********
 * ya_event initiaization:
 ***/

     YA_LOG(
         YA_INIT_LOG_NAMESPACE_TRACE,
         "Initializing event handler list."
     );

    YA_RESULT_ON_ERR_EXT(
        ya_event_init(),
        result
    ) {
         return YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_TRACE,
        "Succsessfully initialized event handler list!"
    );

/********
 * ya_event initiaization:
 ***/

        YA_LOG(
            YA_INIT_LOG_NAMESPACE_TRACE,
            "Initializing keyboard event list."
        );

    YA_RESULT_ON_ERR_EXT(
        ya_keyboard_event_list_init(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_TRACE,
        "Succsessfully initialized keyboard event list!"
    );


    YA_LOG(
        YA_INIT_LOG_NAMESPACE_INFO,
        "Initialization was successful!"
    );

    ya_is_initialized_value = true;

    return YA_OK;

}

bool
ya_is_initialized()
{return ya_is_initialized_value;}

void
ya_uninit() {

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_INFO,
        "Uninitializing yabge..."
    );

    ya_is_initialized_value = false;

    __auto_type context = ya_init_yabge_context();
    ya_render_clear();

    if(context->sdl3.renderer)
        SDL_DestroyRenderer(context->sdl3.renderer);

    if(context->sdl3.window_handle)
        SDL_DestroyWindow(context->sdl3.window_handle);

    if(context->sdl3.audio_device)
        SDL_CloseAudioDevice(context->sdl3.audio_device);

    context->sdl3.window_handle = nullptr;
    context->sdl3.renderer      = nullptr;
    context->sdl3.audio_device  = 0;

    SDL_Quit();

    YA_LOG(
        YA_INIT_LOG_NAMESPACE_INFO,
        "Finished uninitializing yabge, goodbye!"
    );

}
