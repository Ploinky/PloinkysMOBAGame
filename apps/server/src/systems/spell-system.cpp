#include "spell-system.h"

#include "../game/server-game-state.h"
#include "../SpellTargetInfo.h"
#include "../spell-cast-api.h"

CSpellSystem::CSpellSystem() {
}

void CSpellSystem::Update(CServerGameState* pGameState, float fDelta) {
    if (pGameState->eRoundState == ERoundState::PRE_ROUND
        || pGameState->eRoundState == ERoundState::POST_ROUND
        || pGameState->eRoundState == ERoundState::POST_GAME
    ) {
        return;
    }

    for(auto& [id, spellComp] : pGameState->GetAllSpellCast()) {

        std::vector<SpellSlot_t>& vecSpells = spellComp.vecSpellSlots;

        for(int i = 0; i < vecSpells.size(); i++) {
            SpellSlot_t& spellSlot = vecSpells.at(i);
            if(spellSlot.fCooldownRemaining > 0.0f) {
                if(spellSlot.fCooldownRemaining - fDelta > 0.0f) {
                    spellSlot.fCooldownRemaining = spellSlot.fCooldownRemaining - fDelta;
                } else {
                    spellSlot.fCooldownRemaining = 0.0f;
                }
            }
        }

        if(!spellComp.optCurrentCast.has_value()) {
            continue;
        }
        

        ActiveCast_t& activeCast = spellComp.optCurrentCast.value();
        activeCast.fTimeInState += fDelta;

        if(pGameState->GetHealth(activeCast.spellCtx.idCaster) && pGameState->GetHealth(activeCast.spellCtx.idCaster)->bIsDead) {
            spellComp.optCurrentCast.reset();
            continue;
        }

        TransformComponent_t* pCasterTransform = nullptr;
        TransformComponent_t* pTargetTransform = nullptr;
        NavigationComponent_t* pNavigationComponent = nullptr;

        switch(activeCast.eState) {
            case ESpellCastState::IDLE:
            case ESpellCastState::APPROACHING:
                pCasterTransform = pGameState->GetTransform(activeCast.spellCtx.idCaster);
                if (activeCast.spellCtx.abilityData.eTargetType == EAbilityTargetType::POINT) {
                    activeCast.eState = ESpellCastState::CASTING;
                    activeCast.fTimeInState = 0.0f;
                    pGameState->EmitEvent(CSpellCastStartEvent(activeCast.spellCtx));

                    break;
                }
                pTargetTransform = pGameState->GetTransform(activeCast.spellCtx.idTarget);

                pNavigationComponent = pGameState->GetNavigation(activeCast.spellCtx.idCaster);
                if(activeCast.spellCtx.abilityData.fCastRange > (pCasterTransform->GetPosition() - pTargetTransform->GetPosition()).Length()) {
                    activeCast.eState = ESpellCastState::CASTING;
                    activeCast.fTimeInState = 0.0f;
                    
                    // TODO
                    // vecSpells[activeCast.nIndex].pSpell->OnCastStart(CSpellCastApi(pGameState), activeCast.spellCtx);

                    pGameState->EmitEvent(CSpellCastStartEvent(activeCast.spellCtx));
                    break;
                }

                if(pNavigationComponent->vec3Destination != pTargetTransform->GetPosition()) {
                    pNavigationComponent->vec3Destination = pTargetTransform->GetPosition();
                    pNavigationComponent->eStatus = ENavigationStatus::PATHING;
                }

                break;
            case ESpellCastState::CASTING:
                if(activeCast.fTimeInState >= activeCast.spellCtx.abilityData.fCastPoint) {
                    pGameState->EmitEvent(CSpellCastEvent(activeCast.spellCtx));
                    activeCast.eState = ESpellCastState::BACKSWING;
                    activeCast.fTimeInState = 0.0f;
                    UseSpellResources(pGameState, activeCast.spellCtx);
                }
                break;
            case ESpellCastState::CAST_POINT_REACHED:
            case ESpellCastState::BACKSWING:
                if (activeCast.fTimeInState >= activeCast.spellCtx.abilityData.fCastTime - activeCast.spellCtx.abilityData.fCastPoint) {
                    activeCast.eState = ESpellCastState::FINISHED;
                    spellComp.optCurrentCast.reset(); // Done
                }
            case ESpellCastState::FINISHED:
                spellComp.optCurrentCast.reset();
                break;
            case ESpellCastState::CANCELLED:
                spellComp.optCurrentCast.reset(); // Done
                break;
            default:
                break;
        }
    }
}

void CSpellSystem::OnSpellAttemptCast(CServerGameState* pGameState, const CSpellAttemptCastEvent& evt) {
    SpellCastComponent_t* pSpellComp = pGameState->GetSpellCast(evt.m_idCaster);

    if(pSpellComp == nullptr) {
        Logger::FormatErr("Invalid cast start event: caster with id %d does not not have a spell cast component", evt.m_idCaster);
        return;
    }

    if(evt.m_nIndex >= pSpellComp->vecSpellSlots.size()) {
        Logger::FormatErr("Invalid cast start event: caster with id %d does not not have a spell with index %d", evt.m_idCaster, evt.m_nIndex);
        return;
    }

    SpellCastContext_t spellCtx = SpellCastContext_t();
    spellCtx.idCaster = evt.m_idCaster;
    spellCtx.idTarget = evt.m_targetInfo.target;
    spellCtx.vec2Target = Vector2(evt.m_targetInfo.target_point.x, evt.m_targetInfo.target_point.z);
    spellCtx.source.eType = ESpellSourceType::SPELL;
    spellCtx.source.nIndex = evt.m_nIndex;
    spellCtx.abilityData = pSpellComp->vecSpellSlots[evt.m_nIndex].data;
    TryCastSpell(pGameState, spellCtx);
}

void CSpellSystem::OnSpellCast(CServerGameState* pGameState, const CSpellCastEvent& evt) {
    SpellCastComponent_t* pSpellComp = pGameState->GetSpellCast(evt.m_spellCtx.idCaster);

    if(pSpellComp == nullptr) {
        Logger::FormatErr("Invalid cast event: caster with id %d does not not have a spell cast component", evt.m_spellCtx.idCaster);
        return;
    }
    // TODO
    // pSpellComp->vecSpellSlots.at(evt.m_spellCtx->nSpellIndex).pSpell->OnCast(CSpellCastApi(pGameState), evt.m_spellCtx);

    if(evt.m_spellCtx.abilityData.eTargetType == EAbilityTargetType::UNIT) {
        SpellHit(pGameState, evt.m_spellCtx);
    } else if (evt.m_spellCtx.abilityData.eTargetType == EAbilityTargetType::POINT) {
        SpellHit(pGameState, evt.m_spellCtx);
    }
}

void CSpellSystem::SpellHit(CServerGameState* pGameState, SpellCastContext_t ctx) {
    SpellCastComponent_t* pSpellComp = pGameState->GetSpellCast(ctx.idCaster);

    if (pSpellComp == nullptr) {
        Logger::FormatErr("Invalid spell hit: caster with id %d does not have a spell cast component", ctx.idCaster);
        return;
    }

    CSpellCastApi api = CSpellCastApi(pGameState);
    for(ImpactEffectDamage_t damageEffect : ctx.abilityData.effect.vecDamageEffects) {
        api.ApplyDamage(ctx.idCaster, ctx.idTarget, damageEffect.vecDamage[0]);
    }

    for(ImpactEffectHeal_t healEffect : ctx.abilityData.effect.vecHealEffects) {
        api.ApplyHeal(ctx.idCaster, ctx.idTarget, healEffect.vecHeal[0]);
    }

    for (ImpactEffectSpawn_t spawnEffect : ctx.abilityData.effect.vecSpawnEffects) {
        api.SpawnEntity(ctx.idCaster, spawnEffect.strTemplateId, ctx.vec2Target);
    }

    pGameState->EmitEvent(CSpellHitEvent(ctx.idTarget, ctx.abilityData.strId));
}

void CSpellSystem::TryCastSpell(CServerGameState* pGameState, SpellCastContext_t spellCtx) {
    SpellCastComponent_t* pCastComponent = pGameState->GetSpellCast(spellCtx.idCaster);

    if(pCastComponent->optCurrentCast.has_value()) {
        ActiveCast_t activeCast = pCastComponent->optCurrentCast.value();
        bool bSameTarget = activeCast.spellCtx.abilityData.eTargetType == EAbilityTargetType::UNIT
            ? activeCast.spellCtx.idTarget == spellCtx.idTarget
            : activeCast.spellCtx.vec2Target == spellCtx.vec2Target;
        if (bSameTarget
            && activeCast.spellCtx.source.eType == spellCtx.source.eType
            && activeCast.spellCtx.source.nIndex == spellCtx.source.nIndex
        ) {
            Logger::FormatErr("Repeat cast");
            return;
        }
    }

    if(spellCtx.source.eType == ESpellSourceType::SPELL) {
        if (spellCtx.source.nIndex >= pCastComponent->vecSpellSlots.size()) {
            // TODO ?
            Logger::FormatErr("failed to cast spell %d, incorrect spell index", spellCtx.source.nIndex);
            return;
        }

        SpellSlot_t& spellSlot = pCastComponent->vecSpellSlots.at(spellCtx.source.nIndex);
        
        if(spellCtx.source.eType == ESpellSourceType::SPELL && spellSlot.data.strId == "") {
            Logger::FormatErr("failed to cast spell %d, invalid spell pointer", spellCtx.source.nIndex);
            return;
        }

        if(spellSlot.fCooldownRemaining > 0) {
            Logger::FormatErr("Spell is already on cooldown");
            return;
        }
    }

    if (!CheckTargetFilters(pGameState, spellCtx)) {
        Logger::FormatErr("Invalid target");
        return;
    }

    // TODO stop movement

    pGameState->GetNavigation(spellCtx.idCaster)->eStatus = ENavigationStatus::IDLE;
    pGameState->GetNavigation(spellCtx.idCaster)->vec3Destination = Vector3::ZERO;
    if(MovementComponent_t* pMovement = pGameState->GetMovement(spellCtx.idCaster)) {
        if(TransformComponent_t* pTransform = pGameState->GetTransform(spellCtx.idCaster)) {
            pMovement->vec3Target = pTransform->GetPosition();
        }
    }
    Vector3 pos = pGameState->GetTransform(spellCtx.idCaster)->GetPosition();
    pGameState->EmitEvent(CMoveIntentionEvent(spellCtx.idCaster, pos, 0));

    ActiveCast_t cast;
    cast.eState = ESpellCastState::IDLE;
    cast.fTimeInState = 0.0f;
    cast.spellCtx = spellCtx;
    pCastComponent->optCurrentCast.emplace(cast);
}

bool CSpellSystem::CheckTargetFilters(CServerGameState* pGameState, SpellCastContext_t ctx) {
    bool bAllowed = false;

    if (ctx.abilityData.eTargetRelations.size()) {
        TeamComponent_t* pTargetTeam = pGameState->GetTeam(ctx.idTarget);
        TeamComponent_t* pSelfTeam = pGameState->GetTeam(ctx.idCaster);

        if (!pTargetTeam || !pSelfTeam) {
            return false;
        }

        for (EAbilityTargetRelation relation : ctx.abilityData.eTargetRelations) {
            switch (relation) {
                case EAbilityTargetRelation::ALLY:
                    if (pTargetTeam->eTeam == pSelfTeam->eTeam) {
                        bAllowed = true;
                    }
                    break;
                case EAbilityTargetRelation::SELF:
                    if (ctx.idCaster == ctx.idTarget) {
                        bAllowed = true;
                    }
                    break;
                case EAbilityTargetRelation::ENEMY:
                    if (pTargetTeam->eTeam != pSelfTeam->eTeam) {
                        bAllowed = true;
                    }
                    break;
                case EAbilityTargetRelation::NEUTRAL:
                    if (pTargetTeam->eTeam == Team::NEUTRAL) {
                        bAllowed = true;
                    }
                    break;
                default:
                    Logger::FormatMsg("Invalid target relation");
                    break;
            }
        }
    }

    return bAllowed;
}

void CSpellSystem::UseSpellResources(CServerGameState* pGameState, SpellCastContext_t ctx) {
    SpellCastComponent_t* pSpellComp = pGameState->GetSpellCast(ctx.idCaster);

    if (ctx.source.eType == ESpellSourceType::SPELL) {
        pSpellComp->vecSpellSlots[ctx.source.nIndex].fCooldownRemaining = ctx.abilityData.fCooldown;
        pGameState->EmitEvent(CCooldownStartedEvent(ctx.idCaster, ctx.source.nIndex, ctx.abilityData.fCooldown));
    }

    if (ctx.source.eType == ESpellSourceType::ITEM) {
        pGameState->EmitEvent(CItemUsedEvent(ctx));
    }
}

void CSpellSystem::OnAttackIntention(CServerGameState* pGameState, const CAttackIntentionEvent& evt) {
    SpellCastComponent_t* pSpellComp = pGameState->GetSpellCast(evt.idUnit);

    if(pSpellComp == nullptr) {
        return;
    }

    pSpellComp->optCurrentCast.reset();
}


void CSpellSystem::OnDeath(CServerGameState* pGameState, const CDeathEvent& evt) {
    SpellCastComponent_t* pSpellComp = pGameState->GetSpellCast(evt.idTarget);

    if(pSpellComp == nullptr) {
        return;
    }

    pSpellComp->optCurrentCast.reset();
}

void CSpellSystem::OnUseEntity(CServerGameState* pGameState, const CUseEntityEvent& evt) {
    InventoryComponent_t* pInventory = pGameState->GetInventory(evt.idUser);

    if (pInventory == nullptr) {
        Logger::FormatErr("Unit %d attempting to use item - has no inventory", evt.idUser);
        return;
    }

    if (pInventory->vecEntitiesInInventory.size() <= evt.nIndex) {
        Logger::FormatErr("Unit %d attempting to use item - has no inventory", evt.idUser);
        return;
    }

    UnitId idEntity = pInventory->vecEntitiesInInventory.at(evt.nIndex);
    UseableComponent_t* pUseable = pGameState->GetUseable(idEntity);

    SpellCastContext_t context {
        .idCaster = evt.idUser,
        .vec2Target = {evt.x, evt.y},
        .abilityData = pUseable->abilityData
    };
    context.source.eType = ESpellSourceType::ITEM;
    context.source.nIndex = evt.nIndex;

    TryCastSpell(pGameState, context);
}


void CSpellSystem::OnRespawn(CServerGameState* pGameState, const CRespawnEvent& evt) {
    for (auto& [id, spell] : pGameState->GetAllSpellCast()) {
        spell.optCurrentCast = std::nullopt;
        for (SpellSlot_t& spellSlot : spell.vecSpellSlots) {
            spellSlot.fCooldownRemaining = 0.0f;
        }
    }
}