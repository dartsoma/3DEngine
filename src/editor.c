#include "gf3d_mesh.h"
#include "gfc_types.h"
#include "simple_logger.h"
#include "simple_json.h"
#include "gfc_hashmap.h"
#include "level.h"
#include <string.h>
#include "editor.h"

#define MAX_INSTANCES 1000

typedef struct {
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
    char* spawnable_name;
    uint8_t s_type;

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

void editor_set_scene();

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

void editor_instance_object() {
    if (editor_manager.spawnable_id <= (editor_manager.static_cache_count - 1)) {
        editor_spawn_static();
    } else {
        editor_spawn_entity();
    }
}

void editor_draw_static() {}

void editor_spawn_static() {}

void editor_spawn_entity() {}

void editor_save() {}

void editor_close() {}

int array_replace_nth(SJson* array, int n, SJson* value) {
    if (!sj_is_array(array) || !value)
        return 0;
    if (n < 0 || n >= sj_array_get_count(array))
        return 0;
    sj_array_delete_nth(array, n);
    array->v.array = sj_list_insert(array->v.array, value, n);
    return 1;
}
