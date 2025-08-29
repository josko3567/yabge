#include "../module/engine/ya_keyboard.h"
#include "../module/common/ya_errors.h"
#include "../module/common/ya_ll.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_log.h"

#include "../module/engine/ya_event.h"
#include "../module/engine/event/ya_event_keypress_passtrough.h"
#include "../module/engine/ya_keyboard.h"
#include "../module/engine/ya_engine_levels.h"

#include <SDL3/SDL_events.h>

YA_LL_DEFINE_BODY(keyboard_event_list, ya_keyboard_event_t);

struct ya_ll_keyboard_event_list_st *
ya_keyboard_event_list_head = nullptr;

bool
ya_keyboard_event_list_is_initialized()
{return ya_keyboard_event_list_head != nullptr;}

ya_result_t
ya_keyboard_event_list_init()
{
    __auto_type head = ya_ll_keyboard_event_list_spawn_node(
        (ya_keyboard_event_t){0}
    );
    if(head == nullptr)
    {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ll_keyboard_event_list_spawn_node failed",
            "ya_ll_keyboard_event_list_spawn_node returned a nullptr"
        );
    }
    ya_keyboard_event_list_head = head;
    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_keyboard_event_get_list_head(
    YA_OUT struct ya_ll_keyboard_event_list_st **o_head
)
{
    YA_DEBUG_ASSERT(
        ya_keyboard_event_list_is_initialized()
    ) {
        return YA_ERR(
            "Keyboard event list uninitialized",
            "You didn't call it dummy!"
        );
    }

    YA_DEBUG_ASSERT(
        o_head != nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
    }

    *o_head = ya_keyboard_event_list_head;
    return YA_OK;

}

/*** SYSTEMS */

YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(keyboard_event_cleanup);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_keyboard_event_cleanup_function()
{
    YA_DEBUG_ASSERT(
        ya_keyboard_event_list_is_initialized()
    ) {
        return YA_ERR(
            "Keyboard event list uninitialized",
            "You didn't call it dummy!"
        );
    }

    YA_DEBUG_BLOCK
    {
        YA_LOG(
            YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_LOG_NAMESPACE_TRACE,
            "Listing all events in the keyboard event list..."
        );

        YA_LL_FOREACH(YA_LL_NEXT(ya_keyboard_event_list_head), dummy)
        {
            YA_LOG(
                YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_LOG_NAMESPACE_TRACE,
                "%s: %s",
                (YA_LL_DATA(dummy).type == SDL_EVENT_KEY_DOWN) ? "DOWN" : "UP", SDL_GetKeyName(YA_LL_DATA(dummy).key.key)
            );
        }
    }

    struct ya_ll_keyboard_event_list_st *head = YA_LL_NEXT(ya_keyboard_event_list_head);
    if(head != nullptr)
    {
        ya_ll_keyboard_event_list_destroy_list(&head);
    }
    YA_LL_NEXT(ya_keyboard_event_list_head) = nullptr;

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_keyboard_event_cleanup_finalize_and_add()
{
    ya_result_t returns = YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD(
        keyboard_event_cleanup,
        ya_ecs_engine_system_keyboard_event_cleanup_function,
        YA_ECS_ENGINE_SYSTEM_LEVEL_KEYBOARD_EVENT_CLEANUP
    );
    return YA_RESULT_APPEND_TRACE(returns);
}


/*** EVENTS */

YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE(keypress_passtrough_keydown);
YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE(keypress_passtrough_keyup);

[[nodiscard]]
ya_result_t
ya_event_engine_event_handler_keypress_passtrough_function(
    SDL_Event *event
) {
    YA_LOG(
        YA_EVENT_ENGINE_EVENT_HANDLER_KEYPRESS_PASSTROUGH_LOG_NAMESPACE_TRACE,
        "%s called. %s: %s",
        __func__, (event->type == SDL_EVENT_KEY_DOWN) ? "DOWN" : "UP", SDL_GetKeyName(event->key.key)
    );

    YA_DEBUG_ASSERT(
        ya_keyboard_event_list_is_initialized()
    ) {
        return YA_ERR(
            "Keyboard event list uninitialized",
            "You didn't call it dummy!"
        );
    }

    if(
        ya_ll_keyboard_event_list_spawn_and_append_after_tail(
            ya_keyboard_event_list_head, *event
        ) == nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
    }

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_event_engine_event_handler_keypress_passtrough_finalize_and_add()
{
    YA_RESULT_ON_ERR_EXT(
        YA_EVENT_ENGINE_EVENT_HANDLER_FINALIZE_AND_ADD(
            keypress_passtrough_keydown, SDL_EVENT_KEY_DOWN, ya_event_engine_event_handler_keypress_passtrough_function),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_RESULT_ON_ERR_EXT(
        YA_EVENT_ENGINE_EVENT_HANDLER_FINALIZE_AND_ADD(
            keypress_passtrough_keyup, SDL_EVENT_KEY_UP, ya_event_engine_event_handler_keypress_passtrough_function),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    return YA_OK;
}
