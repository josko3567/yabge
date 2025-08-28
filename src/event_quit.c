#include "../module/engine/ya_event.h"
#include "../module/engine/event/ya_event_quit.h"
#include "../module/common/ya_result.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/common/ya_log.h"
#include "../module/engine/states/ya_state_quit.h"

#include <SDL3/SDL_events.h>

YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE(quit);

[[nodiscard]]
ya_result_t
ya_event_engine_event_handler_quit_function(
    SDL_Event *event
) {
    YA_LOG(
        YA_EVENT_ENGINE_EVENT_HANDLER_QUIT_LOG_NAMESPACE_TRACE,
        "%s called.",
        __func__
    );

    YA_RESULT_ON_ERR_EXT(
        ya_query_state_save_i64(
            ya_ecs_engine_state_quit_registration,
            YA_ECS_ENGINE_STATE_QUIT_VALUE_QUIT
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_event_engine_event_handler_quit_finalize_and_add()
{
    YA_RESULT_ON_ERR_EXT(
        YA_EVENT_ENGINE_EVENT_HANDLER_FINALIZE_AND_ADD(
            quit, SDL_EVENT_QUIT, ya_event_engine_event_handler_quit_function),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }
    return YA_OK;
}
