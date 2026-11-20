#pragma once

#include <common/game/game-system.h>

#include "../events.h"

class CMovementSystem : public IGameSystem<CServerGameState> {
public:
    CMovementSystem();

    virtual void Update(CServerGameState* pGameState, float fDelta) override;
    virtual void UpdateEntity(CServerGameState* pGameState, float fDelta, MovementComponent_t& move, UnitId id) const;

    REGISTER_EVENT_HANDLER(CMovementSystem, CDeathEvent, OnDeath);
    REGISTER_EVENT_HANDLER(CMovementSystem, CStopEvent, OnStop);
    REGISTER_EVENT_HANDLER(CMovementSystem, CRespawnEvent, OnRespawn);
    REGISTER_EVENT_HANDLER(CMovementSystem, CSpellCastStartEvent, OnSpellCastStart);
};