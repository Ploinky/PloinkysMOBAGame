#pragma once

#include "game/server-game-state.h"
#include "SpellTargetInfo.h"
#include "components/Components.h"
#include "components/Components.h"

class CSpellCastEvent : public IGameEvent {
public:
    CSpellCastEvent(SpellCastContext_t spellCtx) : m_spellCtx(spellCtx) {};

    virtual std::type_index GetType() const override { return typeid(CSpellCastEvent); };

    SpellCastContext_t m_spellCtx;
};