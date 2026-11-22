#include "missile-system.h"

#include "spell-cast-api.h"

CMissileSystem::CMissileSystem() {

}

void CMissileSystem::Update(CServerGameState* pGameState, float fDelta) {
    if (pGameState->eRoundState == ERoundState::PRE_ROUND
        || pGameState->eRoundState == ERoundState::POST_ROUND
        || pGameState->eRoundState == ERoundState::POST_GAME
    ) {
        return;
    }

    for (auto [id, missile] : pGameState->GetAllMissile()) {

        SpellPayloadComponent_t* pPayload = pGameState->GetSpellPayload(id);
        if (pPayload == nullptr) {
            continue;
        }

        MovementComponent_t* pMove = pGameState->GetMovement(id);
        TransformComponent_t* pTransform = pGameState->GetTransform(id);
        TeamComponent_t* pTeam = pGameState->GetTeam(id);

        if (pMove) {
            pMove->vec3Target = missile.vec3Target;
        }

        // remove if target reached
        if (pMove && pTransform && pTeam) {
            std::vector<UnitId> unitsColliding = pGameState->GetUnitsInAra(Vector2(pTransform->GetPosition().x, pTransform->GetPosition().z), 80);

            for (UnitId idOther : unitsColliding) {
                // TODO who gets hit first?
                // hit a unit?
                CSpellCastApi api(pGameState);
                if (api.CanAffect(idOther, pPayload->ctx)) {
                    api.ApplyHit(idOther, pPayload->ctx);
                    pGameState->EmitEvent(CRemoveEvent(id));
                    // TODO dangerous code (blocking out later if blocks) and what if I can hit multiple?
                    break;
                }
            }
        }
            
        if (pMove && pTransform) {
            if (pTransform->GetPosition() == missile.vec3Target) {
                pGameState->EmitEvent(CRemoveEvent(id));
            }
        }
    }
}