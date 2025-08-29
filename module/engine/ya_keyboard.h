#pragma once
#include "../engine/ecs/ya_ecs.h"
#include "../common/ya_ll.h"
#include <SDL3/SDL_events.h>

// 1 Engine level postamble system, to clear the list.
// 1 Event handler to intake keyboard events and add them to the list.

typedef SDL_Event ya_keyboard_event_t;

YA_LL_DEFINE_TEMPLATE(keyboard_event_list, ya_keyboard_event_t);

extern struct ya_ll_keyboard_event_list_st *
ya_keyboard_event_list_head;

ya_result_t
ya_keyboard_event_list_init();

bool
ya_keyboard_event_list_is_initialized();

[[nodiscard]]
ya_result_t
ya_keyboard_event_get_list_head(
    YA_OUT struct ya_ll_keyboard_event_list_st **o_head
);
