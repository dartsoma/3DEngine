#ifndef __UI_CORE_H__
#define __UI_CORE_H__
/**
 @note each window will have its own blueprint in json
 **/

#include "gfc_color.h"
#include "gfc_vector.h"
#include "gf2d_sprite.h"
#include "gfc_shape.h"
#include "gfc_hashmap.h"
#include "simple_json.h"
#include <stdint.h>

#define EL_NONE 0
#define EL_BUTTON 1
#define EL_LABEL 2
#define EL_TEXTAREA 3
#define EL_CONTAINER 4
#define EL_IMAGE 5

typedef struct Element {
    void* data;
    struct Element* parent;
    Uint8 type;
    Uint8 active;
    int zindex;
} W_Element;

typedef struct {
    GFC_Vector2D size;
    GFC_Vector2D position;
    char name[25];
    W_Element** objs;
    Sprite* sprite;
    Uint8 obj_count;
} W_Window;

typedef struct {
    GFC_Vector2D pos;
    GFC_Vector2D size;
    GFC_Vector2D dim;
    Sprite* sprite;
    Uint8 eventId;
} W_Button;

typedef struct {
    GFC_Vector2D pos;
    GFC_Vector2D size;
    GFC_Vector2D dim;
    GFC_Color color;
    Sprite* sprite;
    char* text;
    char name[255];
    Uint8 f_size;
} W_Label;

typedef struct {
    GFC_Vector2D pos;
    GFC_Vector2D size;
    GFC_Vector2D dim;
    Sprite* sprite;
} W_Image;

typedef struct {
    GFC_Vector2D pos;
    GFC_Vector2D size;
    GFC_Vector2D dim;
    Sprite* sprite;
    Uint8 id;
    char text[255];
    Uint8 f_size;
    char placeholder[255];
} W_TextArea;

void define_windows(uint8_t* gamestate);

void toggle_windows(char* w);

void update_container(W_Element* w, GFC_Circle* click_loc, int mousestate);

void update_windows(GFC_Vector2D mouse_pos, int mousestate);

void free_window(W_Element* w);

void update_text(float* debounce);

void update_labal(W_Label* l);

void submit_text(Uint8 id);

void event_activate(Uint8 id);

W_Element* get_window(const char* name);

W_Element* create_container(SJson* j, W_Element* parent);

W_Element* create_image(SJson* j, W_Element* parent);

W_Element* create_button(SJson* j, W_Element* parent);

W_Element* create_textarea(SJson* j, W_Element* parent);

W_Element* create_label(SJson* j, W_Element* parent);

void hook_label(char* label_name, char* text);

void color_label(char* label_name, GFC_Color color);

void clean_ui();

#endif
