#include "SDL_stdinc.h"
#include "camera_controller.h"
#include "entity_component.h"
#include "gfc_color.h"
#include "gfc_input.h"
#include "gfc_matrix.h"
#include "gfc_types.h"
#include "gfc_vector.h"
#include "simple_logger.h"
#include "level.h"
#include "editor.h"
#include <stdint.h>
#include "ent_editor.h"

// axis data
//

void editor_setup_transform(TransformComponent* transform) {
    transform->scale = gfc_vector3d(1, 1, 1);
    transform->pos = gfc_vector3d(1, 1, 1);
    transform->rot = gfc_vector3d(0, 0, 0);
}

void editor_setup_resource(ResourceComponent* resource) {
    // Axis
    resource->a_data = gfc_allocate_array(sizeof(EntityResourceA), 3);
    resource->a_data[AXIS_MOVE].min = -1;
    resource->a_data[AXIS_MOVE].max = 1;
    resource->a_data[AXIS_CAMERA].axis.x = 0;
    resource->a_data[AXIS_CAMERA].axis.y = (GFC_PI / 6);

    resource->i_data = gfc_allocate_array(sizeof(EntityResourceI), 1);

    resource->i_data[INT_TRANSFORMTYPE].value = 0;
}

void editor_setup_kinematics(KinematicsComponent* kinematics) {
    kinematics->vel_max = FLY_SPEED;
    kinematics->acc_max = 1;
}

Entity* editor_create() {
    Entity* editor;

    editor = entity_create();

    editor->free = editor_free;
    editor->update = editor_update;
    editor->think = editor_think;

    editor->tag |= EntityTransform;
    editor->tag |= EntityKinematics;
    editor->tag |= EntityResource;

    TransformComponent* transform = (TransformComponent*)entity_get_own_transform(editor);
    KinematicsComponent* kinematics = (KinematicsComponent*)entity_get_own_kinematics(editor);
    ResourceComponent* resource = (ResourceComponent*)entity_get_own_resource(editor);

    if (!transform || !kinematics || !resource) {
        slog("editor components failed to initialize");
        return NULL;
    }

    editor_setup_resource(resource);
    editor_setup_kinematics(kinematics);
    editor_setup_transform(transform);

    camera_set_target(transform);
    camera_set_rotation(&resource->a_data[AXIS_CAMERA].axis);
    camera_set_distance(0);

    slog("Player Spawned!");

    return editor;
}

void editor_free(Entity* self) {
    if (!self)
        return;

    TransformComponent* transform = (TransformComponent*)entity_get_own_transform(self);
    KinematicsComponent* kinematics = (KinematicsComponent*)entity_get_own_kinematics(self);
    ResourceComponent* resource = (ResourceComponent*)entity_get_own_resource(self);

    if (resource->f_data)
        free(resource->f_data);
    if (resource->i_data)
        free(resource->i_data);
    if (resource->a_data)
        free(resource->a_data);
    if (resource->v3_data)
        free(resource->v3_data);

    memset(transform, 0, sizeof(*transform));
    memset(kinematics, 0, sizeof(*kinematics));

    slog("Player Freed!");
    return;
}

void editor_think(Entity* self) {
    if (!self)
        return;

    ResourceComponent* resource = entity_get_own_resource(self);
    KinematicsComponent* kinematics = entity_get_own_kinematics(self);
    TransformComponent* transform = entity_get_own_transform(self);

    if (!resource || !kinematics || !transform)
        return;

    resource->a_data[AXIS_MOVE].axis = gfc_vector2d(0, 0);

    int mouseX, mouseY;

    float yaw_min = 0;
    float yaw_max = GFC_2PI;
    float pitch_min = -GFC_HALF_PI * 0.99;
    float pitch_max = GFC_HALF_PI * 0.99;

    SDL_GetRelativeMouseState(&mouseX, &mouseY);

    if (gfc_input_key_pressed("`")) {
        SDL_SetRelativeMouseMode(SDL_TRUE);
    }

    if (gfc_input_key_released("`")) {
        SDL_SetRelativeMouseMode(SDL_FALSE);
    }

    if (gfc_input_key_held("`")) {
        resource->a_data[AXIS_CAMERA].axis.x =
            resource->a_data[AXIS_CAMERA].axis.x - 0.005 * mouseX;
        resource->a_data[AXIS_CAMERA].axis.y =
            resource->a_data[AXIS_CAMERA].axis.y - 0.005 * mouseY;

        resource->a_data[AXIS_CAMERA].axis.x = fmod(resource->a_data[AXIS_CAMERA].axis.x, yaw_max);

        if (resource->a_data[AXIS_CAMERA].axis.x < yaw_min) {
            resource->a_data[AXIS_CAMERA].axis.x += yaw_max;
        }

        if (resource->a_data[AXIS_CAMERA].axis.y > pitch_max) {
            resource->a_data[AXIS_CAMERA].axis.y = pitch_max;
        }
        if (resource->a_data[AXIS_CAMERA].axis.y < pitch_min) {
            resource->a_data[AXIS_CAMERA].axis.y = pitch_min;
        }
    }

    if (gfc_input_key_held("w"))
        resource->a_data[AXIS_MOVE].axis.x = 1;
    if (gfc_input_key_held("s"))
        resource->a_data[AXIS_MOVE].axis.x = -1;
    if (gfc_input_key_held("d"))
        resource->a_data[AXIS_MOVE].axis.y = -1;
    if (gfc_input_key_held("a"))
        resource->a_data[AXIS_MOVE].axis.y = 1;

    if (gfc_input_key_held("g"))
        resource->i_data[INT_TRANSFORMTYPE].value = TRANSFORM_MOVE;
    if (gfc_input_key_held("s"))
        resource->i_data[INT_TRANSFORMTYPE].value = TRANSFORM_ROTATE;
    if (gfc_input_key_held("r"))
        resource->i_data[INT_TRANSFORMTYPE].value = TRANSFORM_SCALE;

    kinematics->direction = gfc_vector2d(0, 0);

    float yaw = resource->a_data[AXIS_CAMERA].axis.x;
    float forward = resource->a_data[AXIS_MOVE].axis.x;
    float strafe = resource->a_data[AXIS_MOVE].axis.y;

    kinematics->direction.x = forward * sinf(yaw) + strafe * cosf(yaw);
    kinematics->direction.y = -forward * cosf(yaw) + strafe * sinf(yaw);

    if (gfc_vector2d_magnitude(kinematics->override) >= GFC_EPSILON)
        gfc_vector2d_copy(kinematics->direction, kinematics->override);

    transform->rot.z = resource->a_data[AXIS_CAMERA].axis.x;
}

void editor_update(Entity* self) {
    if (!self)
        return;
    int i;
    // phys
    TransformComponent* transform = (TransformComponent*)entity_get_own_transform(self);
    KinematicsComponent* kinematics = (KinematicsComponent*)entity_get_own_kinematics(self);
    ResourceComponent* resource = (ResourceComponent*)entity_get_own_resource(self);

    transform->pos.x += kinematics->direction.x * FLY_SPEED;
    transform->pos.y += kinematics->direction.y * FLY_SPEED;

    if (gfc_input_key_held("e"))
        transform->pos.z += FLY_SPEED;
    if (gfc_input_key_held("q"))
        transform->pos.z -= FLY_SPEED;

    // slog("Direction: %f, %f", kinematics->direction.x,
    // kinematics->direction.y);

    // slog("Velocity: %f, %f", kinematics->vel.x, kinematics->vel.y);

    //  slog("Player Update");
    slog("Position: %f, %f, %f", transform->pos.x, transform->pos.y, transform->pos.z);
    slog("camera->rot: %f, %f",
         resource->a_data[AXIS_CAMERA].axis.x,
         resource->a_data[AXIS_CAMERA].axis.y);
    return;
}
