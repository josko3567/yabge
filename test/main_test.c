#include "../module/ya_main.h"
#include "../module/engine/ya_init.h"
#include "../module/common/ya_log.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/components/ya_rect.h"
#include "../module/engine/components/ya_scale.h"
#include "../module/engine/components/ya_sprite.h"

YA_MAIN_ENTRY {

    if(YA_MAIN_ENTRY_ARGC_NAME < 1)
        return 1;

    YA_RESULT_ON_ERR_EXT(
        ya_init(
            YA_MAIN_ENTRY_ARGV_VALUE_SAFE,
            YA_MAIN_ENTRY_ARGC_VALUE_SAFE,
            (struct ya_window_data_ast) {
                .flags = 0,
                .size = {
                    .height = 1280,
                    .width  =  720
                },
                .title = __FILE__
            }
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    struct ya_ecs_component_registry_and_data_ast character_sprite_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sprite_registration,
            .data = &(struct ya_ecs_engine_component_sprite_data_st) {
                .filepath = strdup("./test/sprites/samurai/IDLE.png"),
                .texture  = nullptr,
                .flags.use_image_rect = true
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_coord_registration,
            .data = &(ya_type_coord_t){
                .x = 100.0,
                .y = 100.0
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_scale_registration,
            .data = &(ya_type_scale_t){5.0}
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_rect_registration,
            .data = &(ya_type_rect_t){
                .height = 200.0,
                .width = 400.0
            }
        }
    };

    YA_RESULT_PRINTER(
        ya_ecs_entity_spawn(
            character_sprite_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(character_sprite_components),
            nullptr
        )
    );

    YA_MAIN_LOOP {




    }

    ya_uninit();
    return 0;
}
