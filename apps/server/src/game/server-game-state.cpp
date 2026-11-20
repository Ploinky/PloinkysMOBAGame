#include "server-game-state.h"

#include "../GameObject.h"

void CServerGameState::SetNavMap(NavigationMap* pNavMap) {
    m_pNavMap = pNavMap;
}

NavigationMap* CServerGameState::GetNavMap() const {
    return m_pNavMap;
}

UnitId CServerGameState::CreateEntity() {
    return CurrentUnitId++;
}

UnitId CServerGameState::SpawnUnit(const CGameData& gameData, std::string strId) {
    return SpawnUnit(gameData, strId, {0, 0});
}

UnitId CServerGameState::SpawnUnit(const CGameData& gameData, std::string strId, Vector2 vec2Pos) {
    CCharacterData entityData = gameData.mapCharacterData.at(strId);

    UnitId id = CurrentUnitId++;

    // ==================== CHARACTER COMPONENT ====================
    AddCharacter(id, CharacterComponent_t { entityData.strId });

    // ==================== SPELL CAST COMPONENT ====================
    if(!entityData.mapAbilityIds.empty()) {
        SpellCastComponent_t* spellComp = AddSpellCast(id);

        for(auto it : entityData.mapAbilityIds) {
            if(spellComp->vecSpellSlots.size() < it.first + 1) {
                spellComp->vecSpellSlots.resize(it.first + 1);
            }

            SpellSlot_t spellSlot{};
            spellSlot.data = gameData.mapAbilityData.at(it.second);
            spellSlot.fCooldownRemaining = 0.0f;
            spellSlot.level = 0.0f;
            GetSpellCast(id)->vecSpellSlots[it.first] = spellSlot;
        }
    }

    // ==================== TRANSFORM COMPONENT ====================
    if(entityData.optTransformData.has_value()) {
        TransformComponent_t* pTransform = AddTransform(id);
        pTransform->SetPosition({vec2Pos.x, 0, vec2Pos.y});
        // TODO read out collision radius
    }

    // ==================== NETWORK COMPONENT ====================
    if(entityData.optNetworkData.has_value()) {
        NetworkComponent_t* netComp = AddNetwork(id);
        netComp->SetSyncMovement(entityData.optNetworkData.value().bSyncMovement);
    }

    // ==================== MOVEMENT COMPONENT ====================
    if(entityData.optMovementData.has_value()) {
        MovementComponent_t* moveComp = AddMovement(id);
        moveComp->fSpeed = entityData.optMovementData.value().nSpeed;
    }

    // ==================== HEALTH COMPONENT ====================
    if(entityData.optHealthData.has_value()) {
        HealthComponent_t* healthComp = AddHealth(id);
        healthComp->nMaxHealth = entityData.optHealthData.value().nMaxHealth;
        healthComp->nHealth = healthComp->nMaxHealth;
    }

    // ==================== NAVIGATION COMPONENT ====================
    if(entityData.optNavigationData.has_value()) {
        NavigationComponent_t* pNav = AddNavigation(id);
        pNav->nCollisionRadius = entityData.optNavigationData.value().nCollisionRadius;

        if (TransformComponent_t* pTransform = GetTransform(id)) {
            pNav->hBlocker = m_pNavMap->AddBlocker(pTransform->GetPosition().x, pTransform->GetPosition().z, pNav->nCollisionRadius);
        } else {
            pNav->hBlocker = INVALID_HANDLE;
        }
    }

    // ==================== INTENT COMPONENT ====================
    if(entityData.optIntentData.has_value()) {
        IntentComponent_t* pIntent = AddIntent(id);
        pIntent->eType = EIntentType::NONE;
    }

    if(entityData.optPickupableData.has_value()) {
        AddPickupable(id);
    }

    if(entityData.optUseableData.has_value()) {
        UseableComponent_t* pUseableComponent = AddUseable(id);
        pUseableComponent->nUses = entityData.optUseableData.value().nUses;
        pUseableComponent->abilityData = gameData.mapAbilityData.at(entityData.optUseableData.value().strAbilityId);
    }

    if(entityData.optInventoryData.has_value()) {
        AddInventory(id);
    }

    if(entityData.optAIData.has_value()) {
        AiComponent_t* pAi = AddAi(id);

        if(entityData.optAIData.value().idType == "minion") {
            pAi->eType = EAiType::MINION;
        } else {
            pAi->eType = EAiType::MINION;
        }

        pAi->vecWaypoints.push_back({1200, 0, -750});
    }

    if (entityData.optMissileData.has_value()) {
        MissileComponent_t* pMissile = AddMissile(id);
        pMissile->vec3Target = entityData.optMissileData.value().vec3Target;
        pMissile->nMaxDistance = entityData.optMissileData.value().nMaxDistance;
    }

    return id;
}

std::vector<UnitId> CServerGameState::GetUnitsInAra(Vector2 point, float radius) {
    std::vector<UnitId> vecUnitsInArea;

    for (auto& [id, transform] : GetAllTransform()) {
        if ((Vector2(transform.GetPosition().x, transform.GetPosition().z) - point).Length() <= radius) {
            vecUnitsInArea.push_back(id);
        }
    }

    return vecUnitsInArea;
}


void CServerGameState::DeleteEntity(UnitId id) {
    RemoveMovement(id);
    RemoveCharacter(id);
    RemoveDevice(id);
    RemoveTransform(id);
    RemoveNetwork(id);
    RemoveHealth(id);
    RemoveTeam(id);
    RemoveInventory(id);
    RemoveIntent(id);
    RemoveAi(id);
    RemoveNavigation(id);
    RemoveBasicAttack(id);
    RemovePickupable(id);
    RemoveRespawn(id);
    RemoveSpellCast(id);
    RemoveUseable(id);
    RemoveMissile(id);
}