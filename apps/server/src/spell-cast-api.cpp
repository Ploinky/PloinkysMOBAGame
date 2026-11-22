#include "spell-cast-api.h"

#include "GameObject.h"
#include "components/Components.h"
#include "events.h"
#include "game/server-game-state.h"

CSpellCastApi::CSpellCastApi(CServerGameState* pGameState) {
    m_pGameState = pGameState;
}

void CSpellCastApi::ApplyDamage(UnitId idSource, UnitId idTarget, float fDamage) {
    m_pGameState->EmitEvent(CDamageEvent(idSource, idTarget, fDamage));
}

void CSpellCastApi::ApplyHeal(UnitId idSource, UnitId idTarget, float fDamage) {
    m_pGameState->EmitEvent(CHealEvent(idSource, idTarget, fDamage));
}

void CSpellCastApi::SpawnEntity(UnitId idSpawner, std::string strTemplateId, Vector2 vec2Destination) {
    bool isMissile = m_pGameState->m_pGameData->mapCharacterData.at(strTemplateId).optMissileData.has_value();

    Vector2 spawnLocation = vec2Destination;

    if (isMissile) {
        Vector3 vec3Spawn = m_pGameState->GetTransform(idSpawner)->GetPosition();
        spawnLocation = Vector2(vec3Spawn.x, vec3Spawn.z);
    }

    UnitId idUnit = m_pGameState->SpawnUnit(*m_pGameState->m_pGameData, strTemplateId, spawnLocation);

    if (MissileComponent_t* pMissile = m_pGameState->GetMissile(idUnit)) {
        pMissile->idOwner = idSpawner;
        vec2Destination = spawnLocation + (vec2Destination - spawnLocation).ScaleToLength(pMissile->nMaxDistance);
        pMissile->vec3Target = Vector3(vec2Destination.x, 0, vec2Destination.y);

        if (TeamComponent_t* pSpawnerTeam = m_pGameState->GetTeam(idSpawner)) {
            m_pGameState->AddTeam(idUnit)->eTeam = pSpawnerTeam->eTeam;
        }
    }
}

void CSpellCastApi::SpawnSpellMissile(SpellCastContext_t ctx) {
    AbilityMissile_t missile = ctx.abilityData.optMissile.value();

    Vector3 vec3Spawn = m_pGameState->GetTransform(ctx.idCaster)->GetPosition();
    Vector2 vec2SpawnLocation = Vector2(vec3Spawn.x, vec3Spawn.z);
    Vector2 vec2Destination = ctx.vec2Target;
    UnitId idMissile = m_pGameState->SpawnUnit(*m_pGameState->m_pGameData, missile.strMissileId, vec2SpawnLocation);
    
    MissileComponent_t* pMissile = m_pGameState->GetMissile(idMissile);
    if (pMissile == nullptr) {
        Logger::FormatErr("Spawned non-missile entity as missile");
        return;
    }

    pMissile->idOwner = ctx.idCaster;
    vec2Destination = vec2SpawnLocation + (vec2Destination - vec2SpawnLocation).ScaleToLength(pMissile->nMaxDistance);
    pMissile->vec3Target = Vector3(vec2Destination.x, 0, vec2Destination.y);

    if (TeamComponent_t* pSpawnerTeam = m_pGameState->GetTeam(ctx.idCaster)) {
        m_pGameState->AddTeam(idMissile)->eTeam = pSpawnerTeam->eTeam;
    }

    m_pGameState->AddSpellPayload(idMissile)->ctx = ctx;
}

bool CSpellCastApi::CanAffect(UnitId idTarget, SpellCastContext_t ctx) {
    TeamComponent_t* pTeam = m_pGameState->GetTeam(ctx.idCaster);
    TeamComponent_t* pOtherTeam = m_pGameState->GetTeam(idTarget);
    if (idTarget == ctx.idCaster || pOtherTeam == nullptr) {
        return false;
    }
    if (pTeam->eTeam == pOtherTeam->eTeam) {
        // TODO pick targets better
        return false;
    }
    return true;
}

void CSpellCastApi::ApplyHit(UnitId idTarget, SpellCastContext_t ctx) {
    SpellCastComponent_t* pSpellComp = m_pGameState->GetSpellCast(ctx.idCaster);

    if (pSpellComp == nullptr) {
        Logger::FormatErr("Invalid spell hit: caster with id %d does not have a spell cast component", ctx.idCaster);
        return;
    }

    CSpellCastApi api = CSpellCastApi(m_pGameState);
    for(ImpactEffectDamage_t damageEffect : ctx.abilityData.effect.vecDamageEffects) {
        api.ApplyDamage(ctx.idCaster, idTarget, damageEffect.vecDamage[0]);
    }

    for(ImpactEffectHeal_t healEffect : ctx.abilityData.effect.vecHealEffects) {
        api.ApplyHeal(ctx.idCaster, idTarget, healEffect.vecHeal[0]);
    }

    for (ImpactEffectSpawn_t spawnEffect : ctx.abilityData.effect.vecSpawnEffects) {
        api.SpawnEntity(ctx.idCaster, spawnEffect.strTemplateId, ctx.vec2Target);
    }

    m_pGameState->EmitEvent(CSpellHitEvent(idTarget, ctx.abilityData.strId));
}