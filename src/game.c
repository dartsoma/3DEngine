#include "SDL_stdinc.h"
#include "editor.h"
#include "gfc_color.h"
#include "simple_json.h"
#include "simple_logger.h"
#include <SDL.h>
#include <stdint.h>

#include "gfc_actions.h"
#include "gfc_audio.h"
#include "gfc_config_def.h"
#include "gfc_input.h"
#include "gfc_matrix.h"
#include "gfc_string.h"
#include "gfc_vector.h"

#include "gf2d_actor.h"
#include "gf2d_font.h"
#include "gf2d_mouse.h"
#include "gf2d_sprite.h"

#include "camera_controller.h"
#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"
#include "gf3d_vgraphics.h"
#include "level.h"
#include "ui_core.h"
#include "model.h"

#include "entity_core.h"
#include "player.h"

extern int __DEBUG;

static int _done = 0;
static Uint32 frame_delay = 33;
static float fps = 0;
static float typedebounce = 0;

void parse_arguments(int argc, char* argv[]);
void game_frame_delay();

void exitGame() {
    _done = 1;
}

#define GS_QUIT 0
#define GS_MENU 1
#define GS_PLAY 2
#define GS_EDITOR 3

int main(int argc, char* argv[]) {
    // local variables
    int lastUpdate = SDL_GetTicks();
    int current;
    float deltatime, deltastep = 0;
    int mousestate;
    Entity* player;
    Sprite* bg;
    uint8_t gamestate = 1;

    // initializtion
    parse_arguments(argc, argv);
    init_logger("gf3d.log", 0);
    slog("gf3d begin");
    // gfc init
    gfc_input_init("config/input.cfg");
    gfc_config_def_init();
    gfc_action_init(1024);
    // gf3d init
    gf3d_vgraphics_init("config/setup.cfg");
    // max value
    gf2d_font_init("config/font.cfg");
    gf2d_actor_init(1000);

    // game initX
    srand(SDL_GetTicks());
    slog_sync();
    bg = gf2d_sprite_load_image("images/bg_flat.png");
    gf2d_mouse_load("actors/mouse.actor");

    define_windows(&gamestate);

    entity_manager_init(1000);
    level_setup();
    level_select("base");

    // GFC_Matrix4 *view = gf3d_vgraphics_get_view_matrix();
    //  main game loop
    //
    toggle_windows("main_menu");
    while (!_done) {
        if (gamestate == GS_QUIT) {
            _done = 1;
            continue;
        }
        gfc_input_update();
        gf2d_mouse_update();
        gf2d_font_update();

        // mouseclicked
        mousestate = 0;
        mousestate |= gf2d_mouse_button_pressed(0);
        mousestate |= (gf2d_mouse_button_pressed(1) << 1);

        current = SDL_GetTicks();

        deltatime = (current - lastUpdate) / 1000.f;
        deltastep += deltatime;

        if (gamestate == GS_PLAY || gamestate == GS_EDITOR) {
            entity_manager_think();
        }

        if (deltastep < 0) {
            deltastep = 0; // Cap at 60 FPS
        } else if (deltastep > 1.0f) {
            deltastep = 1.0f;
        }

        while (deltastep >= 0.016) {
            // phys
            deltastep -= 0.016;
            // type debounce

            update_text(&typedebounce);
            update_windows(gf2d_mouse_get_position(), mousestate); // do all logic
            if (gamestate == GS_PLAY || gamestate == GS_EDITOR) {
                entity_manager_update();
            }
        }
        lastUpdate = current;

        // camera updaes

        camera_view_scene();

        // gfc_matrix4_view(*view, gfc_vector3d(0, 10, 0), gfc_vector3d(0, 0, 0),
        //                 gfc_vector3d(0, 0, 1));

        gf3d_vgraphics_render_start();

        if (gamestate == GS_PLAY) {
            entity_manager_draw();
            level_build();
        }

        if (gamestate == GS_EDITOR) {
            editor_draw_all();
            slog("drawing");
        }

        // delete soon
        // snprintf(name, sizeof(name), "Speed: %f", player_get_speed(player));

        // delete soon

        // draw active windows

        // window should display mouse
        update_windows(gf2d_mouse_get_position(), mousestate);
        // gf2d_font_draw_line_tag("hello", 1, GFC_COLOR_BLACK, gfc_vector2d(393, 68));
        if (SDL_GetRelativeMouseMode() == SDL_FALSE) {
            gf2d_mouse_draw();
        }

        gf3d_vgraphics_render_end();
        if (gfc_input_command_down("exit"))
            _done = 1; // exit condition
        game_frame_delay();
    }
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());
    // cleanup
    slog("gf3d program end");
    exit(0);
    slog_sync();
    return 0;
}

void parse_arguments(int argc, char* argv[]) {
    int a;

    for (a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--debug") == 0) {
            __DEBUG = 1;
        }
    }
}

void game_frame_delay() {
    Uint32 diff;
    static Uint32 now;
    static Uint32 then;
    then = now;
    slog_sync(); // make sure logs get written when we have time to write it
    now = SDL_GetTicks();
    diff = (now - then);
    if (diff < frame_delay) {
        SDL_Delay(frame_delay - diff);
    }
    fps = 1000.0 / MAX(SDL_GetTicks() - then, 0.001);
    // slog("fps: %f",fps);
}
/*eol@eof*/
