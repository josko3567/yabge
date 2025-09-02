#include "../yabge.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ya_init.h"
#include "../module/common/ya_log.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/components/ya_rect.h"
#include "../module/engine/components/ya_scale.h"
#include "../module/engine/components/ya_sprite.h"
// #include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ya_deltatime.h"
#include <limits.h>

int
main(
    int argc, const char *argv[]
)
{

    if(argc < 1) {
        return 1;
    }

    __auto_type result = ya_init(
        argc < 1 ? (const char**){nullptr} : &(argv[1]),
        argc - 1 < 0 ? 0 : argc - 1,
        (struct ya_window_data_ast){
            .size = {
                .width  = 1280,
                .height = 720
            },
            .title = __FILE__,
            .flags = 0
        }
    );

    YA_RESULT_PRINTER(result);

    struct ya_ecs_component_registry_and_data_ast character_sprite_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sprite_registration,
            .data = &(struct ya_ecs_engine_component_sprite_data_st) {
                .filepath = strdup("./test/sprites/samurai/IDLE.png"),
                .texture  = nullptr,
                .flags.use_rect_component_for_texture_rect = true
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
            .data = &(ya_type_scale_t){50.0}
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_rect_registration,
            .data = &(ya_type_rect_t){
                .height = 200.0,
                .width = 400.0
            }
        }
    };

    YA_RESULT_PRINTER(ya_ecs_entity_spawn(
        character_sprite_components,
        YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(character_sprite_components),
        nullptr
    ));

    SDL_Event e;
    bool quit = false;
    while( YA_RESULT_IS_OK(ya_dt_framerate_regulator(4)) && quit == false )
    {
        //Get event data
        while( SDL_PollEvent( &e ) == true )
        {
            //If event is quit type
            if( e.type == SDL_EVENT_QUIT )
            {
                //End the main loop
                quit = true;
            }
        }

        // Clear the screen
        SDL_SetRenderDrawColor(ya_init_yabge_context()->sdl3.renderer, 0, 0, 0, 255);
        SDL_RenderClear(ya_init_yabge_context()->sdl3.renderer);

        ya_result_t result = ya_ecs_system_run_all_systems();
        YA_RESULT_PRINTER(result);
        if(YA_RESULT_IS_ERR(result)) {
            break;
        }


        // Present the renderer
        SDL_RenderPresent(ya_init_yabge_context()->sdl3.renderer);

        //Update the surface
        SDL_UpdateWindowSurface( ya_init_yabge_context()->sdl3.window_handle );
    }

    ya_uninit();
    return 0;

}
