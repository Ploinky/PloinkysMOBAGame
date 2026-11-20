#include "movement-system.h"

#include "../game/server-game-state.h"
#include "../GameObject.h"
#include "../components/Components.h"
#include "../events.h"

CMovementSystem::CMovementSystem() {
}

void CMovementSystem::Update(CServerGameState* pGameState, float fDelta) {
    if (pGameState->eRoundState == ERoundState::PRE_ROUND
        || pGameState->eRoundState == ERoundState::POST_ROUND
        || pGameState->eRoundState == ERoundState::POST_GAME
    ) {
        return;
    }

    for(auto& [id, move] : pGameState->GetAllMovement()) {
        UpdateEntity(pGameState, fDelta, move, id);
    }
}

void CMovementSystem::UpdateEntity(CServerGameState* pGameState, float fDelta, MovementComponent_t& move, UnitId id) const {
    HealthComponent_t* pHealthComp = pGameState->GetHealth(id);
    if(pHealthComp != nullptr && pHealthComp->bIsDead) {
        return;
    }

    TransformComponent_t* pTransform = pGameState->GetTransform(id);
    if(!pTransform) {
        // TODO we can't move
        return;
    }

    Vector3 vec3OldPosition = pTransform->GetPosition();

    if(CompareFloat((move.vec3Target - vec3OldPosition).Length(), 0 )) {
        return;
    }

    // For navigating units, use the nav map...
    if(NavigationComponent_t* pNavComp = pGameState->GetNavigation(id)) {
        StepResult_t step = pGameState->m_pNavMap->Step({vec3OldPosition.x, vec3OldPosition.z}, pNavComp->path, move.fSpeed * (fDelta / 1000.0f));
        Vector2 vec2Step = step.vec2Pos;

        
        // TODO only check units in my vicinity
        // TODO improve collisioning code
        if (step.bBlocked) {
            if(pNavComp->eStatus != ENavigationStatus::BLOCKED) {
                pNavComp->eStatus = ENavigationStatus::BLOCKED;
                pNavComp->fTimeBlocked = 0.0f;
            }
            Logger::FormatMsg("Unit %d unable to move to %f, %f - blocked! Stopping!", id, vec2Step.x, vec2Step.y);
            return;
        }

        for (auto& [otherId, nav] : pGameState->GetAllNavigation()) {
            if (otherId == id) {
                // do not physics collide with self
                continue;
            }

            TransformComponent_t* pOtherTransform = pGameState->GetTransform(otherId);

            if (pOtherTransform == nullptr) {
                continue;
            }

            float fDist = (pOtherTransform->GetPosition() - Vector3(vec2Step.x, vec3OldPosition.y, vec2Step.y)).Length();
            if (fDist < (nav.nCollisionRadius + pNavComp->nCollisionRadius - 1)) {
                if(pNavComp->eStatus != ENavigationStatus::BLOCKED) {
                    pNavComp->eStatus = ENavigationStatus::BLOCKED;
                    pNavComp->fTimeBlocked = 0.0f;
                    pGameState->EmitEvent(CEntityIdleEvent(id));
                }
                Logger::FormatMsg("Unit %d colliding with %d, blocker: %u", id, otherId, nav.hBlocker);
                return;
            }
        }


        pTransform->SetPosition({vec2Step.x, vec3OldPosition.y, vec2Step.y});
    } else {
        Vector3 vec3Move = move.vec3Target - vec3OldPosition;

        if(vec3Move.Length() >= (move.fSpeed * (fDelta / 1000.0f))) {
            vec3Move = vec3Move.ScaleToLength(move.fSpeed * (fDelta / 1000.0f));
        }
        pTransform->SetPosition(vec3OldPosition + vec3Move);
    }
    
    pTransform->SetRotation({0, CalculateAngle({vec3OldPosition.x, vec3OldPosition.z}, {pTransform->GetPosition().x, pTransform->GetPosition().z}), 0});

    if(CompareFloat((move.vec3Target - pTransform->GetPosition()).Length(), 0 )) {
        // TODO we're at our target
        move.vec3Target = pTransform->GetPosition();
        pGameState->EmitEvent(CEntityIdleEvent(id));
    } else {
        pGameState->EmitEvent(CMoveEvent(id, pTransform->GetPosition(), pTransform->GetRotation().y));
    }
}

void CMovementSystem::OnDeath(CServerGameState* pGameState, const CDeathEvent& evt) {
    MovementComponent_t* pMoveComp = pGameState->GetMovement(evt.idTarget);
    TransformComponent_t* pTransformComp = pGameState->GetTransform(evt.idTarget);
    if(pMoveComp == nullptr) {
        return;
    }

    pMoveComp->vec3Target = pTransformComp->GetPosition();
}

void CMovementSystem::OnRespawn(CServerGameState* pGameState, const CRespawnEvent& evt) {
    if(TransformComponent_t* pTransform = pGameState->GetTransform(evt.idTarget)) {
        if (TeamComponent_t* pTeam = pGameState->GetTeam(evt.idTarget)) {
            if (MovementComponent_t* pMove = pGameState->GetMovement(evt.idTarget)) {
                if (pTeam->eTeam == Team::TEAM_1) {
                    pTransform->SetPosition(Vector3(200, 0, -700 + (100 * (int) evt.idTarget)));
                } else {
                    pTransform->SetPosition(Vector3(1000, 0, -700 + (100 * (int) evt.idTarget)));
                }
                pMove->vec3Target = pTransform->GetPosition();
                pGameState->EmitEvent(CMoveEvent(evt.idTarget, pTransform->GetPosition(), pTransform->GetRotation().y));
            }
        }
    }
}

void CMovementSystem::OnStop(CServerGameState* pGameState, const CStopEvent& evt) {
    if(MovementComponent_t* pMovement = pGameState->GetMovement(evt.idStop)) {
        if(TransformComponent_t* pTransform = pGameState->GetTransform(evt.idStop)) {
            pMovement->vec3Target = pTransform->GetPosition();
        }
    }
}

void CMovementSystem::OnSpellCastStart(CServerGameState* pGameState, const CSpellCastStartEvent& evt) {
    TransformComponent_t* pTransform = pGameState->GetTransform(evt.ctx.idCaster);
    if(!pTransform) {
        return;
    }

    if (evt.ctx.abilityData.eTargetType == EAbilityTargetType::UNIT) {
        if (TransformComponent_t* pOtherTransform = pGameState->GetTransform(evt.ctx.idTarget)) {
            pTransform->SetRotation(
                Vector3(
                    0,
                    CalculateAngle(Vector2(pTransform->GetPosition().x, pTransform->GetPosition().z), Vector2(pOtherTransform->GetPosition().x, pOtherTransform->GetPosition().z)),
                    0
                )
            );
        }
    } else {
        pTransform->SetRotation(
            Vector3(
                0,
                CalculateAngle(Vector2(pTransform->GetPosition().x, pTransform->GetPosition().z), evt.ctx.vec2Target),
                0
            )
        );
    }
}