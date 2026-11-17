#pragma once

#include "game/server-game-state.h"

class CItemUsedEvent : public IGameEvent {
public:
    CItemUsedEvent(SpellCastContext_t ctx) : ctx(ctx) {};

    virtual std::type_index GetType() const override { return typeid(CItemUsedEvent); };

    SpellCastContext_t ctx;
};