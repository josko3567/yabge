#include <SDL3/SDL_events.h>

#include "../module/common/ya_result.h"
#include "../module/engine/ya_event.h"
#include "../module/common/ya_ll.h"
#include "../module/common/ya_errors.h"
#include "../module/xmva/ya_ecgen_body.h"

#include "../module/engine/event/ya_event_quit.h"
#include "../module/engine/event/ya_event_keypress_passtrough.h"
// #include "../module/common/ya_log.h"

YA_ECGEN_BODY(
    event, EVENT,
    EVENT_HANDLES_NOT_INITIALIZED,
        "ya_event_handlers was not initialized prior to adding/removing/calling a handler."
)

YA_LL_DEFINE_BODY(event_handler_list, struct ya_event_handler_st);

struct ya_ll_event_handler_list_st *
ya_event_handlers[SDL_EVENT_LAST] = {0};

bool ya_event_handlers_initialized = false;

bool
ya_event_is_initialized()
{
    return ya_event_handlers_initialized;
}

[[nodiscard]]
ya_result_t
ya_event_init()
{
    for(typeof(SDL_EVENT_LAST) i = 0; i < SDL_EVENT_LAST; i++)
    {
        __auto_type head = ya_ll_event_handler_list_spawn_node((struct ya_event_handler_st){0});
        if(head == nullptr)
        {
            return YA_ERR_CODE(
                YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
                "ya_ll_event_handler_list_spawn_node failed",
                "ya_ll_event_handler_list_spawn_node returned a nullptr."
            );
        }
        ya_event_handlers[i] = head;
    }

    ya_event_handlers_initialized = true;

    YA_RESULT_ON_ERR_EXT(
        ya_event_post_init(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_event_post_init()
{
    YA_RESULT_ON_ERR_EXT(
        ya_event_engine_event_handler_quit_finalize_and_add(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_RESULT_ON_ERR_EXT(
        ya_event_engine_event_handler_keypress_passtrough_finalize_and_add(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }
    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_event_add_handler(
    YA_IN struct ya_event_handler_st i_event_handler
) {

    YA_DEBUG_ASSERT(
        ya_event_is_initialized()
    ) {
        return YA_ERR_CODE_ONLY(YA_EVENT_ERROR_CODE_EVENT_HANDLES_NOT_INITIALIZED);
    }

    YA_DEBUG_ASSERT(
        i_event_handler.event_type >= 0 &&
        i_event_handler.event_type < SDL_EVENT_LAST &&
        i_event_handler.function != nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
    }

    struct ya_ll_event_handler_list_st *head = ya_event_handlers[i_event_handler.event_type];

    __auto_type temp = ya_ll_event_handler_list_spawn_and_append_after_tail(
        head, i_event_handler);

    if(temp == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ll_event_handler_list_spawn_and_append_after_tail failed",
            "ya_ll_event_handler_list_spawn_and_append_after_tail returned a nullptr."
        );
    }

    return YA_OK;
}

ya_result_t
ya_event_remove_handler(
    YA_IN struct ya_event_handler_st i_event_handler
) {

    YA_DEBUG_ASSERT(
        ya_event_is_initialized()
    ) {
        return YA_ERR_CODE_ONLY(YA_EVENT_ERROR_CODE_EVENT_HANDLES_NOT_INITIALIZED);
    }

    YA_DEBUG_ASSERT(
        i_event_handler.event_type >= 0 &&
        i_event_handler.event_type < SDL_EVENT_LAST &&
        i_event_handler.function == nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
    }

    struct ya_ll_event_handler_list_st
        *prev = ya_event_handlers[i_event_handler.event_type],
        *head = ya_event_handlers[i_event_handler.event_type] != nullptr
            ? YA_LL_NEXT(ya_event_handlers[i_event_handler.event_type])
            : nullptr;

    YA_LL_FOREACH(head, dummy) {
        if(YA_LL_DATA(dummy).type_uid == i_event_handler.type_uid)
        {
            ya_ll_event_handler_list_destroy_node(dummy, prev);
            break;
        }
        prev = dummy;
    }

    return YA_OK;
}

/// This takes
ya_result_t
ya_event_poll_events_into_handlers()
{
    YA_DEBUG_ASSERT(
        ya_event_is_initialized()
    ) {
        return YA_ERR_CODE_ONLY(YA_EVENT_ERROR_CODE_EVENT_HANDLES_NOT_INITIALIZED);
    }

    SDL_Event event;
    while( SDL_PollEvent( &event ) == true )
    {

        SDL_EventType index = event.type;

        struct ya_ll_event_handler_list_st
            *head = ya_event_handlers[event.type] != nullptr
                ? YA_LL_NEXT(ya_event_handlers[event.type])
                : nullptr;

        YA_LL_FOREACH( // This auto checks for nullptrs and skips.
            head, dummy)
        {
            YA_RESULT_ON_ERR_EXT(
                YA_LL_DATA(dummy).function(&event),
                result
            ) {
                return YA_RESULT_APPEND_TRACE(result);
            }
        }
    }
    return YA_OK;
}
