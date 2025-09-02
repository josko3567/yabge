#include "../yabge.h"
#include "../module/engine/ya_deltatime.h"

int main(int argc, char* argv[]) {

    if(argc < 1) {
        return 1;
    }

    // int x = 010;
    // printf("%x", (int)c %2);

    __auto_type result = ya_init(
        argc < 1 ? (const char**){nullptr} : (const char**)&(argv[1]),
        argc - 1 < 0 ? 0 : argc - 1,
        (struct ya_window_data_ast){
            .size = {
                .width  = 1280,
                .height = 720
            },
            .title = "YABGE Test 🔥🔥🔥!",
            .flags = 0
        }
    );

    YA_RESULT_PRINTER(result);

    SDL_Event e;
    bool quit = false;
    while( YA_RESULT_IS_OK(ya_dt_framerate_regulator(15)) && quit == false )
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
        //Fill the surface white
        // SDL_FillSurfaceRect(
        //     ya_init_yabge_context()->sdl3.screen_surface,
        //     nullptr,
        //     SDL_MapSurfaceRGB( ya_init_yabge_context()->sdl3.screen_surface, 0x00, 0x00, 0x00 )
        // );

        //Update the surface
        SDL_UpdateWindowSurface( ya_init_yabge_context()->sdl3.window_handle );
    }

    ya_uninit();
    return 0;
}
