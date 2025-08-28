#pragma once
#include "common/ya_result.h"
#include "engine/ecs/ya_ecs.h"
#include "engine/ecs/ya_query.h"
#include "engine/ya_deltatime.h"
#include "engine/ya_render.h"
#include "engine/ya_event.h"
#include "engine/states/ya_state_quit.h"

#define YA_MAIN_ENTRY_ARGV_NAME ya_argv
#define YA_MAIN_ENTRY_ARGC_NAME ya_argc

#define YA_MAIN_ENTRY_ARGV_VALUE_SAFE \
    (YA_MAIN_ENTRY_ARGC_NAME <= 1 ? (const char*[]){nullptr} : (const char **)&(YA_MAIN_ENTRY_ARGV_NAME[1]))

#define YA_MAIN_ENTRY_ARGC_VALUE_SAFE \
    (size_t)(YA_MAIN_ENTRY_ARGC_NAME - 1 < 0 ? 0 : YA_MAIN_ENTRY_ARGC_NAME - 1)

#define YA_MAIN_ENTRY \
    int main(int YA_MAIN_ENTRY_ARGC_NAME, char *YA_MAIN_ENTRY_ARGV_NAME[])

#define YA_MAIN_INIT_FOR_MAIN_ENTRY(__i_window_data, ...) \
    if(YA_MAIN_ENTRY_ARGC_NAME <= 1) return 1; \
    YA_RESULT_ON_ERR_EXT( \
        ya_init( \
            YA_MAIN_ENTRY_ARGV_VALUE_SAFE, \
            YA_MAIN_ENTRY_ARGC_VALUE_SAFE, \
            __i_window_data \
        ), \
        result \
    ) { \
        YA_RESULT_PRINTER(result); \
        return 1; \
    }

#define YA_MAIN_LOOP \
    for( \
        ya_result_t render_result = YA_OK \
            ; \
        YA_RESULT_IS_OK \
        ( \
            YA_RESULT_IS_OK(render_result) && \
            ({ \
                ya_result_t returns = YA_OK; \
                YA_RESULT_ON_ERR_EXT ( \
                    ya_dt_framerate_regulator(ya_dt_get_framerate()), \
                    result \
                ) { \
                    returns = result; \
                    goto on_err; \
                } \
                YA_RESULT_ON_ERR_EXT( \
                    ya_event_poll_events_into_handlers(), \
                    result \
                ) { \
                    returns = result; \
                    goto on_err; \
                } \
                YA_RESULT_ON_ERR_EXT( \
                    ya_render_clear(), \
                    result \
                ) { \
                    returns = result; \
                    goto on_err; \
                } \
                YA_RESULT_ON_ERR_EXT( \
                    ya_ecs_system_run_all_systems(), \
                    result \
                ) { \
                    returns = result; \
                    goto on_err; \
                } \
                YA_RESULT_ON_ERR_EXT( \
                    ya_render_update(), \
                    result \
                ) { \
                    returns = result; \
                    goto on_err; \
                } \
                goto on_success; \
                on_err: \
                YA_DEBUG_BLOCK { \
                    YA_RESULT_PRINTER(returns); \
                } \
                on_success: \
                returns; \
            }) \
        ) \
            ; \
    )
        // render_result = ya_render_update() \
    )

    // && \
    // ({ \
    //     ya_ecs_state_value_i64_t quit = 0; \
    //     YA_RESULT_ON_ERR_EXT( \
    //         ya_query_state_load_i64(ya_ecs_engine_state_quit_registration, &quit), \
    //         result \
    //     ) { \
    //         YA_RESULT_PRINTER(result); \
    //     } \
    //     quit; \
    // }) != 1\
    // && \
    // YA_RESULT_IS_OK(result) \
