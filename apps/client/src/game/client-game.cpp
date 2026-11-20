#include "client-game.h"

#include "./events/events.h"
#include "systems/animation-system.h"
#include "systems/particle-system.h"
#include "systems/health-system.h"

void CClientGame::Start(CGameData gameData, NavMesh* pNavMesh, CClientAssetManager* clientAssetManager, IClientStateHandler* handler, AudioSystem* pAudioSystem) {
    assetManager_ = clientAssetManager;
    handler_ = handler;
    m_gameState.data = gameData;
    NavigationMap* pMap = new NavigationMap();
    pMap->m_pMesh = pNavMesh;
    m_gameState.SetNavMap(pMap);
    m_uCurrentTick = 0;
    m_iTeam1Score = 0;
    m_iTeam2Score = 0;
    m_fRenderTick = 0;

    m_gameState.AddSystem(pAudioSystem);
    m_gameState.AddSystem(new CAnimationSystem(handler->GetAssetManager()));
    m_gameState.AddSystem(new CParticleSystem(handler->GetAssetManager()));
    m_gameState.AddSystem(new CHealthSystem(handler->GetAssetManager()));
}

void CClientGame::Input(const std::vector<uint8_t>& data) {
    if (ticks.empty()) {
        ticks.push_back({});
    }
    ticks.back().Data.push_back(data);
}

void CClientGame::Frame(float dt) {
    for(IGameSystem<CClientGameState>* pSystem : m_gameState.m_vecGameSystems) {
        pSystem->Update(&m_gameState, dt);
    }

    int nCurrentFrom = std::floor(m_fRenderTick);
    m_fRenderTick += dt / TICKRATE;
    int nNextFrom = std::floor(m_fRenderTick);

    if ((nNextFrom - nCurrentFrom) < 1.0f) {
        return;
    }

    if ((nNextFrom - nCurrentFrom) > 2.0f) {
        return;
    }

    int nTo = nCurrentFrom;
    nCurrentFrom = nNextFrom;

    // === Tick simulation logic ===
    // I am trying to do the thing that some valve dev or other talked about in the past - interpolate between world snapshots
    // So I am saving whatever packets I am getting to whatever frame the server says it's working on at the moment.
    // Now I need to interpolate from a while back towards the current packet.
    // I guess the difficulty is never running past our current frame, and not falling behind, and not getting out of order...
    // Right now I want to try to interpolate between 2 frames - one that is 2 frames back and the most recent completed frame.
    // My hope is that I will never need to interpolate to the current frame.
    // But I don't think that's realistic.
    // So here we go now.
    if (ticks.size() <= 2) {
        // we do not yet have 2 ticks to simulate
        // TODO
        // m_fCurrentFrameDelta = 0;
        // current_tick_ = 0;
        Logger::Msg("Waiting for enough frames to start simulating");
        // return;
    }
    if (ticks.size() - 1< nTo) {
        // we do not yet have 2 ticks to simulate
        // TODO
        // m_fCurrentFrameDelta = 0;
        // current_tick_ = 0;
        Logger::Msg("Waiting for enough frames to continue simulating");
        return;
    }

    game_tick_t tick = ticks[nTo];
    
    // ignore tick packet header pls
    int offset = sizeof(packet_header_t);
    packet_header_t header{};

    for(std::vector<uint8_t> vecData : tick.Data) {
        std::memcpy(&header, vecData.data(), sizeof(header));
        if(header.type == PacketType::UNITSPAWN){
            SpawnPacket spawn{};
            spawn.Read(&vecData);
            SpawnUnit(spawn.unit, spawn.strEntId, spawn.team, Vector3{ spawn.x, spawn.y, spawn.z });
            continue;
        }
        if(header.type == PacketType::UNITIDLE){
            UnitIdlePacket idle{};
            idle.Read(&vecData);

            if(MovementComponent_t* pMoveComp = m_gameState.GetMovement(idle.unit)) {
                pMoveComp->vec3Target = Vector3::ZERO;
                pMoveComp->bIsMoving = false;
            }

            if(TransformComponent_t* pTransformComp = m_gameState.GetTransform(idle.unit)) {
                /*
                pTransformComp->vec3PrevPosition = pTransformComp->vec3Position;
                pTransformComp->vec3Position.x = idle.x;
                pTransformComp->vec3Position.y = idle.y;
                pTransformComp->vec3Position.z = idle.z;
                // go->rotation.y = go->rotation.y + (idle.r - go->rotation.y) * diff;
                pTransformComp->vec3Rotation.y = idle.r; // this actually looks less fucked for now :O
                */

            }

            if(AttackComponent_t* pAttackComponent = m_gameState.GetAttack(idle.unit)) {
                pAttackComponent->bIsAttacking = false;
            }

            if(SpellCastComponent_t* pSpellCastComponent = m_gameState.GetSpellCast(idle.unit)) {
                pSpellCastComponent->bIsCasting = false;
            }

            CEntityIdleEvent idleEvt = CEntityIdleEvent();
            idleEvt.idUnit = idle.unit;
            m_gameState.EmitEvent(idleEvt);
            continue;
        }
        if(header.type == PacketType::UNITMOVE){
            UnitMovePacket move{};
            move.Read(&vecData);

            // TODO events?
            if(AttackComponent_t* pAttackComponent = m_gameState.GetAttack(move.unit)) {
                pAttackComponent->bIsAttacking = false;
            }

            if(SpellCastComponent_t* pSpellCastComponent = m_gameState.GetSpellCast(move.unit)) {
                pSpellCastComponent->bIsCasting = false;
            }

            TransformComponent_t* transform = m_gameState.GetTransform(move.unit);
            transform->vec3PrevPosition = transform->vec3Position;
            transform->vec3PrevRotation.y = transform->vec3Rotation.y;
            transform->vec3Position = Vector3(move.x, move.y, move.z);
            transform->vec3Rotation.y = move.r;

            continue;
        }
        if(header.type == PacketType::UNITDESPAWN){
            DespawnPacket pck;
            pck.Read(&vecData);
            m_gameState.DeleteUnit(pck.unit);
            continue;
        }
        if(header.type == PacketType::PCK_STATS){
            UnitStatsPacket stats{};
            stats.Read(&vecData);
            CStatsEvent statsEvent = CStatsEvent();
            statsEvent.idUnit = stats.unit;
            statsEvent.nHealth = stats.health;
            statsEvent.nMaxHealth = stats.max_health;

            m_gameState.EmitEvent(statsEvent);
            continue;
        }
        if(header.type == PacketType::PCK_SPELL_COOLDOWN){
            CooldownPacket cd{};
            cd.Read(&vecData);

            if (cd.unit != my_unit_id_) {
                continue;
            }

            cooldowns[cd.spell_slot] = cd.cooldown;
            total_cooldowns[cd.spell_slot] = cd.total_cooldown;
            continue;
        }
        if(header.type == PacketType::PCK_PLAY_PARTICLE){
            /*
            PlayParticlePacket part{};
            part.Read(&vecData);

            ParticleEffect* particle_system = ParticleEffect::Load(part.particle, assetManager_);

            if (part.unit != UNIT_ID_NONE) {
                particle_system->Attach(part.unit);
            }
            else {
                particle_system->position.x = part.x;
                particle_system->position.y = 0;
                particle_system->position.z = part.y;
            }

            continue;
            */

        }
        if(header.type == PacketType::PCK_ATTACK_START){
            AttackStartPacket pck{};
            pck.Read(&vecData);

            if(AttackComponent_t* pAttackComponent = m_gameState.GetAttack(pck.content.unit)) {
                pAttackComponent->bIsAttacking = true;
            }

            if(MovementComponent_t* pMoveComp = m_gameState.GetMovement(pck.content.unit)) {
                pMoveComp->vec3Target = Vector3::ZERO;
                pMoveComp->bIsMoving = false;
            }

            if(TransformComponent_t* transform = m_gameState.GetTransform(pck.content.unit)) {
                if(TransformComponent_t* targetTransform = m_gameState.GetTransform(pck.content.target)) {
                    transform->vec3Rotation.y = CalculateAngle({transform->vec3Position.x, transform->vec3Position.z}, {targetTransform->vec3Position.x, targetTransform->vec3Position.z});
                }
            }
            

            CAttackStartEvent attackEvt = CAttackStartEvent();
            attackEvt.idUnit = pck.content.unit;
            m_gameState.EmitEvent(attackEvt);
            continue;
        }
        if(header.type == PacketType::SCORE_UPDATE_PACKET){
            ScoreUpdatePacket pck{};
            pck.Read(&vecData);

            m_iTeam1Score = pck.usTeam1Score;
            m_iTeam2Score = pck.usTeam2Score;
            continue;
        }

        if(header.type == PacketType::PCK_ATTACK_FINISHED) {
            CAttackFinishedPacket pck{};
            pck.Read(&vecData);
            
            if(AttackComponent_t* pAttackComponent = m_gameState.GetAttack(pck.content.unit)) {
                pAttackComponent->bIsAttacking = false;
            }
            CAttackFinishedEvent attackEvt = CAttackFinishedEvent();
            attackEvt.idUnit = pck.content.unit;
            m_gameState.EmitEvent(attackEvt);
            continue;
        }

        if(header.type == PacketType::UNITMOVE_INTENTION) {
            UnitMoveIntentionPacket move{};
            move.Read(&vecData);

            MovementComponent_t* pMovementComponent = m_gameState.GetMovement(move.unit);
            TransformComponent_t* pTransform = m_gameState.GetTransform(move.unit);
            if(pMovementComponent == nullptr || pTransform == nullptr) {
                Logger::FormatErr("Received unit move intention for unit %u which has no move component", move.unit);
                continue;
            }
            Vector3 vec3NewTarget = { move.x, 0, move.z };
            if((pTransform->vec3Position - vec3NewTarget).Length() < 1) {
                pMovementComponent->vec3Target = Vector3::ZERO;
                pMovementComponent->bIsMoving = false;
                continue;
            }

            if(pMovementComponent->vec3Target == vec3NewTarget) {
                continue;
            }

            pMovementComponent->vec3Target = vec3NewTarget;
            pMovementComponent->bIsMoving = true;

            CMoveIntentionEvent evt;
            evt.idUnit = move.unit;
            m_gameState.EmitEvent(evt);
            continue;
        }

        if(header.type == PacketType::PCK_SPELL_CAST_START) {
            SpellCastStartPacket pck;
            pck.Read(&vecData);


            if(TransformComponent_t* pTransform = m_gameState.GetTransform(pck.unit)) {
                if(TransformComponent_t* pTarget = m_gameState.GetTransform(pck.idTarget)) {
                    pTransform->vec3Rotation.y = CalculateAngle({pTransform->vec3Position.x, pTransform->vec3Position.z}, {pTarget->vec3Position.x, pTarget->vec3Position.z});
                }
            }

            if(SpellCastComponent_t* pSpellCastComponent = m_gameState.GetSpellCast(pck.unit)) {
                pSpellCastComponent->bIsCasting = false;
            }

            if(MovementComponent_t* pMoveComp = m_gameState.GetMovement(pck.unit)) {
                pMoveComp->vec3Target = Vector3::ZERO;
                pMoveComp->bIsMoving = false;
            }

            CSpellCastStartEvent startEvent = CSpellCastStartEvent();
            startEvent.idUnit = pck.unit;
            startEvent.strSpellId = "";
            m_gameState.EmitEvent(startEvent);
            continue;
        }

        if(header.type == PacketType::PCK_SPELL_HIT) {
            SpellHitPacket pck;
            pck.Read(&vecData);

            CSpellHitEvent hitEvent = CSpellHitEvent();
            hitEvent.idUnit = pck.unit;
            hitEvent.strSpellId = pck.spell;
            m_gameState.EmitEvent(hitEvent);
            continue;
        }

        if(header.type == PacketType::PCK_UNIT_DEATH) {
            CUnitDeathPacket pck;
            pck.Read(&vecData);

            if(AttackComponent_t* pAttackComponent = m_gameState.GetAttack(pck.idUnit)) {
                pAttackComponent->bIsAttacking = false;
            }
            if(SpellCastComponent_t* pSpellCastComponent = m_gameState.GetSpellCast(pck.idUnit)) {
                pSpellCastComponent->bIsCasting = false;
            }

            if(HealthComponent_t* pHealth = m_gameState.GetHealth(pck.idUnit)) {
                pHealth->nHealth = 0.0f;
            }

            CEntityDeathEvent deathEvent = CEntityDeathEvent();
            deathEvent.idUnit = pck.idUnit;
            m_gameState.EmitEvent(deathEvent);
            continue;
        }

        if(header.type == PacketType::PCK_UNIT_RESPAWN) {
            CUnitRespawnPacket pck;
            pck.Read(&vecData);
            
            if(AttackComponent_t* pAttackComponent = m_gameState.GetAttack(pck.idUnit)) {
                pAttackComponent->bIsAttacking = false;
            }
            if(SpellCastComponent_t* pSpellCastComponent = m_gameState.GetSpellCast(pck.idUnit)) {
                pSpellCastComponent->bIsCasting = false;
            }

            if(HealthComponent_t* pHealthComponent = m_gameState.GetHealth(pck.idUnit)) {
                pHealthComponent->nHealth = pHealthComponent->nMaxHealth;
                pHealthComponent->bIsDead = false;
            }

            CEntityRespawnEvent respawnEvent = CEntityRespawnEvent();
            respawnEvent.idUnit = pck.idUnit;
            m_gameState.EmitEvent(respawnEvent);
            continue;
        }

        if(header.type == PacketType::PCK_PICKED_UP_ENTITY) {
            CPickedUpEntityPacket pck;
            pck.Read(&vecData);

            InventoryComponent_t* pInv = m_gameState.GetInventory(pck.idUnit);
            if(pInv != nullptr) {
                pInv = m_gameState.AddInventory(pck.idUnit);
                Logger::FormatErr("Added unit %lld to inventory of unit %lld", pck.idPickedUpUnit, pck.idUnit);
            }

            pInv->vecEntitiesInInventory.push_back(pck.idPickedUpUnit);
            DespawnUnit(pck.idPickedUpUnit);
            continue;
        }

        if (header.type == PacketType::PCK_REMOVE_ITEM) {
            CRemoveItemPacket pck;
            pck.Read(&vecData);

            InventoryComponent_t* pInv = m_gameState.GetInventory(pck.idUnit);

            if (pInv != nullptr) {
                pInv->vecEntitiesInInventory.erase(pInv->vecEntitiesInInventory.begin() + pck.nIndex);
            }

            continue;
        }

        if (header.type == PacketType::PCK_CLIENT_UNIT_ID) {
            UnitIdPacket pck;
            pck.Read(&vecData);
            unit_id_received_ = true;
            my_unit_id_ = pck.unit_id;
            continue;
        }

        Logger::FormatErr("Received unknown packet type %d", header.type);
    }
}

CClientGameState* CClientGame::GetState() {
    return &m_gameState;
}


uint64_t CClientGame::GetCurrentTick() {
    return m_uCurrentTick;
}

float CClientGame::GetRenderTick() {
    return m_fRenderTick;
}


void CClientGame::IncrementTick() {
    game_tick_t tick;
    tick.received = Util::GetSystemTime();
    ticks.push_back(tick);
    m_uCurrentTick++;
}

Vector3 CClientGame::GetLerpedPos(UnitId id, float frac) {
    TransformComponent_t* pTransform = m_gameState.GetTransform(id);

    if (!pTransform) {
        return Vector3::ZERO;
    }

    float l = (pTransform->vec3Position - pTransform->vec3PrevPosition).Length();
    float dl = l * frac;
    return pTransform->vec3PrevPosition + (pTransform->vec3Position - pTransform->vec3PrevPosition).ScaleToLength(dl);
}

void CClientGame::SpawnUnit(uint64_t unitId) {
    SpawnUnit(unitId, "", Team::TEAM_1, Vector3(0, 0, 0));
}

void CClientGame::SpawnUnit(UnitId entId, std::string entityId, Team team, Vector3 pos) {
        if(m_gameState.GetRenderable(entId)) {
            // TODO do not double spawn
            return;
        }

    if(entId == my_unit_id_) {
        const CCharacterData entityData = m_gameState.data.mapCharacterData.at(entityId);
        for(int i = 0; i < 4; i++) {
            auto abilityMapIt = entityData.mapAbilityIds.find(i);
            if(abilityMapIt == entityData.mapAbilityIds.end()) {
                m_vecAbilities[i] = {
                    .strName = "",
                    .hIcon = assetManager_->GetBitmapImage("empty-ability-slot"),
                    .eTargetType = EAbilityTargetType::UNIT,
                };
                continue;
            }

            std::string abilityId = entityData.mapAbilityIds.at(i);
            const CAbilityData& abilityData = assetManager_->GetGameData().mapAbilityData.at(abilityId);
            m_vecAbilities[i] = {
                .strName = abilityData.strName,
                .hIcon = assetManager_->GetBitmapImage(abilityData.iconId),
                .eTargetType = abilityData.eTargetType,
            };
        }
    }

    auto entMapIt = m_gameState.data.mapCharacterData.find(entityId);

    if(entMapIt == m_gameState.data.mapCharacterData.end()) {
        Logger::FormatMsg("Attempt to spawn unknown unit type %s", entityId);
        return;
    }

    const CCharacterData& entData = entMapIt->second;

    m_gameState.AddRenderable(entId)->strRenderable = entData.modelId;
    
    m_gameState.AddTeam(entId)->eTeam = team;

    if(entData.optHealthData) {
        HealthComponent_t* health = m_gameState.AddHealth(entId);
        health->nMaxHealth = entData.optHealthData.value().nMaxHealth;
        health->nHealth = health->nMaxHealth;
        health->bIsDead = false;
    }

    if(entData.optTransformData) {
        TransformComponent_t* transform = m_gameState.AddTransform(entId);
        transform->vec3Position = pos;
        transform->vec3Rotation = {0, 0, 0};
    }

    if(entData.optMovementData) {
        MovementComponent_t* movement = m_gameState.AddMovement(entId);
        movement->vec3Target = pos;
        movement->fSpeed = entData.optMovementData.value().nSpeed;
    }

    if(entData.optTargetableData) {
        m_gameState.AddTargetable(entId);
    }

    if(entData.optAudioData) {
        AudioEmitterComponent_t* audio = m_gameState.AddAudioEmitter(entId);
        audio->hEmitter = handler_->GetAudioEngine()->CreateEmitter(pos);
    }

    if(m_gameState.data.mapModelData.find(entData.modelId) != m_gameState.data.mapModelData.end()
        && !m_gameState.data.mapModelData.at(entData.modelId).mapAnimations.empty()) {
        AnimationComponent_t* animation = m_gameState.AddAnimation(entId);
        animation->m_strAnimationName = "idle";
        animation->m_bLoop = true;
        animation->m_fAnimationTime = 0.0f;
    }

    // TODO do we need these here
    if(entData.optNavigationData) {}
    if(entData.optNetworkData) {}
    if(entData.optIntentData) {}
    if(entData.optPickupableData) {
        m_gameState.AddPickupable(entId);
    }
    if(entData.optUseableData) {
        UseableComponent_t* pUseable = m_gameState.AddUseable(entId);
        pUseable->nUses = entData.optUseableData.value().nUses;
        pUseable->strAbilityId = entData.optUseableData.value().strAbilityId;
    }
    if(entData.optInventoryData) {
        m_gameState.AddInventory(entId);
    }

    // TODO need to figure out if it's a player controlled unit or no
    // go->has_title = false;

    Logger::FormatMsg("Spawned new unit %d from template %s at <%f, %f, %f>", entId, entityId.c_str(), pos.x, pos.y, pos.z);
}

void CClientGame::DespawnUnit(uint64_t unitId) {
    // TODO
    if(m_gameState.GetRenderable(unitId)) {
        m_gameState.RemoveRenderable(unitId);
    }
    if(m_gameState.GetTransform(unitId)) {
        m_gameState.RemoveTransform(unitId);
    }
}