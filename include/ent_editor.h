#ifndef __ENT_EDITOR_H__
#define __ENT_EDITOR_H__

#include <stdint.h>
#include "entity_core.h"

#define AXIS_MOVE 0
#define AXIS_CAMERA 1

#define INT_TRANSFORMTYPE 0
#define INT_TRANSFORMAXIS 1

#define TRANSFORM_MOVE 1
#define TRANSFORM_ROTATE 2
#define TRANSFORM_SCALE 3

#define TRANSFORM_X 1
#define TRANSFORM_Y 2
#define TRANSFORM_Z 3
#define TRANSFORM_XY 4
#define TRANSFORM_XZ 5
#define TRANSFORM_YZ 6

#define FLY_SPEED 4.0f

Entity* editor_create();

void editor_free(Entity* self);

void editor_think(Entity* self);

void editor_update(Entity* self);

#endif
