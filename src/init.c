#include "../module/engine/ya_init.h"
#include "../module/common/ya_cli.h"
#include "../module/common/ya_log.h"

YA_ECGEN(
    init, INIT,
    MEMORY_ALLOCATION_FAILED, "Memory allocation failed, returned a nullptr.",
    ARGUMENT_PARSING_FAILED, "Failed to parse cli arguments."
)

[[nodiscard]]
ya_result
ya_init(
    YA_IN  const char *i_vargs[],
    YA_IN  size_t i_cargs,
    YA_IN  size_t i_window_height,
    YA_IN  size_t i_window_width,
    YA_OUT yabge_context **o_context
) {

    struct ya_cli_parsed_argument *arguments = nullptr;
    size_t argument_count = 0;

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
        YA_RESULT_CLEANUP(result);
        return YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_ARGUMENT_PARSING_FAILED);
    }

    bool logging = false;
    char *logfile = nullptr;

    for(size_t i = 0; i < argument_count; i++) 
    {
        struct ya_cli_parsed_argument arg = arguments[i];

        if(
            YA_CLI_PARSED_ARGUMENT_MATCH(
                arg, 
                YA_CLI_ARGUMENT_ID_LOG, 
                YA_CLI_ARGUMENT_SYMBOLS_YABGE
            )
        ) {
            logging = true;
        }

        if(
            YA_CLI_PARSED_ARGUMENT_MATCH(
                arg, 
                YA_CLI_ARGUMENT_ID_LOGFILE, 
                YA_CLI_ARGUMENT_SYMBOLS_YABGE
            )
        ) {
            if(arg.value.kind != YA_CLI_ARGUMENT_VALUE_KIND_STRING) {
                return YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_ARGUMENT_PARSING_FAILED);
            }
            char *filepath = YA_CLI_ARGUMENT_VALUE_KIND_STRING_GET(arg.value.data);
            filepath
        }        
       
    }


    if( SDL_Init( SDL_INIT_VIDEO ) == false )
    {
        SDL_Log( "SDL could not initialize! SDL error: %s\n", SDL_GetError() );
        // success = false;
    }




    return YA_OK;
}