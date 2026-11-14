#pragma once

#include "game/server-game-state.h"
#include "SpellTargetInfo.h"
#include "components/SpellCastComponent.h"

class CSpellCastStartEvent : public IGameEvent {
public:
    CSpellCastStartEvent(SpellCastContext_t ctx) : ctx(ctx) {};

    virtual std::type_index GetType() const override { return typeid(CSpellCastStartEvent); };

    SpellCastContext_t ctx;
};