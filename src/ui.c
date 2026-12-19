#include "ent_editor.h"
#include "entity_core.h"
#include "gfc_color.h"
#include "gfc_types.h"
#include "simple_logger.h"
#include "player.h"
#include "gfc_shape.h"
#include "gfc_vector.h"
#include "gfc_input.h"
#include "gf2d_font.h"
#include "ui_core.h"
#include "level.h"
#include "editor.h"
#include <stdint.h>
#include <string.h>

// ** //

/**
 * @note each window will have its own blueprint in json
 **/

#define TYPE_CD 0.1

int win_count;
W_Element** ui; // stores all window references
Uint8 istyping;
W_TextArea* typingarea;
GFC_HashMap* hash;
GFC_HashMap* label_hash;
GFC_Color base;
uint8_t* gs;

// Reads json and populates ui elements

void define_windows(uint8_t* gamestate) {
    SJson *json, *win;
    int i, c, j, k;

    gs = gamestate;

    json = sj_load("./def/.ui");

    if (!json) {
        slog("bad ui def");
        return;
    }

    base = GFC_COLOR_WHITE;
    json = sj_object_get_value(json, "ui");
    c = sj_array_get_count(json);
    win_count = c;
    hash = gfc_hashmap_new();
    label_hash = gfc_hashmap_new();
    ui = (W_Element**)malloc(sizeof(W_Element*) * c);
    typingarea = NULL;
    for (i = 0; i < c; i++) {
        SJson* value;
        char imagepath[255] = "";
        imagepath[0] = '\0';
        W_Element* element = (W_Element*)malloc(sizeof(W_Element));
        W_Window* root = (W_Window*)malloc(sizeof(W_Window));
        if (!root)
            continue;
        element->data = (W_Window*)root;
        root->name[0] = '\0';
        element->active = 0;
        element->parent = NULL;
        win = sj_array_get_nth(json, i);
        strcpy(root->name, sj_object_get_string(win, "name"));

        // index
        gfc_hashmap_insert(hash, root->name, element);

        value = sj_object_get_value(win, "size");
        value = sj_array_get_nth(value, 0);
        sj_get_float_value(value, &root->size.x);
        value = sj_object_get_value(win, "size");
        value = sj_array_get_nth(value, 1);
        sj_get_float_value(value, &root->size.y);

        value = sj_object_get_value(win, "position");
        value = sj_array_get_nth(value, 0);
        sj_get_float_value(value, &root->position.x);
        value = sj_object_get_value(win, "position");
        value = sj_array_get_nth(value, 1);
        sj_get_float_value(value, &root->position.y);

        if (sj_object_get_string(win, "sprite") != NULL) {
            strcpy(imagepath, sj_object_get_string(win, "sprite"));
            slog("background loaded for %s", root->name);
        }

        if (strcmp(imagepath, "") != 0) {
            root->sprite = gf2d_sprite_load_image(imagepath);
        }

        win = sj_object_get_value(win, "elements");
        k = sj_array_get_count(win);
        root->objs = (W_Element**)malloc(sizeof(W_Element*) * k);
        memset(root->objs, 0, sizeof(W_Element*) * k);

        // must be uint8
        root->obj_count = k;

        for (j = 0; j < k; j++) {
            SJson* el;
            int type;
            el = sj_array_get_nth(win, j);
            sj_object_get_int(el, "type", &type);

            switch (type) {
                case EL_BUTTON:
                    root->objs[j] = create_button(el, element);
                    break;
                case EL_LABEL:
                    root->objs[j] = create_label(el, element);
                    break;
                case EL_TEXTAREA:
                    root->objs[j] = create_textarea(el, element);
                    break;
                case EL_CONTAINER:
                    root->objs[j] = create_container(el, element);
                    break;
                case EL_IMAGE:
                    root->objs[j] = create_image(el, element);
                    break;
                default:
                    break;
            }
            // slog("Entity %d complete", j);
        }
        ui[i] = element;
        // slog("Window %d complete", i);
    }
    sj_free(json);
}

W_Element* create_container(SJson* j, W_Element* parent) {
    //  create
    int i, k;
    SJson* value;

    W_Element* element = (W_Element*)malloc(sizeof(W_Element));
    W_Window* cont = (W_Window*)malloc(sizeof(W_Window));
    if (!cont) {
        free(element);
        return NULL;
    }
    cont->name[24] = '\0';
    element->data = (W_Window*)cont;
    element->parent = parent;

    strcpy(cont->name, sj_object_get_string(j, "name"));

    gfc_hashmap_insert(hash, cont->name, element);

    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &cont->size.x);
    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &cont->size.y);

    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &cont->position.x);
    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &cont->position.y);

    sj_object_get_uint8(j, "active", &element->active);
    sj_object_get_uint8(j, "type", &element->type);

    j = sj_object_get_value(j, "elements");
    k = sj_array_get_count(j);
    cont->objs = (W_Element**)malloc(sizeof(W_Element*) * k);
    memset(cont->objs, 0, sizeof(W_Element*) * k);

    cont->obj_count = k;
    for (i = 0; i < k; i++) {
        SJson* el;
        int type;
        el = sj_array_get_nth(j, i);

        sj_object_get_int(el, "type", &type);

        switch (type) {
            case EL_BUTTON:
                cont->objs[i] = create_button(el, element);
                break;
            case EL_LABEL:
                cont->objs[i] = create_label(el, element);
                break;
            case EL_TEXTAREA:
                cont->objs[i] = create_textarea(el, element);
                break;
            case EL_CONTAINER:
                cont->objs[i] = create_container(el, element);
                break;
            case EL_IMAGE:
                cont->objs[i] = create_image(el, element);
                break;
            default:
                break;
        }
        // slog("Sub Entity %d from %s complete", i, cont->name);
    }

    return element;
}

// label updates itself

void submit_text(Uint8 id) {
    switch (id) {
        case 0:
            break;
    }

    return;
}

void update_text(float* debounce) {
    if (*debounce > 0)
        return;
    if (!typingarea)
        return;

    int i;

    int slen = strlen(typingarea->text);

    if (gfc_input_key_down("RETURN") && slen > 0) {
        submit_text(typingarea->id);
        strcpy(typingarea->text, "");
        return;
    }

    if (gfc_input_key_down("BACKSPACE") && slen > 0) {
        typingarea->text[slen - 1] = '\0';
        *debounce = TYPE_CD;
        return;
    }

    if (slen >= 254)
        return;

    if (gfc_input_key_down(" ")) {
        char temp[2] = {' ', '\0'};
        strcat(typingarea->text, temp);
        *debounce = TYPE_CD;
    } else {
        if (gfc_input_key_down("/")) {
            char temp[2] = {' ', '\0'};
            strcat(typingarea->text, temp);
            *debounce = TYPE_CD;
        } else {
            // higher ascii values have higher precedence rather than what was pressed last on the
            // last active frame

            for (i = 33; i < 123; i++) {
                char temp[2] = {i, '\0'};

                if (gfc_input_key_down(temp) && i != 33) {
                    strcat(typingarea->text, temp);
                    *debounce = TYPE_CD;
                    break;

                    strcat(typingarea->text, temp);
                    *debounce = TYPE_CD;
                    break;
                }
            }
        }
    }
}

// Reads json and populates ui elements

void update_container(W_Element* w, GFC_Circle* click_loc, int mousestate) {
    int i;

    W_Window* win = (W_Window*)w->data;

    for (i = 0; i < win->obj_count; i++) {
        if (!win->objs[i]->active)
            continue;

        switch (win->objs[i]->type) {
            case 1: {
                W_Button* butt = (W_Button*)win->objs[i]->data;

                GFC_Vector2D position = gfc_vector2d(0, 0);
                position.x = win->position.x + butt->pos.x;
                position.y = win->position.y + butt->pos.y;
                GFC_Rect box = gfc_rect(position.x, position.y, butt->dim.x, butt->dim.y);

                if (mousestate & 1) {
                    if (gfc_circle_rect_overlap(*click_loc, box)) {
                        event_activate(butt->eventId);
                        mousestate = 0;
                    }
                }

                if (butt->sprite) {
                    gf2d_sprite_draw(
                        butt->sprite, position, &butt->size, NULL, NULL, NULL, &base, NULL, 0);
                }

                break;
            }

            case 2: {
                W_Label* la = (W_Label*)win->objs[i]->data;
                GFC_Vector2D position = gfc_vector2d(0, 0);
                position.x = win->position.x + la->pos.x;
                position.y = win->position.y + la->pos.y;

                // background
                if (la->sprite) {
                    gf2d_sprite_draw(
                        la->sprite, position, &la->size, NULL, NULL, NULL, &base, NULL, 0);
                }

                if (la->text)
                    gf2d_font_draw_line_tag(la->text, la->f_size, la->color, position);

                break;
            }

            case 3: {
                W_TextArea* ta = (W_TextArea*)win->objs[i]->data;

                GFC_Vector2D position = gfc_vector2d(0, 0);
                position.x = win->position.x + ta->pos.x;
                position.y = win->position.y + ta->pos.y;
                GFC_Rect box = gfc_rect(position.x, position.y, ta->dim.x, ta->dim.y);

                if (ta->sprite) {
                    gf2d_sprite_draw(
                        ta->sprite, position, &ta->size, NULL, NULL, NULL, &base, NULL, 0);
                }

                if (mousestate & 1) {
                    if (gfc_circle_rect_overlap(*click_loc, box)) {
                        typingarea = ta;
                        istyping = 1;
                    }
                }
                if (strlen(ta->text) > 0) {
                    gf2d_font_draw_line_tag(ta->text, ta->f_size, base, position);
                } else {
                    gf2d_font_draw_line_tag(ta->placeholder, ta->f_size, base, position);
                }
                break;
            }

            case 4: {
                update_container(win->objs[i], click_loc, mousestate);
                break;
            }
            case 5: {
                W_Image* img = (W_Image*)win->objs[i]->data;

                // show text at font size at location in regards to size
                GFC_Vector2D position = gfc_vector2d(0, 0);
                position.x = win->position.x + img->pos.x;
                position.y = win->position.y + img->pos.y;

                // background
                if (img->sprite) {
                    gf2d_sprite_draw(
                        img->sprite, position, &img->size, NULL, NULL, NULL, &base, NULL, 0);
                }
                break;
            }
        }
    }
}

W_Element* get_window(const char* name) {
    return gfc_hashmap_get(hash, name);
}

void event_activate(Uint8 id) {
    switch (id) {
        case 0:
            // do nothing
            break;
        // Transition Buttons
        //
        //
        case 1:
            *gs = 0;
            break;
        case 2:
            toggle_windows("main_menu");
            toggle_windows("level_select");
            break;
        case 3:
            toggle_windows("main_menu");
            toggle_windows("level_select_edit");
            break;
        case 6:
            toggle_windows("level_select");
            toggle_windows("main_menu");
            break;

            // Action Buttons
            //
            //
        case 7:
            // start level, level start

            toggle_windows("level_select");
            toggle_windows("player_hud");
            level_populate();
            Entity* player;
            player = player_create();

            gf3d_model_set_light(gfc_vector3d(0.3f, -0.5f, 0.8f),  // direction
                                 0.45f,                            // brightness
                                 gfc_vector3d(1.0f, 0.95f, 0.85f), // color
                                 0.5f);

            *gs = 2;
            break;

        // quit
        case 8:
            toggle_windows("editor_hub");
            toggle_windows("main_menu");
            editor_close();
            entity_manager_close();
            entity_manager_init(100);
            SDL_SetRelativeMouseMode(SDL_FALSE);

            *gs = 1;

            break;
        case 4:
            // left means right and right means left
            // i messed up
            level_next();
            break;

        case 5:
            level_prev();
            break;

        case 9:
            toggle_windows("eh_submit");
            break;

        case 10:
            editor_save();
            break;
        case 11:
            editor_next_object();
            break;
        case 12:
            editor_prev_object();
            break;
        case 14:
            editor_instance_object(editor_get_spawn_point());
            break;

        case 15:
            level_next();
            break;

        case 16:
            level_prev();
            break;

        case 17:
            toggle_windows("level_select_edit");
            toggle_windows("main_menu");
            break;

        case 18: {
            toggle_windows("level_select_edit");
            editor_hook_level(level_get_current(), 0);
            editor_define_objects();
            editor_build_exisiting_scene(level_get_current());
            Entity* editor;
            editor = editor_create();
            toggle_windows("editor_hub");
            *gs = 3;

            break;
        }
        case 19: {
            toggle_windows("level_select_edit");
            editor_hook_level("", 1);
            editor_define_objects();

            Entity* editor;
            editor = editor_create();
            toggle_windows("editor_hub");

            *gs = 3;

            break;
        }
        case 20:
            toggle_windows("ph_pause");
            SDL_SetRelativeMouseMode(SDL_FALSE);
            *gs = 1;
            break;
        case 21:
            toggle_windows("ph_pause");
            entity_manager_close();
            entity_manager_init(1000);
            level_setup();
            level_select("base");
            toggle_windows("main_menu");

            break;
        case 22:
            toggle_windows("ph_pause");
            SDL_SetRelativeMouseMode(SDL_TRUE);
            *gs = 2;
            break;
    }
}

void update_windows(GFC_Vector2D mouse_pos, int mousestate) {
    int i, j;

    GFC_Circle click_loc = gfc_circle(mouse_pos.x, mouse_pos.y, 10.0f);

    if (mousestate &= 1) {
        typingarea = NULL;
        istyping = 0;
    }

    for (i = 0; i < win_count; i++) {
        if (!(ui[i]->active))
            continue;
        W_Window* win = (W_Window*)ui[i]->data;

        for (j = 0; j < win->obj_count; j++) {
            if (!win->objs[j])
                continue;
            if (!win->objs[j]->active)
                continue;

            switch (win->objs[j]->type) {
                case EL_BUTTON: {
                    W_Button* butt = (W_Button*)win->objs[j]->data;

                    GFC_Vector2D position = gfc_vector2d(0, 0);
                    position.x = win->position.x + butt->pos.x;
                    position.y = win->position.y + butt->pos.y;
                    GFC_Rect box = gfc_rect(position.x, position.y, butt->dim.x, butt->dim.y);
                    if (mousestate & 1) {
                        if (gfc_circle_rect_overlap(click_loc, box)) {
                            event_activate(butt->eventId);
                            mousestate = 0;
                        }
                    }

                    if (butt->sprite) {
                        gf2d_sprite_draw(
                            butt->sprite, position, &butt->size, NULL, NULL, NULL, &base, NULL, 0);
                    }

                    break;
                }

                case EL_LABEL: {
                    W_Label* la = (W_Label*)win->objs[j]->data;

                    // show text at font size at location in regards to size
                    GFC_Vector2D position = gfc_vector2d(0, 0);
                    position.x = win->position.x + la->pos.x;
                    position.y = win->position.y + la->pos.y;

                    // background
                    if (la->sprite) {
                        gf2d_sprite_draw(
                            la->sprite, position, &la->size, NULL, NULL, NULL, &base, NULL, 0);
                    }

                    // display text
                    // fix font
                    if (la->text)
                        gf2d_font_draw_line_tag(la->text, la->f_size, la->color, position);
                    break;
                }

                case EL_TEXTAREA: {
                    W_TextArea* ta = (W_TextArea*)win->objs[j]->data;

                    GFC_Vector2D position = gfc_vector2d(0, 0);
                    position.x = win->position.x + ta->pos.x;
                    position.y = win->position.y + ta->pos.y;
                    GFC_Rect box = gfc_rect(position.x, position.y, ta->dim.x, ta->dim.y);

                    if (ta->sprite) {
                        gf2d_sprite_draw(
                            ta->sprite, position, &ta->size, NULL, NULL, NULL, &base, NULL, 0);
                    }

                    // display text

                    if (mousestate & 1) {
                        if (gfc_circle_rect_overlap(click_loc, box)) {
                            typingarea = ta;
                            istyping = 1;
                        }
                    }

                    if (strlen(ta->text) > 0) {
                        gf2d_font_draw_line_tag(ta->text, ta->f_size, base, position);
                    } else {
                        gf2d_font_draw_line_tag(ta->placeholder, ta->f_size, base, position);
                    }

                    break;
                }

                case EL_CONTAINER: {
                    update_container(win->objs[j], &click_loc, mousestate);
                    break;
                }
                case EL_IMAGE: {
                    W_Image* img = (W_Image*)win->objs[j]->data;

                    // show text at font size at location in regards to size
                    GFC_Vector2D position = gfc_vector2d(0, 0);
                    position.x = win->position.x + img->pos.x;
                    position.y = win->position.y + img->pos.y;

                    // background
                    if (img->sprite) {
                        gf2d_sprite_draw(
                            img->sprite, position, &img->size, NULL, NULL, NULL, &base, NULL, 0);
                    }
                    break;
                }
            }
        }
    }
}

W_Element* create_image(SJson* j, W_Element* parent) {
    SJson* value;
    char gamesprite[50] = "";
    int framewidth, frameheight;
    W_Image* img = (W_Image*)malloc(sizeof(W_Image));
    W_Element* ele = (W_Element*)malloc(sizeof(W_Element));
    ele->data = (W_Image*)img;
    ele->parent = parent;

    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &img->size.x);
    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &img->size.y);

    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &img->pos.x);
    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &img->pos.y);

    strcpy(gamesprite, sj_object_get_string(j, "sprite"));
    sj_object_get_uint8(j, "type", &ele->type);
    sj_object_get_int(j, "sprite_h", &frameheight);
    sj_object_get_int(j, "sprite_w", &framewidth);
    sj_object_get_uint8(j, "active", &ele->active);

    img->dim.x = framewidth;
    img->dim.y = frameheight;

    img->sprite = gf2d_sprite_load(gamesprite, framewidth, frameheight, 0);

    return ele;
}

W_Element* create_button(SJson* j, W_Element* parent) {
    SJson* value;
    char gamesprite[50] = "";
    int framewidth, frameheight;
    W_Button* butt /* ha */ = (W_Button*)malloc(sizeof(W_Button));
    W_Element* ele = (W_Element*)malloc(sizeof(W_Element));
    ele->data = (W_Button*)butt;
    ele->parent = parent;

    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &butt->size.x);
    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &butt->size.y);

    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &butt->pos.x);
    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &butt->pos.y);

    strcpy(gamesprite, sj_object_get_string(j, "sprite"));
    sj_object_get_uint8(j, "active", &ele->active);
    sj_object_get_uint8(j, "type", &ele->type);
    sj_object_get_uint8(j, "eventid", &butt->eventId);
    sj_object_get_int(j, "sprite_h", &frameheight);
    sj_object_get_int(j, "sprite_w", &framewidth);

    butt->dim.x = framewidth;
    butt->dim.y = frameheight;

    butt->sprite = gf2d_sprite_load(gamesprite, framewidth, frameheight, 0);

    return ele;
}

W_Element* create_textarea(SJson* j, W_Element* parent) {
    SJson* value;
    char gamesprite[50] = "";
    int framewidth, frameheight;
    W_TextArea* ta /* ha */ = (W_TextArea*)malloc(sizeof(W_TextArea));
    W_Element* ele = (W_Element*)malloc(sizeof(W_Element));
    memset(ta->text, 0, 255);
    memset(ta->placeholder, 0, 255);
    ta->placeholder[0] = '\0';
    ta->text[0] = '\0';
    ele->data = (W_TextArea*)ta;
    ele->parent = parent;

    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &ta->size.x);
    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &ta->size.y);

    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &ta->pos.x);
    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &ta->pos.y);

    strcpy(gamesprite, sj_object_get_string(j, "sprite"));
    strcat(ta->placeholder, sj_object_get_string(j, "placeholder"));
    sj_object_get_uint8(j, "fontsize", &ta->f_size);
    sj_object_get_uint8(j, "type", &ele->type);
    sj_object_get_uint8(j, "id", &ta->id);
    sj_object_get_int(j, "sprite_h", &frameheight);
    sj_object_get_int(j, "sprite_w", &framewidth);
    sj_object_get_uint8(j, "active", &ele->active);

    ta->dim.x = framewidth;
    ta->dim.y = frameheight;

    ta->sprite = gf2d_sprite_load(gamesprite, framewidth, frameheight, 0);

    return ele;
}

void toggle_windows(char* w) {
    W_Element* win = (gfc_hashmap_get(hash, w));

    if (!win)
        return;

    if (win->active) {
        win->active = 0;
    } else {
        win->active = 1;
    }
}

W_Element* create_label(SJson* j, W_Element* parent) {
    SJson* value;
    char gamesprite[50] = "";
    int framewidth, frameheight;
    W_Label* la /* ha */ = gfc_allocate_array(sizeof(W_Label), 1);
    W_Element* ele = gfc_allocate_array(sizeof(W_Element), 1);

    memset(la->name, 0, 255);
    la->name[0] = '\0';

    ele->data = (W_Label*)la;
    ele->parent = parent;

    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &la->size.x);
    value = sj_object_get_value(j, "size");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &la->size.y);

    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 0);
    sj_get_float_value(value, &la->pos.x);
    value = sj_object_get_value(j, "position");
    value = sj_array_get_nth(value, 1);
    sj_get_float_value(value, &la->pos.y);

    strcat(la->name, sj_object_get_string(j, "name"));

    if (strlen(la->name) == 0) {
        free(la);
        free(ele);
        return NULL;
    }

    gfc_hashmap_insert(label_hash, la->name, la);

    strcpy(gamesprite, sj_object_get_string(j, "sprite"));

    sj_object_get_uint8(j, "fontsize", &la->f_size);

    uint8_t color = 0; // white default

    sj_object_get_uint8(j, "b/w", &color);

    if (color == 1) {
        la->color = GFC_COLOR_BLACK;
    } else {
        la->color = GFC_COLOR_WHITE;
    }

    sj_object_get_uint8(j, "type", &ele->type);
    sj_object_get_int(j, "sprite_h", &frameheight);
    sj_object_get_int(j, "sprite_w", &framewidth);
    sj_object_get_uint8(j, "active", &ele->active);

    la->dim.x = framewidth;
    la->dim.y = frameheight;

    la->sprite = gf2d_sprite_load(gamesprite, framewidth, frameheight, 0);

    return ele;
}

void free_window(W_Element* w) {
    int j;

    if (!w)
        return;

    W_Window* win = (W_Window*)w->data;

    if (!win)
        return;

    for (j = 0; j < win->obj_count; j++) {
        if (!win->objs[j])
            continue;

        switch (win->objs[j]->type) {
            case 1: {
                W_Button* butt = (W_Button*)win->objs[j]->data;
                if (butt->sprite)
                    gf2d_sprite_free(butt->sprite);
                free(win->objs[j]->data);
                free(win->objs[j]);
                break;
            }
            case EL_LABEL: {
                W_Label* la = (W_Label*)win->objs[j]->data;
                if (la->sprite)
                    gf2d_sprite_free(la->sprite);
                free(win->objs[j]->data);
                free(win->objs[j]);
                break;
            }
            case EL_TEXTAREA: {
                W_TextArea* ta = (W_TextArea*)win->objs[j]->data;
                if (ta->sprite)
                    gf2d_sprite_free(ta->sprite);
                free(win->objs[j]->data);
                free(win->objs[j]);
                break;
            }
            case EL_CONTAINER:
                free_window(win->objs[j]);
                break;
            case EL_IMAGE: {
                W_Image* img = (W_Image*)win->objs[j]->data;
                if (img->sprite)
                    gf2d_sprite_free(img->sprite);
                free(win->objs[j]->data);
                free(win->objs[j]);
                break;
            }
            default:
                break;
        }
    }

    free(win->objs);
    free(win);
    free(w);
}

void hook_label(char* label_name, char* text) {
    if (!label_name || !text)
        return;
    if (strlen(label_name) == 0)
        return;

    W_Label* la = gfc_hashmap_get(label_hash, label_name);

    la->text = text;
    slog("Hooked label the current output is %s", la->text);
}

void color_label(char* label_name, GFC_Color color) {
    if (!label_name)
        return;
    if (strlen(label_name) == 0)
        return;

    W_Label* la = gfc_hashmap_get(label_hash, label_name);

    la->color = color;
}

void clean_ui() {
    int i;

    for (i = 0; i < win_count; i++) {
        free_window(ui[i]);
    }
    // free everything after game ends
    gfc_hashmap_free(hash);
    gfc_hashmap_free(label_hash);
    free(ui);
}
