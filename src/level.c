

#include "level.h"
#include "ent_props.h"
#include "ent_enemies.h"
#include "entity_component.h"
#include "entity_core.h"
#include "gfc_color.h"
#include "gfc_hashmap.h"
#include "gfc_matrix.h"
#include "gfc_primitives.h"
#include "gfc_types.h"
#include "gfc_vector.h"
#include "model.h"
#include "simple_json.h"

#include "simple_logger.h"
#include "ui_core.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"

typedef struct {
    GFC_HashMap* level_hash;
    uint32_t level_count;
    Level* level_list;
    char current_level[255];
    uint32_t current_level_id;
} LevelManager;

LevelManager level_manager = {0};

// grab information from config to populate levels
uint8_t level_setup() {
    // for how many levels there are, populate the following levels

    uint32_t static_count, entity_count;
    SJson *json, *leveljson, *sublevel, *subvalue;
    StaticModel* static_model;
    EntityRegistry* entity_register;
    int i, j;

    json = sj_load("def/.levels");
    if (!json)
        return 1;

    json = sj_object_get_value(json, "levels");

    level_manager.current_level[0] = '\0';
    level_manager.level_count = sj_array_get_count(json);
    level_manager.level_hash = gfc_hashmap_new();
    level_manager.level_list = gfc_allocate_array(sizeof(Level), level_manager.level_count);

    for (i = 0; i < level_manager.level_count; i++) {
        leveljson = sj_array_get_nth(json, i);

        if (strlen(sj_object_get_string(leveljson, "name")) > 0) {
            strncpy(level_manager.level_list[i].name,
                    sj_object_get_string(leveljson, "name"),
                    sizeof(level_manager.level_list[i].name) - 1);
            level_manager.level_list[i].name[sizeof(level_manager.level_list[i].name) - 1] = '\0';
        } else {
            slog("level with no name. skipped!");
            continue;
        }

        if (strlen(sj_object_get_string(leveljson, "sky")) > 0) {
            strncpy(level_manager.level_list[i].sky,
                    sj_object_get_string(leveljson, "sky"),
                    sizeof(level_manager.level_list[i].sky) - 1);
            level_manager.level_list[i].sky[sizeof(level_manager.level_list[i].sky) - 1] = '\0';
        }

        if (strlen(sj_object_get_string(leveljson, "music")) > 0) {
            strncpy(level_manager.level_list[i].music,
                    sj_object_get_string(leveljson, "music"),
                    sizeof(level_manager.level_list[i].music) - 1);
            level_manager.level_list[i].music[sizeof(level_manager.level_list[i].music) - 1] = '\0';
        }

        sublevel = sj_object_get_value(leveljson, "statics");
        static_count = sj_array_get_count(sublevel);
        level_manager.level_list[i].static_hash = gfc_hashmap_new();
        if (static_count > 0) {
            level_manager.level_list[i].static_count = static_count;
            level_manager.level_list[i].static_list =
                gfc_allocate_array(sizeof(StaticModel), level_manager.level_list[i].static_count);

            for (j = 0; j < static_count; j++) {
                subvalue = sj_array_get_nth(sublevel, j);
                static_model = &level_manager.level_list[i].static_list[j];

                if (strlen(sj_object_get_string(subvalue, "name")) > 0) {
                    strncpy(static_model->name,
                            sj_object_get_string(subvalue, "name"),
                            sizeof(static_model->name) - 1);
                    static_model->name[sizeof(static_model->name) - 1] = '\0';
                    uint32_t* index = (uint32_t*)malloc(sizeof(uint32_t));
                    *index = j;
                    gfc_hashmap_insert(
                        level_manager.level_list[i].static_hash, static_model->name, index);
                }

                if (strlen(sj_object_get_string(subvalue, "model")) > 0) {
                    strncpy(static_model->modelpath,
                            sj_object_get_string(subvalue, "model"),
                            sizeof(static_model->modelpath) - 1);
                    static_model->modelpath[sizeof(static_model->modelpath) - 1] = '\0';
                    static_model->model = model_new();
                    static_model->model = model_load(static_model->modelpath);
                    static_model->color = GFC_COLOR_WHITE;
                }

                sj_object_get_uint8(subvalue, "deformable", &static_model->deformable);
                sj_object_get_uint8(subvalue, "collisiontype", &static_model->collision_type);
                sj_object_get_uint32(subvalue, "collisionmask", &static_model->collision_mask);

                subvalue = sj_object_get_value(subvalue, "position");

                sj_get_float_value(sj_array_get_nth(subvalue, 0), &static_model->pos.x);
                sj_get_float_value(sj_array_get_nth(subvalue, 1), &static_model->pos.y);
                sj_get_float_value(sj_array_get_nth(subvalue, 2), &static_model->pos.z);

                subvalue = sj_array_get_nth(sublevel, j);
                subvalue = sj_object_get_value(subvalue, "rotation");

                sj_get_float_value(sj_array_get_nth(subvalue, 0), &static_model->rot.x);
                sj_get_float_value(sj_array_get_nth(subvalue, 1), &static_model->rot.y);
                sj_get_float_value(sj_array_get_nth(subvalue, 2), &static_model->rot.z);

                subvalue = sj_array_get_nth(sublevel, j);
                subvalue = sj_object_get_value(subvalue, "scale");

                sj_get_float_value(sj_array_get_nth(subvalue, 0), &static_model->scale.x);
                sj_get_float_value(sj_array_get_nth(subvalue, 1), &static_model->scale.y);
                sj_get_float_value(sj_array_get_nth(subvalue, 2), &static_model->scale.z);
            }
        }
        sublevel = sj_object_get_value(leveljson, "entities");

        entity_count = sj_array_get_count(sublevel);
        if (entity_count > 0) {
            level_manager.level_list[i].entity_count = entity_count;
            level_manager.level_list[i].entity_registry = (EntityRegistry*)gfc_allocate_array(
                sizeof(EntityRegistry), level_manager.level_list[i].entity_count);
            for (j = 0; j < entity_count; j++) {
                subvalue = sj_array_get_nth(sublevel, j);
                entity_register = &level_manager.level_list[i].entity_registry[j];

                sj_object_get_uint8(subvalue, "type", &entity_register->type);

                subvalue = sj_object_get_value(subvalue, "position");

                sj_get_float_value(sj_array_get_nth(subvalue, 0), &entity_register->pos.x);
                sj_get_float_value(sj_array_get_nth(subvalue, 1), &entity_register->pos.y);
                sj_get_float_value(sj_array_get_nth(subvalue, 2), &entity_register->pos.z);

                subvalue = sj_array_get_nth(sublevel, j);
                subvalue = sj_object_get_value(subvalue, "rotation");

                sj_get_float_value(sj_array_get_nth(subvalue, 0), &entity_register->rot.x);
                sj_get_float_value(sj_array_get_nth(subvalue, 1), &entity_register->rot.y);
                sj_get_float_value(sj_array_get_nth(subvalue, 2), &entity_register->rot.z);

                subvalue = sj_array_get_nth(sublevel, j);
                subvalue = sj_object_get_value(subvalue, "scale");

                sj_get_float_value(sj_array_get_nth(subvalue, 0), &entity_register->scale.x);
                sj_get_float_value(sj_array_get_nth(subvalue, 1), &entity_register->scale.y);
                sj_get_float_value(sj_array_get_nth(subvalue, 2), &entity_register->scale.z);
            }

            sublevel = sj_object_get_value(leveljson, "bounds");

            subvalue = sj_object_get_value(sublevel, "dim");
            sj_get_float_value(sj_array_get_nth(subvalue, 0),
                               &level_manager.level_list[i].bounds.x);
            sj_get_float_value(sj_array_get_nth(subvalue, 1),
                               &level_manager.level_list[i].bounds.y);
            sj_get_float_value(sj_array_get_nth(subvalue, 2),
                               &level_manager.level_list[i].bounds.z);

            subvalue = sj_object_get_value(sublevel, "size");
            sj_get_float_value(sj_array_get_nth(subvalue, 0),
                               &level_manager.level_list[i].bounds.w);
            sj_get_float_value(sj_array_get_nth(subvalue, 1),
                               &level_manager.level_list[i].bounds.d);
            sj_get_float_value(sj_array_get_nth(subvalue, 2),
                               &level_manager.level_list[i].bounds.h);
        }
        uint32_t* index = (uint32_t*)malloc(sizeof(uint32_t));
        *index = i;
        gfc_hashmap_insert(level_manager.level_hash, level_manager.level_list[i].name, index);
    }

    if (level_manager.level_count > 0) {
        if (strlen(level_manager.level_list[0].name) > 0) {
            strcpy(level_manager.current_level, level_manager.level_list[0].name);
        }
    }
    hook_label("ls_levelname", level_manager.current_level);
    hook_label("lse_levelname", level_manager.current_level);

    sj_free(json);
    slog("levels loaded");
    atexit(level_clear);

    return 0;
}

// draw static objects
uint8_t level_build() {
    GFC_Vector4D dent = gfc_vector4d(0, 0, 0, 0);

    if (entity_player_reference()) {
        dent = player_get_dent(entity_player_reference());
    }
    GFC_Vector4D none = gfc_vector4d(0, 0, 0, 0);

    int i;

    if (strlen(level_manager.current_level) == 0) {
        slog("level_build: NULL level name");
        return 1;
    }

    int* index = gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);

    if (index == NULL) {
        slog("level_build: level not found");
        return 1;
    }

    if (*index >= level_manager.level_count) {
        slog("level_build: invalid level index");
        return 1;
    }

    Level* level = &level_manager.level_list[*index];

    for (i = 0; i < level->static_count; i++) {
        // spawn mesh at these coordinates
        if (strlen(level->static_list[i].modelpath) > 0) {
            if (level->static_list[i].deformable == 1) {
                gf3d_model_set_deform(dent);
            }

            gfc_matrix4_from_vectors(level->static_list[i].mat,
                                     level->static_list[i].pos,
                                     level->static_list[i].rot,
                                     level->static_list[i].scale);

            gf3d_model_queue_render(level->static_list[i].model,
                                    level->static_list[i].mat,
                                    level->static_list[i].color);
        }
    }

    gf3d_model_set_deform(none);
    // slog("we got through it");

    return 0;
}

// ready/ spawn entities
uint8_t level_populate() {
    int i;
    Entity* ent;

    if (strlen(level_manager.current_level) == 0) {
        slog("level_build: NULL level name");
        return 1;
    }

    int* index = gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);

    if (index == NULL) {
        slog("level_build: level not found");
        return 1;
    }

    if (*index >= level_manager.level_count) {
        slog("level_build: invalid level index");
        return 1;
    }

    Level* level = &level_manager.level_list[*index];

    for (i = 0; i < level->entity_count; i++) {
        // spawn mesh at these coordinates

        if (level->entity_registry[i].type != 0) {
            // 0 - 10 Prop
            // 11 - 15 Enemy

            if (level->entity_registry[i].type < 11) {
                ent = prop_spawn_at(level->entity_registry[i].type, &level->entity_registry[i].pos);
                if (!ent) {
                    continue;
                }
                TransformComponent* transform = entity_get_own_transform(ent);
                transform->rot = level->entity_registry[i].rot;
                transform->scale = level->entity_registry[i].scale;
            } else if (level->entity_registry[i].type < 16 && level->entity_registry[i].type > 10) {
                ent =
                    enemy_spawn_at(level->entity_registry[i].type, &level->entity_registry[i].pos);
                if (!ent) {
                    continue;
                }

                TransformComponent* transform = entity_get_own_transform(ent);
                transform->rot = level->entity_registry[i].rot;
                transform->scale = level->entity_registry[i].scale;
            }
        }
    }

    return 0;
}

void level_clear() {
    int i, j;

    for (i = 0; i < level_manager.level_count; i++) {
        for (j = 0; j < level_manager.level_list[i].static_count; j++) {
            model_free(level_manager.level_list[i].static_list[j].model);
        }

        if (level_manager.level_list[i].static_hash) {
            // gfc_hashmap_foreach(level_manager.level_list[i].static_hash, free);
            gfc_hashmap_free(level_manager.level_list[i].static_hash);
        }
        if (level_manager.level_list[i].static_list)
            free(level_manager.level_list[i].static_list);
        if (level_manager.level_list[i].entity_registry)
            free(level_manager.level_list[i].entity_registry);
    }

    if (level_manager.level_hash) {
        // gfc_hashmap_foreach(level_manager.level_hash, free);
        gfc_hashmap_free(level_manager.level_hash);
    }

    if (level_manager.level_list)
        free(level_manager.level_list);

    memset(&level_manager, 0, sizeof(level_manager));
    slog("levels freed");
}

uint32_t level_get_static_count() {
    uint32_t* id;

    if (!level_manager.level_hash || !level_manager.level_list ||
        level_manager.current_level[0] == '\0') {
        return 0;
    }

    id = (uint32_t*)gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);

    if (!id || *id >= level_manager.level_count) {
        return 0;
    }

    if (!level_manager.level_list[*id].static_list) {
        return 0;
    }

    return level_manager.level_list[*id].static_count;
}

StaticModel* level_get_static(uint32_t index) {
    uint32_t* id =
        (uint32_t*)gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);
    return &level_manager.level_list[*id].static_list[index];
}

char* level_get_name() {
    return level_manager.current_level;
}

GFC_Box level_get_bounds() {
    uint32_t* id =
        (uint32_t*)gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);
    return level_manager.level_list[*id].bounds;
}

const char* level_get_current() {
    if (strlen(level_manager.current_level) == 0)
        return NULL;

    return level_manager.current_level;
}

uint32_t level_get_count() {
    return level_manager.level_count;
}

uint8_t level_is_active() {
    if (strlen(level_manager.current_level) == 0)
        return 0;

    return 1;
}

uint32_t level_get_current_index() {
    uint32_t* index;

    if (level_get_current() == NULL) {
        return level_manager.level_count;
    }

    index = (uint32_t*)gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);

    return *index;
}
void level_clamp_bounds(GFC_Vector3D* vec) {
    if (!vec)
        return;

    if (!level_is_active())
        return;

    GFC_Box* box;

    uint32_t* id =
        (uint32_t*)gfc_hashmap_get(level_manager.level_hash, level_manager.current_level);

    box = &level_manager.level_list[*id].bounds;

    if (vec->x > box->x) {
        vec->x = box->x;
    }

    if (vec->y > box->y) {
        vec->y = box->y;
    }

    if (vec->z > box->z) {
        vec->z = box->z;
    }

    if (vec->x < box->x - box->w) {
        vec->x = box->x - box->w;
    }

    if (vec->y < box->y - box->d) {
        vec->y = box->y - box->d;
    }

    if (vec->z < box->z - box->h) {
        vec->z = box->z - box->h;
    }
}

void level_select(const char* name) {
    if (name == NULL) {
        slog("no level name");
        return;
    }

    strncpy(level_manager.current_level, name, sizeof(level_manager.current_level) - 1);

    level_manager.current_level[sizeof(level_manager.current_level) - 1] = '\0';
}

void level_select_id(uint32_t id) {
    // no bounds checking -- if problem im screwed

    strncpy(level_manager.current_level,
            level_manager.level_list[id].name,
            sizeof(level_manager.current_level) - 1);

    level_manager.current_level[sizeof(level_manager.current_level) - 1] = '\0';
}

void level_next() {
    if (level_get_count() == 0)
        return;

    if (level_manager.current_level_id == level_get_count() - 1) {
        level_manager.current_level_id = 0;
        return;
    } else {
        level_manager.current_level_id++;
    }

    level_select_id(level_manager.current_level_id);
}

void level_prev() {
    if (level_get_count() == 0)
        return;

    if (level_manager.current_level_id == 0) {
        level_manager.current_level_id = level_get_count() - 1;
    } else {
        level_manager.current_level_id--;
    }

    level_select_id(level_manager.current_level_id);
}

Level* level_export(const char* l) {
    uint32_t* id = gfc_hashmap_get(level_manager.level_hash, l);
    if (!id) {
        slog("level doesn't exist");
        return NULL;
    }
    return &level_manager.level_list[*id];
}
