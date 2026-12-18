#include "gf3d_mesh.h"
#include "gfc_types.h"
#include "gfc_vector.h"
#include "simple_logger.h"
#include "simple_json.h"
#include "gfc_hashmap.h"
#include "level.h"
#include <string.h>
#include "editor.h"

#define MAX_INSTANCES 1000

typedef struct {
    uint8_t new_or_append; // 0 new, 1 append
    char levelname[255];

    InstancedObject* object_list;
    uint32_t object_count;

    void* selected;
    uint8_t type_s; // 0 NULL 1 - Static 2 - Entity
    char* selected_name;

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

void editor_define_objects() {
    SJson *json, *sublevel;

    uint32_t i;
    json = sj_load("def/.models");

    if (!json)
        return;

    json = sj_object_get_value(json, "models");
    editor_manager.static_cache_count = sj_array_get_count(json);
    editor_manager.static_cache =
        gfc_allocate_array(sizeof(StaticModel), editor_manager.static_cache_count);

    for (i = 0; i < editor_manager.static_cache_count; i++) {
        sublevel = sj_array_get_nth(json, i);
        if (strlen(sj_object_get_string(sublevel, "name")) > 0) {
            strncpy(editor_manager.static_cache[i].name,
                    sj_object_get_string(sublevel, "name"),
                    sizeof(editor_manager.static_cache[i].name) - 1);
            editor_manager.static_cache[i].name[sizeof(editor_manager.static_cache[i].name) - 1] =
                '\0';
        } else {
            slog("static with no name, skipped!");
            continue;
        }

        if (strlen(sj_object_get_string(sublevel, "modelpath")) > 0) {
            strncpy(editor_manager.static_cache[i].modelpath,
                    sj_object_get_string(sublevel, "modelpath"),
                    sizeof(editor_manager.static_cache[i].modelpath) - 1);
            editor_manager.static_cache[i]
                .modelpath[sizeof(editor_manager.static_cache[i].modelpath) - 1] = '\0';
        } else {
            slog("static with no model, skipped!");
            continue;
        }
    }

    sj_free(json);

    json = sj_object_get_value(json, "models");
    editor_manager.entity_cache_count = sj_array_get_count(json);
    editor_manager.entity_cache =
        gfc_allocate_array(sizeof(EntityRegistry), editor_manager.entity_cache_count);

    for (i = 0; i < editor_manager.entity_cache_count; i++) {
        sublevel = sj_array_get_nth(json, i);
        if (strlen(sj_object_get_string(sublevel, "name")) > 0) {
            strncpy(editor_manager.entity_cache[i].name,
                    sj_object_get_string(sublevel, "name"),
                    sizeof(editor_manager.entity_cache[i].name) - 1);
            editor_manager.entity_cache[i].name[sizeof(editor_manager.entity_cache[i].name) - 1] =
                '\0';
        } else {
            slog("model with no name, skipped!");
            continue;
        }

        if (strlen(sj_object_get_string(sublevel, "modelpath")) > 0) {
            strncpy(editor_manager.entity_cache[i].modelpath,
                    sj_object_get_string(sublevel, "modelpath"),
                    sizeof(editor_manager.entity_cache[i].modelpath) - 1);
            editor_manager.entity_cache[i]
                .modelpath[sizeof(editor_manager.entity_cache[i].modelpath) - 1] = '\0';
        } else {
            slog("entity with no model, skipped!");
            continue;
        }
    }

    sj_free(json);

    editor_manager.new_object_id = 0;

    if (editor_manager.entity_cache_count + editor_manager.static_cache_count > 0) {
        editor_manager.spawnable_id = 0;

        if (editor_manager.static_cache_count == 0) {
            strcpy(editor_manager.spawnable_name, editor_manager.entity_cache[0].name);
            return;
        }

        strcpy(editor_manager.spawnable_name, editor_manager.static_cache[0].name);

    } else {
        slog("no spawnable objects");
        // exit
    }
}

void editor_build_exisiting_scene(const char* name) {
    int i;
    Level* level;
    level = level_export(name);

    if (!level) {
        // exit mode

        slog("no level to edit");
        return;
    }

    editor_manager.object_list = gfc_allocate_array(sizeof(InstancedObject), MAX_INSTANCES);

    for (i = 0; i < level->static_count; i++) {
        editor_manager.object_list[i].object = &level->static_list[i];
        editor_manager.object_list[i].type = 1;
        editor_manager.object_count++;
    }

    for (i = 0; i < level->entity_count; i++) {
        editor_manager.object_list[i + level->static_count].object = &level->entity_registry[i];
        editor_manager.object_list[i].type = 2;
        editor_manager.object_count++;
    }
}

void editor_set_scene() {}

void editor_next_object() {
    if (editor_manager.spawnable_id ==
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
    int i;

    for (i = 0; editor_manager.object_count; i++) {
        if (editor_manager.object_list[i].type == 0)
            continue;

        if (editor_manager.object_list[i].type == 1) {
            StaticModel* static_object;
            static_object = (StaticModel*)editor_manager.selected;

            gfc_matrix4_from_vectors(
                static_object->mat, static_object->pos, static_object->rot, static_object->scale);

            gf3d_model_queue_render(static_object->model, static_object->mat, static_object->color);
        }
        if (editor_manager.object_list[i].type == 2) {
            EntityRegistry* entity_object;
            entity_object = (EntityRegistry*)editor_manager.selected;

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
                 editor_manager.spawnable_id);
        gfc_vector2d_copy(static_instance->pos, pos);
        static_instance->pos = pos;
        static_instance->rot = gfc_vector3d(0, 0, 0);
        static_instance->scale = gfc_vector3d(1, 1, 1);
        editor_manager.spawnable_id++;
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
        entity_instance->model = entity_object->model;

        snprintf(entity_instance->name,
                 sizeof(entity_instance->name),
                 "%s%d",
                 entity_object->name,
                 editor_manager.spawnable_id);
        entity_instance->pos = pos;
        entity_instance->rot = gfc_vector3d(0, 0, 0);
        entity_instance->scale = gfc_vector3d(1, 1, 1);
        editor_manager.spawnable_id++;

        return;
    }
}

void editor_save() {
    // save to new json file or append to old one
    //
    int i;

    SJson* json;
    json = sj_load("./def/.levels");
    slog("saving level");
    if (!json) {
        slog("bad level def");
    }

    SJson *config, *new_level, *value, *objectjson;

    slog("loading level");

    config = sj_object_get_value(json, "levels");

    if (!config)
        return;

    new_level = sj_object_new();

    value = sj_new_str("New Level");

    sj_object_insert(new_level, "name", value);

    // value = sj_new_str(music.ogg);

    sj_object_insert(new_level, "music", value);

    // value = sj_new_int(base->width);

    sj_object_insert(new_level, "dim", value);

    value = sj_new_int(base->height);

    sj_object_insert(new_level, "size", value);

    propjson = sj_array_new();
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
    for (i = 0; editor_manager.object_count; i++) {
        if (editor_manager.object_list[i].type != 0)
            continue;

        if (editor_manager.object_list[i].type != 1) {
            StaticModel* static_instance;
            static_instance = (StaticModel*)editor_manager.object_list[i].object;

            model_free(static_instance->model);
            memset(static_instance, 0, sizeof(StaticModel));
            continue;
        }

        if (editor_manager.object_list[i].type != 2) {
            EntityRegistry* entity_instance;
            entity_instance = (EntityRegistry*)editor_manager.object_list[i].object;
            model_free(entity_instance->model);
            memset(entity_instance, 0, sizeof(EntityRegistry));
            continue;
        }
    }
    // free everything and go back to main menu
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

        static_object->scale = scale;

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
}
