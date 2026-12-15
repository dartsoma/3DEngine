#ifndef __EDITOR_H__
#define __EDITOR_H__

#include "simple_json.h"
#include "simple_json_array.h"
#include "simple_json_list.h"

typedef struct {
    void* object;
    uint8_t type; // 0 - Empty, 1 - Static, 2 - Entity
} InstancedObject;
// pulls from list
//
void editor_build_exisiting_scene(const char* name);

void editor_define_objects();

void editor_set_scene();

void editor_instance_object();

void editor_next_object();

void editor_prev_object();

void editor_draw_entity();

void editor_draw_static();

void editor_spawn_static();

void editor_spawn_entity();

int array_replace_nth(SJson* array, int n, SJson* value);

#endif
