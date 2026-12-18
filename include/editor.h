#ifndef __EDITOR_H__
#define __EDITOR_H__

#include "gfc_vector.h"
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

void editor_instance_object(GFC_Vector3D pos);

void editor_next_object();

void editor_prev_object();

void editor_draw_all();

void editor_spawn_static(GFC_Vector3D pos);

void editor_spawn_entity(GFC_Vector3D pos);

int array_replace_nth(SJson* array, int n, SJson* value);

void editor_set_position(GFC_Vector3D pos);

void editor_set_rotation(GFC_Vector3D rot);

void editor_set_scale(GFC_Vector3D scale);

GFC_Vector3D editor_get_position();

GFC_Vector3D editor_get_rotation();

GFC_Vector3D editor_get_scale();

void editor_set_temp();

void editor_cancel_transform();

#endif
