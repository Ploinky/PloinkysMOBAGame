#pragma once

#include "../GameObject.h"

enum class ESpellSourceType {
    NONE,
    SPELL,
    ITEM
};

typedef struct SpellSource_s {
    ESpellSourceType eType;
    int nIndex;
} SpellSource_t;

typedef struct SpellCastContext_s {
    // Vector2 vec2Target = Vector2(0, 0);
    // Vector2 vec2Dir = Vector2(0, 0);

    UnitId idCaster = UNIT_ID_NONE;
    UnitId idTarget = UNIT_ID_NONE;
    Vector2 vec2Target;
    CAbilityData abilityData;
    SpellSource_t source;
} SpellCastContext_t;