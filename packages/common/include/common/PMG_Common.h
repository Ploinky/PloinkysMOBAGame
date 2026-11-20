#ifndef PMG_COMMON_H
#define PMG_COMMON_H

// all math is
// right hand coordinates
// row major matrices
// (x, y, z, w) quaternions
// row-vector
#include "calculation.h"
#include "circle.h"
#include "collision.h"
#include "Line.h"
#include "logger.h"
#include "matrix.h"
#include "navigation.h"
#include "networking.h"
#include "NewPackets.h"
#include <paklib/pak-file.h>
#include <paklib/pak-file-table-entry.h>
#include <paklib/pak-header.h>
#include <paklib/pak-util.h>
#include "quaternion.h"
#include "ray.h"
#include "sphere.h"
#include "util.h"
#include "vector2.h"
#include "vector3.h"
#include "vector4.h"
#include "AssetManager.h"
#include "pmg_types.h"

// Tickrate of the server in ms per tick
// Lower values require a faster server and connection
// Higher values lead to lag...
#define TICKRATE_HZ 60
#define TICKRATE (1000.0f/(float)TICKRATE_HZ)

#endif