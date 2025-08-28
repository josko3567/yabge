#pragma once
#include "../common/ya_result.h"
#include "../common/ya_ll.h"
#include "../engine/ecs/ya_ecs.h"
#include "../xmva/ya_ecgen_template.h"
#include <SDL3/SDL_events.h>
#include <stdint.h>

YA_ECGEN_TEMPLATE(
    event, EVENT,
    EVENT_HANDLES_NOT_INITIALIZED
)

typedef ya_result_t (*ya_event_handler_function)(SDL_Event*);

struct ya_event_handler_st
{
    ya_ecs_object_type_uid_t  type_uid;
    ya_event_handler_function function;
    SDL_EventType           event_type;
};

YA_LL_DEFINE_TEMPLATE(event_handler_list, struct ya_event_handler_st);

#define YA_EVENT_ANY_EVENT_HANDLER_CREATE_NAME(__event_handler_space, __event_handler_name) \
    ya_event_ ## __event_handler_space ## _event_handler_ ## __event_handler_name

#define YA_EVENT_ANY_EVENT_HANDLER_CREATE_VARIABLE(__event_handler_space, __event_handler_name) \
    struct ya_event_handler_st YA_EVENT_ANY_EVENT_HANDLER_CREATE_NAME(__event_handler_space, __event_handler_name)

#define YA_EVENT_USER_EVENT_HANDLER_CREATE_VARIABLE(__event_handler_name) \
    YA_ECS_ANY_EVENT_HANDLER_CREATE_VARIABLE(user, __event_handler_name)

#define YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE(__event_handler_name) \
    YA_EVENT_ANY_EVENT_HANDLER_CREATE_VARIABLE(engine, __event_handler_name)


#define YA_EVENT_ANY_EVENT_HANDLER_CREATE_VARIABLE_HEADER(__event_handler_space, __event_handler_name) \
    extern YA_EVENT_ANY_EVENT_HANDLER_CREATE_VARIABLE(__event_handler_space, __event_handler_name)

#define YA_EVENT_USER_EVENT_HANDLER_CREATE_VARIABLE_HEADER(__event_handler_name) \
    YA_EVENT_ANY_EVENT_HANDLER_CREATE_VARIABLE_HEADER(user, __event_handler_name)

#define YA_EVENT_ENGINE_EVENT_HANDLER_CREATE_VARIABLE_HEADER(__event_handler_name) \
    YA_EVENT_ANY_EVENT_HANDLER_CREATE_VARIABLE_HEADER(engine, __event_handler_name)


#define YA_EVENT_ANY_EVENT_HANDLER_FINALIZE( \
    __event_handler_space, \
    __event_handler_name, \
    __sdl_event_type, \
    __function_pointer \
) \
    YA_EVENT_ANY_EVENT_HANDLER_CREATE_NAME(__event_handler_space, __event_handler_name) = \
        (struct ya_event_handler_st) \
        { \
            .event_type = __sdl_event_type, \
            .function = __function_pointer, \
            .type_uid  = ya_ecs_type_uid_reserver() \
        }

#define YA_EVENT_USER_EVENT_HANDLER_FINALIZE( \
    __event_handler_name, \
    __sdl_event_type, \
    __function_pointer \
) \
    YA_EVENT_ANY_EVENT_HANDLER_FINALIZE(user, __event_handler_name, __sdl_event_type, __function_pointer)

#define YA_EVENT_USER_EVENT_HANDLER_FINALIZE_AND_ADD( \
    __event_handler_name, \
    __sdl_event_type, \
    __function_pointer \
) \
    ({ \
    YA_EVENT_USER_EVENT_HANDLER_FINALIZE(user, __event_handler_name, __sdl_event_type, __function_pointer); \
    ya_event_add_handler( \
            YA_EVENT_ANY_EVENT_HANDLER_CREATE_NAME(user, __event_handler_name)); \
    })

#define YA_EVENT_ENGINE_EVENT_HANDLER_FINALIZE( \
    __event_handler_name, \
    __sdl_event_type, \
    __function_pointer \
) \
    YA_EVENT_ANY_EVENT_HANDLER_FINALIZE(engine, __event_handler_name, __sdl_event_type, __function_pointer)

#define YA_EVENT_ENGINE_EVENT_HANDLER_FINALIZE_AND_ADD( \
    __event_handler_name, \
    __sdl_event_type, \
    __function_pointer \
) \
    ({ \
    YA_EVENT_ENGINE_EVENT_HANDLER_FINALIZE(__event_handler_name, __sdl_event_type, __function_pointer); \
    ya_event_add_handler( \
            YA_EVENT_ANY_EVENT_HANDLER_CREATE_NAME(engine, __event_handler_name)); \
    })

extern struct ya_ll_event_handler_list_st *
ya_event_handlers[SDL_EVENT_LAST];

bool
ya_event_is_initialized();

[[nodiscard]]
ya_result_t
ya_event_add_handler(
    YA_IN struct ya_event_handler_st i_handler
);

[[nodiscard]]
ya_result_t
ya_event_remove_handler(
    YA_IN struct ya_event_handler_st i_event_handler
);

[[nodiscard]]
ya_result_t
ya_event_poll_events_into_handlers();

[[nodiscard]]
ya_result_t
ya_event_init();

[[nodiscard]]
ya_result_t
ya_event_post_init();
