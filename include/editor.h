#ifndef __EDITOR_H__
#define __EDITOR_H__

#include "gfc_vector.h"
#include "level.h"
#include "simple_json.h"
#include "simple_json_array.h"
#include "simple_json_list.h"

typedef struct {
    void* object;
    uint8_t type; // 0 - Empty, 1 - Static, 2 - Entity
    uint8_t owned;
} InstancedObject;
// pulls from list
//
void editor_hook_level(const char* name, uint8_t i);

void editor_define_objects();

void editor_build_exisiting_scene(const char* name);

void editor_next_object();

void editor_prev_object();

void editor_instance_object(GFC_Vector3D pos);
void editor_draw_all();

void editor_spawn_static(GFC_Vector3D pos);

void editor_spawn_entity(GFC_Vector3D pos);

SJson* editor_vec3_json(GFC_Vector3D vec);
float editor_bound(int i);

SJson* editor_static_json(StaticModel* statics);

SJson* editor_build_level_json();

void editor_save();

void editor_delete_object();

void editor_close();

int array_replace_nth(SJson* array, int n, SJson* value);

void editor_select_object();

void editor_set_temp();

void editor_set_position(GFC_Vector3D pos);

void editor_set_rotation(GFC_Vector3D rot);

void editor_set_scale(GFC_Vector3D scale);

void editor_cancel_transform();

GFC_Vector3D editor_get_position();

GFC_Vector3D editor_get_rotation();

GFC_Vector3D editor_get_scale();

GFC_Vector3D editor_get_spawn_point();

uint8_t editor_transform_update(int dx, int dy, GFC_Vector3D cam, float yaw, uint8_t locked);

#endif
