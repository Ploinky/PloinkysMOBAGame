#pragma once

#include "common/PMG_Common.h"

typedef struct {
    Vector3 vec3Position;
    Vector3 vec3Rotation;
    Vector3 vec3PrevPosition;
    Vector3 vec3PrevRotation;
} TransformComponent_t;