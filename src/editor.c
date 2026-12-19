#include "gf3d_mesh.h"
#include "gfc_types.h"
#include "gfc_vector.h"
#include "simple_logger.h"
#include "simple_json.h"
#include "gfc_hashmap.h"
#include <string.h>
#include <wchar.h>
#include "editor.h"

#define MAX_INSTANCES 1000

typedef struct {
    uint8_t is_new; // 0 prexisting, 1 new

    // reference to labels
    char levelname[255];
    char* music;
    float* bounds[6];

    InstancedObject* object_list;
    uint32_t object_count;

    void* selected;
    uint8_t type_s; // 0 NULL 1 - Static 2 - Entity
    char* selected_name;
    char buffer[9][10]; // this is for the information

    EntityRegistry* entity_cache;
    StaticModel* static_cache;

    GFC_HashMap* static_hash;
    GFC_HashMap* entity_hash;

    uint32_t static_cache_count;
    uint32_t entity_cache_count;
    uint32_t spawnable_id; // number of statics - number of entities
    uint32_t new_object_id;
    char* spawnable_name;
    uint8_t s_type;

    GFC_Vector3D last_value[3];

} LevelEditor;

LevelEditor editor_manager = {0};

void editor_update_buffer() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        snprintf(editor_manager.buffer[0],
                 sizeof(editor_manager.buffer[0]),
                 "%.2f",
                 static_object->pos.x);
        snprintf(editor_manager.buffer[1],
                 sizeof(editor_manager.buffer[1]),
                 "%.2f",
                 static_object->pos.y);
        snprintf(editor_manager.buffer[2],
                 sizeof(editor_manager.buffer[2]),
                 "%.2f",
                 static_object->pos.z);
        snprintf(editor_manager.buffer[3],
                 sizeof(editor_manager.buffer[3]),
                 "%.2f",
                 static_object->rot.x);
        snprintf(editor_manager.buffer[4],
                 sizeof(editor_manager.buffer[4]),
                 "%.2f",
                 static_object->rot.y);
        snprintf(editor_manager.buffer[5],
                 sizeof(editor_manager.buffer[5]),
                 "%.2f",
                 static_object->rot.z);
        snprintf(editor_manager.buffer[6],
                 sizeof(editor_manager.buffer[6]),
                 "%.2f",
                 static_object->scale.x);
        snprintf(editor_manager.buffer[7],
                 sizeof(editor_manager.buffer[7]),
                 "%.2f",
                 static_object->scale.x);
        snprintf(editor_manager.buffer[8],
                 sizeof(editor_manager.buffer[8]),
                 "%.2f",
                 static_object->scale.x);
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        snprintf(editor_manager.buffer[0],
                 sizeof(editor_manager.buffer[0]),
                 "%.2f",
                 entity_object->pos.x);
        snprintf(editor_manager.buffer[1],
                 sizeof(editor_manager.buffer[1]),
                 "%.2f",
                 entity_object->pos.y);
        snprintf(editor_manager.buffer[2],
                 sizeof(editor_manager.buffer[2]),
                 "%.2f",
                 entity_object->pos.z);
        snprintf(editor_manager.buffer[3],
                 sizeof(editor_manager.buffer[3]),
                 "%.2f",
                 entity_object->rot.x);
        snprintf(editor_manager.buffer[4],
                 sizeof(editor_manager.buffer[4]),
                 "%.2f",
                 entity_object->rot.y);
        snprintf(editor_manager.buffer[5],
                 sizeof(editor_manager.buffer[5]),
                 "%.2f",
                 entity_object->rot.z);
        snprintf(editor_manager.buffer[6],
                 sizeof(editor_manager.buffer[6]),
                 "%.2f",
                 entity_object->scale.x);
        snprintf(editor_manager.buffer[7],
                 sizeof(editor_manager.buffer[7]),
                 "%.2f",
                 entity_object->scale.x);
        snprintf(editor_manager.buffer[8],
                 sizeof(editor_manager.buffer[8]),
                 "%.2f",
                 entity_object->scale.x);
    }
}

void editor_hook_level(const char* name, uint8_t is_new) {
    static float new_bounds[6] = {1000, 1000, 1000, 2000, 2000, 2000}; // x,y,z, w,d,h
    static char new_music[255] = "";
    int i;

    editor_manager.levelname[0] = '\0';
    if (name && name[0])
        strncpy(editor_manager.levelname, name, sizeof(editor_manager.levelname) - 1);

    editor_manager.is_new = is_new;

    if (!is_new) {
        Level* level = level_export(name);
        if (!level) {
            slog("editor: level '%s' not found", name);
            return;
        }

        editor_manager.bounds[0] = &level->bounds.x;
        editor_manager.bounds[1] = &level->bounds.y;
        editor_manager.bounds[2] = &level->bounds.z;
        editor_manager.bounds[3] = &level->bounds.w;
        editor_manager.bounds[4] = &level->bounds.d;
        editor_manager.bounds[5] = &level->bounds.h;
        editor_manager.music = level->music;
    } else {
        for (i = 0; i < 6; i++)
            editor_manager.bounds[i] = &new_bounds[i];
        editor_manager.music = new_music;
    }
}

void editor_define_objects() {
    SJson *root, *subvalue, *object;
    uint32_t i, n;
    const char *name, *path;

    for (i = 0; i < editor_manager.static_cache_count; i++)
        if (editor_manager.static_cache[i].model)
            model_free(editor_manager.static_cache[i].model);
    for (i = 0; i < editor_manager.entity_cache_count; i++)
        if (editor_manager.entity_cache[i].model)
            model_free(editor_manager.entity_cache[i].model);

    free(editor_manager.static_cache);
    free(editor_manager.entity_cache);

    editor_manager.static_cache = NULL;
    editor_manager.entity_cache = NULL;
    editor_manager.static_cache_count = 0;
    editor_manager.entity_cache_count = 0;

    // statics
    root = sj_load("def/.statics");
    if (root) {
        subvalue = sj_object_get_value(root, "statics");
        n = sj_array_get_count(subvalue);
        if (n > 0) {
            editor_manager.static_cache = gfc_allocate_array(sizeof(StaticModel), n);
            for (i = 0; i < n; i++) {
                object = sj_array_get_nth(subvalue, i);
                name = sj_object_get_string(object, "name");
                path = sj_object_get_string(object, "model");
                if (!name || !name[0] || !path || !path[0]) {
                    slog("static def %d incomplete, skipped", i);
                    continue;
                }
                StaticModel* statics =
                    &editor_manager.static_cache[editor_manager.static_cache_count++];
                strncpy(statics->name, name, sizeof(statics->name) - 1);
                strncpy(statics->modelpath, path, sizeof(statics->modelpath) - 1);
                sj_object_get_uint8(object, "deformable", &statics->deformable);
                statics->model = model_load(statics->modelpath);
                statics->color = GFC_COLOR_WHITE;
            }
        }
        sj_free(root);
    }

    // entities
    root = sj_load("def/.entities");
    if (root) {
        subvalue = sj_object_get_value(root, "entities");
        n = sj_array_get_count(subvalue);
        if (n > 0) {
            editor_manager.entity_cache = gfc_allocate_array(sizeof(EntityRegistry), n);
            for (i = 0; i < n; i++) {
                object = sj_array_get_nth(subvalue, i);
                name = sj_object_get_string(object, "name");
                path = sj_object_get_string(object, "model");
                if (!name || !name[0] || !path || !path[0]) {
                    slog("entity def %d incomplete, skipped", i);
                    continue;
                }
                EntityRegistry* ent =
                    &editor_manager.entity_cache[editor_manager.entity_cache_count++];
                strncpy(ent->name, name, sizeof(ent->name) - 1);
                strncpy(ent->modelpath, path, sizeof(ent->modelpath) - 1);
                sj_object_get_uint8(object, "type", &ent->type);
                ent->model = model_load(ent->modelpath);
                ent->color = GFC_COLOR_WHITE;
            }
        }
        sj_free(root);
    }

    editor_manager.new_object_id = 0;
    editor_manager.spawnable_id = 0;

    editor_manager.spawnable_name = NULL;

    if (editor_manager.static_cache_count > 0)
        editor_manager.spawnable_name = editor_manager.static_cache[0].name;
    else if (editor_manager.entity_cache_count > 0)
        editor_manager.spawnable_name = editor_manager.entity_cache[0].name;
    else
        slog("no spawnable objects");
}

void editor_build_exisiting_scene(const char* name) {
    uint32_t i, j;
    Level* level;

    free(editor_manager.object_list);
    editor_manager.object_list = gfc_allocate_array(sizeof(InstancedObject), MAX_INSTANCES);
    editor_manager.object_count = 0;
    editor_manager.selected = NULL;
    editor_manager.type_s = 0;

    if (!name || !name[0])
        return; // new level

    level = level_export(name);
    if (!level) {
        slog("no level to edit");
        return;
    }

    for (i = 0; i < level->static_count && editor_manager.object_count < MAX_INSTANCES; i++) {
        InstancedObject* static_object = &editor_manager.object_list[editor_manager.object_count++];
        static_object->object = &level->static_list[i];
        static_object->type = 1;
    }

    for (i = 0; i < level->entity_count && editor_manager.object_count < MAX_INSTANCES; i++) {
        EntityRegistry* entity = &level->entity_registry[i];
        InstancedObject* entity_object = &editor_manager.object_list[editor_manager.object_count++];

        // go to def for models
        entity->model = NULL;
        if (!entity->model) {
            for (j = 0; j < editor_manager.entity_cache_count; j++) {
                if (editor_manager.entity_cache[j].type == entity->type) {
                    entity->model = model_load(editor_manager.entity_cache[j].modelpath);
                    entity->color = GFC_COLOR_WHITE;
                    break;
                }
            }
        }
        entity_object->object = entity;
        entity_object->type = 2;
    }
}

void editor_next_object() {
    if (editor_manager.spawnable_id <=
        (editor_manager.static_cache_count + editor_manager.entity_cache_count - 1)) {
        editor_manager.spawnable_id = 0;
    } else {
        editor_manager.spawnable_id++;
    }
    if (editor_manager.spawnable_id <= (editor_manager.static_cache_count - 1)) {
        editor_manager.spawnable_name =
            editor_manager.static_cache[editor_manager.spawnable_id].name;
        return;
    }
    editor_manager.spawnable_name = editor_manager.entity_cache[editor_manager.spawnable_id].name;
}

void editor_prev_object() {
    if (editor_manager.spawnable_id == 0) {
        editor_manager.spawnable_id =
            editor_manager.static_cache_count + editor_manager.entity_cache_count - 1;
    } else {
        editor_manager.spawnable_id--;
    }
    if (editor_manager.spawnable_id <= (editor_manager.static_cache_count - 1)) {
        editor_manager.spawnable_name =
            editor_manager.static_cache[editor_manager.spawnable_id].name;
        return;
    }
    editor_manager.spawnable_name = editor_manager.entity_cache[editor_manager.spawnable_id].name;
}

void editor_instance_object(GFC_Vector3D pos) {
    if (editor_manager.spawnable_id <= (editor_manager.static_cache_count - 1)) {
        editor_spawn_static(pos);
    } else {
        editor_spawn_entity(pos);
    }
}

void editor_draw_all() {
    uint32_t i;
    if (!editor_manager.object_list)
        return;

    for (i = 0; i < editor_manager.object_count; i++) {
        InstancedObject* inst = &editor_manager.object_list[i];
        if (!inst->object || inst->type == 0)
            continue;

        if (inst->type == 1) {
            StaticModel* static_object = (StaticModel*)inst->object;
            if (!static_object->model)
                continue;
            gfc_matrix4_from_vectors(
                static_object->mat, static_object->pos, static_object->rot, static_object->scale);
            gf3d_model_queue_render(static_object->model, static_object->mat, static_object->color);
        } else if (inst->type == 2) {
            EntityRegistry* entity_object = (EntityRegistry*)inst->object;
            if (!entity_object->model)
                continue;
            gfc_matrix4_from_vectors(
                entity_object->mat, entity_object->pos, entity_object->rot, entity_object->scale);
            gf3d_model_queue_render(entity_object->model, entity_object->mat, entity_object->color);
        }
    }
}

void editor_spawn_static(GFC_Vector3D pos) {
    int i;
    for (i = 0; editor_manager.object_count; i++) {
        if (editor_manager.object_list[i].type != 0)
            continue;

        StaticModel *static_object, *static_instance;
        static_object = (StaticModel*)&editor_manager.static_cache[editor_manager.spawnable_id];
        static_instance = (StaticModel*)editor_manager.object_list[i].object;
        static_instance->model = static_object->model;

        snprintf(static_instance->name,
                 sizeof(static_instance->name),
                 "%s%d",
                 static_object->name,
                 editor_manager.new_object_id);
        gfc_vector2d_copy(static_instance->pos, pos);
        static_instance->pos = pos;
        static_instance->rot = gfc_vector3d(0, 0, 0);
        static_instance->scale = gfc_vector3d(1, 1, 1);
        editor_manager.new_object_id++;
        return;
    }
}

void editor_spawn_entity(GFC_Vector3D pos) {
    int i;
    for (i = 0; editor_manager.object_count; i++) {
        if (editor_manager.object_list[i].type != 0)
            continue;
        uint32_t entityid = editor_manager.spawnable_id - editor_manager.static_cache_count + 1;
        EntityRegistry *entity_object, *entity_instance;
        entity_object = &editor_manager.entity_cache[entityid];
        entity_instance = (EntityRegistry*)editor_manager.object_list[i].object;
        entity_instance->model = model_load(entity_object->modelpath);

        snprintf(entity_instance->name,
                 sizeof(entity_instance->name),
                 "%s%d",
                 entity_object->name,
                 editor_manager.new_object_id);
        entity_instance->pos = pos;
        entity_instance->rot = gfc_vector3d(0, 0, 0);
        entity_instance->scale = gfc_vector3d(1, 1, 1);
        editor_manager.new_object_id++;

        return;
    }
}

SJson* editor_vec3_json(GFC_Vector3D vec) {
    SJson* arr = sj_array_new();
    sj_array_append(arr, sj_new_float(vec.x));
    sj_array_append(arr, sj_new_float(vec.y));
    sj_array_append(arr, sj_new_float(vec.z));
    return arr;
}

float editor_bound(int i) {
    if (editor_manager.bounds[i]) {
        return *editor_manager.bounds[i];
    } else {
        return 0.0f;
    }
}

SJson* editor_static_json(StaticModel* statics) {
    SJson* json = sj_object_new();
    sj_object_insert(json, "name", sj_new_str(statics->name));
    sj_object_insert(json, "model", sj_new_str(statics->modelpath));
    sj_object_insert(json, "deformable", sj_new_uint8(statics->deformable));
    sj_object_insert(json, "collisiontype", sj_new_uint8(statics->collision_type));
    sj_object_insert(json, "collisionmask", sj_new_uint32(statics->collision_mask));
    sj_object_insert(json, "position", editor_vec3_json(statics->pos));
    sj_object_insert(json, "rotation", editor_vec3_json(statics->rot));
    sj_object_insert(json, "scale", editor_vec3_json(statics->scale));
    return json;
}

SJson* editor_entity_json(EntityRegistry* ent) {
    SJson* json = sj_object_new();

    sj_object_insert(json, "type", sj_new_uint8(ent->type));
    sj_object_insert(json, "position", editor_vec3_json(ent->pos));
    sj_object_insert(json, "rotation", editor_vec3_json(ent->rot));
    sj_object_insert(json, "scale", editor_vec3_json(ent->scale));
    return json;
}

int array_replace_nth(SJson* array, int n, SJson* value) {
    if (!sj_is_array(array) || !value)
        return 0;
    if (n < 0 || n >= sj_array_get_count(array))
        return 0;
    sj_array_delete_nth(array, n);
    array->v.array = sj_list_insert(array->v.array, value, n);
    return 1;
}

SJson* editor_build_level_json() {
    SJson *level, *statics, *entities, *bounds, *dim, *size;
    uint32_t i;

    level = sj_object_new();
    statics = sj_array_new();
    entities = sj_array_new();

    for (i = 0; i < editor_manager.object_count; i++) {
        InstancedObject* inst = &editor_manager.object_list[i];
        if (!inst->object)
            continue;

        if (inst->type == 1)
            sj_array_append(statics, editor_static_json((StaticModel*)inst->object));
        else if (inst->type == 2)
            sj_array_append(entities, editor_entity_json((EntityRegistry*)inst->object));
    }

    dim = sj_array_new();
    size = sj_array_new();
    for (i = 0; i < 3; i++) {
        sj_array_append(dim, sj_new_float(editor_bound(i)));
        sj_array_append(size, sj_new_float(editor_bound(i + 3)));
    }

    bounds = sj_object_new();
    sj_object_insert(bounds, "dim", dim);
    sj_object_insert(bounds, "size", size);

    sj_object_insert(level, "name", sj_new_str(editor_manager.levelname));
    sj_object_insert(level, "sky", sj_new_str("")); // i wont implement a sky :/ before its due
    sj_object_insert(level, "music", sj_new_str(editor_manager.music ? editor_manager.music : ""));
    sj_object_insert(level, "statics", statics);
    sj_object_insert(level, "entities", entities);
    sj_object_insert(level, "bounds", bounds);

    return level;
}

void editor_save() {
    int i, count, found = -1;

    SJson *root, *levels, *item, *level;
    const char* name;

    name = editor_manager.levelname;
    if (!name || name[0] == '\0') {
        slog("editor_save: level has no name");
        return;
    }

    root = sj_load("def/.levels");
    if (!root) {
        slog("editor: bad load level def");
        return;
    }

    levels = sj_object_get_value(root, "levels");

    if (!sj_is_array(levels)) {
        slog("broken level def");
        sj_free(root);
        return;
    }

    count = sj_array_get_count(levels);
    for (i = 0; i < count; i++) {
        const char* n;
        item = sj_array_get_nth(levels, i);
        n = sj_object_get_string(item, "name");
        if (n && strcmp(n, name) == 0) {
            found = i;
            break;
        }
    }

    if (found >= 0 && editor_manager.is_new) {
        slog("a level named '%s' already exists", name);
        sj_free(root);
        return;
    }

    level = editor_build_level_json();

    if (found >= 0) {
        if (!array_replace_nth(levels, found, level)) {
            slog("failed to replace level");
            sj_free(level);
            sj_free(root);
            return;
        }
    } else {
        sj_array_append(levels, level);
    }

    sj_save(root, "def/.levels");
    sj_free(root);

    editor_manager.is_new = 0;
    slog("saved level '%s'", name);
}

void editor_delete_object() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;

        model_free(static_object->model);
        memset(static_object, 0, sizeof(StaticModel));
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;

        model_free(entity_object->model);
        memset(entity_object, 0, sizeof(EntityRegistry));
    }
}

void editor_close() {
    int i;
    for (i = 0; i < editor_manager.object_count; i++) {
        if (!editor_manager.object_list)

            if (editor_manager.object_list[i].type == 0)
                continue;

        if (editor_manager.object_list[i].type == 1) {
            StaticModel* static_instance;
            static_instance = (StaticModel*)editor_manager.object_list[i].object;
            if (!static_instance)
                continue;

            if (static_instance->model)
                model_free(static_instance->model);
            memset(static_instance, 0, sizeof(StaticModel));
            continue;
        }

        if (editor_manager.object_list[i].type == 2) {
            EntityRegistry* entity_instance;
            entity_instance = (EntityRegistry*)editor_manager.object_list[i].object;
            if (!entity_instance)
                continue;
            if (entity_instance->model)
                model_free(entity_instance->model);
            memset(entity_instance, 0, sizeof(EntityRegistry));
            continue;
        }
    }
    // free everything and go back to main menu after this
    gfc_hashmap_free(editor_manager.static_hash);
    gfc_hashmap_free(editor_manager.entity_hash);
    free(editor_manager.static_cache);
    free(editor_manager.entity_cache);
    free(editor_manager.object_list);
    memset(&editor_manager, 0, sizeof(LevelEditor));
}

void editor_select_object() {
    // get line trace
    //
    // select object
    //
    // set temp
}

void editor_set_temp() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        editor_manager.last_value[0] = static_object->pos;
        editor_manager.last_value[1] = static_object->rot;
        editor_manager.last_value[2] = static_object->scale;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        editor_manager.last_value[0] = entity_object->pos;
        editor_manager.last_value[1] = entity_object->rot;
        editor_manager.last_value[2] = entity_object->scale;
    }
}

void editor_set_position(GFC_Vector3D pos) {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        static_object->pos = pos;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        entity_object->pos = pos;
    }
}

void editor_set_rotation(GFC_Vector3D rot) {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        static_object->rot = rot;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        entity_object->rot = rot;
    }
}

void editor_set_scale(GFC_Vector3D scale) {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        static_object->scale = scale;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        entity_object->scale = scale;
    }
}

void editor_cancel_transform() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        static_object->pos = editor_manager.last_value[0];
        static_object->rot = editor_manager.last_value[1];
        static_object->scale = editor_manager.last_value[2];
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        entity_object->pos = editor_manager.last_value[0];
        entity_object->rot = editor_manager.last_value[1];
        entity_object->scale = editor_manager.last_value[2];
    }
}

GFC_Vector3D editor_get_position() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        return static_object->pos;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        return entity_object->pos;
    }
    return gfc_vector3d(0, 0, 0);
}

GFC_Vector3D editor_get_rotation() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        return static_object->rot;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        return entity_object->rot;
    }
    return gfc_vector3d(0, 0, 0);
}

GFC_Vector3D editor_get_scale() {
    if (editor_manager.type_s == 1) {
        StaticModel* static_object;

        static_object = (StaticModel*)editor_manager.selected;
        return static_object->scale;
    }

    if (editor_manager.type_s == 2) {
        EntityRegistry* entity_object;

        entity_object = (EntityRegistry*)editor_manager.selected;
        return entity_object->scale;
    }
    return gfc_vector3d(0, 0, 0);
}
