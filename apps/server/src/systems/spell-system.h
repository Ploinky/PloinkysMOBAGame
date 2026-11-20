 #pragma once

#include "common/game/game-system.h"
#include "../events.h"

class CDeathEvent;

class CSpellSystem : public IGameSystem<CServerGameState> {
public:
    CSpellSystem();

    virtual void Update(CServerGameState* pGameState, float fDelta) override;

    REGISTER_EVENT_HANDLER(CSpellSystem, CSpellAttemptCastEvent, OnSpellAttemptCast)
    REGISTER_EVENT_HANDLER(CSpellSystem, CSpellCastEvent, OnSpellCast)
    REGISTER_EVENT_HANDLER(CSpellSystem, CAttackIntentionEvent, OnAttackIntention)
    REGISTER_EVENT_HANDLER(CSpellSystem, CUseEntityEvent, OnUseEntity)
    REGISTER_EVENT_HANDLER(CSpellSystem, CDeathEvent, OnDeath)
    REGISTER_EVENT_HANDLER(CSpellSystem, CRespawnEvent, OnRespawn)

private:
    void TryCastSpell(CServerGameState* pGameState, SpellCastContext_t spellContext);

    void SpellHit(CServerGameState* pGameState, SpellCastContext_t ctx);

    void UseSpellResources(CServerGameState* pGameState, SpellCastContext_t ctx);

    bool CheckTargetFilters(CServerGameState* pGameState, SpellCastContext_t ctx);
};