#include "Game.h"

#include <common/PMG_Common.h>
#include "Renderer.h"
#include "Camera.h"
#include "ParticleEffect.h"
#include "ParticleEmitter.h"
#include "MainMenu.h"
#include "../Resources/resource.h"
#include "game/components/components.h"
#include "game/systems/animation-system.h"
#include "game/systems/particle-system.h"
#include "game/systems/health-system.h"

Game::Game(ClientNetworkManager* server, IClientStateHandler* handler, int width, int height) : IClientState(handler, width, height) {
    // Initialize navigation mesh for selected map
    // TODO probably need to get this from a loading / connecting state
    // TODO load more intelligently
    m_map = handler->GetAssetManager()->GetGameData().mapMapData.at("map1");
    m_navMesh = new NavMesh();
    m_navMesh->LoadFromData(handler->GetAssetManager()->LoadPlainFile(m_map.navMeshDataFile));

    // NetworkManager is persistent from the lobby scene
    net_manager_ = server;

    // Register network packets, the fuck...
    std::function<void(std::vector<uint8_t>)> addToPacket = [this](std::vector<uint8_t> data) { m_game.Input(data); };
    packet_manager = NetworkHandlerManager<PacketType, std::function<void(std::vector<uint8_t>)>>();
    packet_manager.RegisterHandler(PacketType::PCK_ATTACK_FINISHED, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_CLIENT_UNIT_ID, addToPacket);
    packet_manager.RegisterHandler(PacketType::GAME_TICK, [this](std::vector<uint8_t> data) { m_game.IncrementTick(); });
    packet_manager.RegisterHandler(PacketType::PCK_ATTACK_START, addToPacket);
    packet_manager.RegisterHandler(PacketType::UNITSPAWN, addToPacket);
    packet_manager.RegisterHandler(PacketType::UNITMOVE, addToPacket);
    packet_manager.RegisterHandler(PacketType::UNITIDLE, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_PLAY_PARTICLE, addToPacket);
    packet_manager.RegisterHandler(PacketType::UNITDESPAWN, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_STATS, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_SPELL_COOLDOWN, addToPacket);
    packet_manager.RegisterHandler(PacketType::SCORE_UPDATE_PACKET, addToPacket);
    packet_manager.RegisterHandler(PacketType::GAME_END_PACKET, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_TEAM_WIN, [this](std::vector<uint8_t> data) {
        CTeamWinPacket pck = CTeamWinPacket();
        pck.Read(&data);
        m_eWinningTeam = pck.eTeam;
        m_bGameHasEnded = true;
    });
    packet_manager.RegisterHandler(PacketType::ROUND_END_PACKET, [this](std::vector<uint8_t> data) {
        CRoundEndPacket pck = CRoundEndPacket();
        pck.Read(&data);
        m_eRoundWinningTeam = pck.eWinner;
        m_bRoundHasEnded = true;
    });
    packet_manager.RegisterHandler(PacketType::ROUND_RESET_PACKET, [this](std::vector<uint8_t> data) {
        CRoundResetPacket pck = CRoundResetPacket();
        pck.Read(&data);
        m_eRoundWinningTeam = Team::NEUTRAL;
        m_bRoundHasEnded = false;
    });
    packet_manager.RegisterHandler(PacketType::UNITMOVE_INTENTION, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_SPELL_CAST_START, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_SPELL_HIT, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_UNIT_DEATH, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_UNIT_RESPAWN, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_PICKED_UP_ENTITY, addToPacket);
    packet_manager.RegisterHandler(PacketType::PCK_REMOVE_ITEM, addToPacket);

    // Let the network manager know about our new packet handler
    net_manager_->Initialize(&packet_manager);

    this->assetManager_ = handler->GetAssetManager();
    this->renderer = handler->GetRenderer();

    m_bGameHasEnded = false;

    // TODO
    m_pAudioSystem = new AudioSystem(handler->GetAudioEngine(), handler->GetAssetManager());
    m_hGenericIcon = handler->GetAssetManager()->GetBitmapImage("ability-icon", "assets/persons/shared/ability-icon.bmp");
    m_hThunderstrikeSound = handler->GetAssetManager()->LoadSound("thunderstrike", "assets/characters/stormcaller/abilities/thunderstrike.wav");
    m_hStormcallerAttack = handler->GetAssetManager()->LoadSound("attack", "assets/characters/stormcaller/attack.wav");

    m_playerInput = {
        .bKeyScrollLeft = false,
        .bKeyScrollRight = false,
        .bKeyScrollUp = false,
        .bKeyScrollDown = false,
        .bFocusUnit = false
    };

    m_game.Start(assetManager_->GetGameData(), m_navMesh, assetManager_, handler, m_pAudioSystem);
}

Game::~Game() {
    /*
    net_manager_->Close();

    if (net_manager_->IsConnected()) {
        net_manager_->Close();
    }
    */

}

void Game::CharTyped(uint32_t ch) {

}

void Game::KeyPressed(uint32_t key) {
    m_keys[key] = true;
}

void Game::KeyReleased(uint32_t key) {
    m_keys[key] = false;
}

void Game::MouseButtonPressed(int button) {
    m_mouseButtons[button] = true;
}

void Game::MouseButtonReleased(int button) {
    m_mouseButtons[button] = false;
}

void Game::MouseMoved(int screenX, int screenY) {
    m_mousePos[0] = screenX;
    m_mousePos[1] = screenY;

    UnitId idUnitUnderCursor = UNIT_ID_NONE;
	float hp = static_cast<float>(M_PI / 180.0);
	Ray ray = renderer->m_camera.CameraRay({ static_cast<float>(screenX), static_cast<float>(screenY) }, windowWidth_, (float)windowHeight_);

    for(const auto& [id, pTransform] : m_game.GetState()->GetAllTransform()) {
        Capsule_t capsule = Capsule_t {
            .vec3Start = Vector3(pTransform.vec3Position.x, 0, pTransform.vec3Position.z),
            .vec3End = Vector3(pTransform.vec3Position.x, 200, pTransform.vec3Position.z),
            .fRadius = 50,
        };

		if (TestCollision(ray, capsule)) {
			// TODO does this work for multiple objects right behind each other?
			idUnitUnderCursor = id;
			break;
		}
    }

    if(idUnitUnderCursor != UNIT_ID_NONE && idUnitUnderCursor != m_game.my_unit_id_ && m_game.GetState()->GetTargetable(idUnitUnderCursor)) {
        handler_->RequestCursor(CursorId::ATTACK_MOVE);
    } else if(idUnitUnderCursor != UNIT_ID_NONE && m_game.GetState()->GetPickupable(idUnitUnderCursor)) {
        handler_->RequestCursor(CursorId::BUTTON_HOVER);
    } else {
        handler_->RequestCursor(CursorId::DEFAULT);
    }

}

void Game::Update(float dt) {
    if (!net_manager_->IsConnected()) {
        net_manager_->CheckConnected();
        return;
    }

    m_fRefreshPing -= dt;
    if (m_fRefreshPing < 0) {
        m_fRefreshPing = 1000;
        m_nPing = net_manager_->GetPing();
        m_nLag = 0; // TODO ticks.size() - m_game.GetCurrentTick();
    }

    int keysX = m_playerInput.bKeyScrollRight - m_playerInput.bKeyScrollLeft;
    int mouseX = (m_mousePos[0] >= (short)windowWidth_ - 1) - (m_mousePos[0] == 0);
    int keysZ = m_playerInput.bKeyScrollDown - m_playerInput.bKeyScrollUp;
    int mouseZ = (m_mousePos[1] >= (short)windowHeight_ - 1) - (m_mousePos[1] == 0);

    m_camDir[0] = keysX + mouseX;
    m_camDir[1] = keysZ + mouseZ;

    if (m_mouseButtons[2]) {
        m_mouseClicked[0] = m_mousePos[0];
        m_mouseClicked[1] = m_mousePos[1];
        m_mouseClicked[2] = 1;
    }

    // TODO EXTRACT

    UnitId idUnitUnderCursor = UNIT_ID_NONE;
	float hp = static_cast<float>(M_PI / 180.0);
	Ray ray = renderer->m_camera.CameraRay({ static_cast<float>(m_mousePos[0]), static_cast<float>(m_mousePos[1]) }, windowWidth_, (float)windowHeight_);

    for(const auto& [id, pTransform] : m_game.GetState()->GetAllTransform()) {
        Capsule_t capsule = Capsule_t {
            .vec3Start = Vector3(pTransform.vec3Position.x, 0, pTransform.vec3Position.z),
            .vec3End = Vector3(pTransform.vec3Position.x, 200, pTransform.vec3Position.z),
            .fRadius = 50,
        };

		if (TestCollision(ray, capsule)) {
			// TODO does this work for multiple objects right behind each other?
			idUnitUnderCursor = id;
			break;
		}
    }

    if (m_keys['q']) {
        switch(m_game.m_vecAbilities[0].eTargetType) {
            case EAbilityTargetType::UNIT:
                if (idUnitUnderCursor != UNIT_ID_NONE) {
                    CastTargetCommandPacket cmd = CastTargetCommandPacket();
                    cmd.spell_slot = 0;
                    cmd.target = idUnitUnderCursor;
                    net_manager_->SendPacket(&cmd);
                }
                break;
            default:
                float x, y;
                TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);
                
                CastCommandPacket cast = CastCommandPacket();
                cast.spell_slot = 0;
                cast.x = x;
                cast.y = 0;
                cast.z = y;
                net_manager_->SendPacket(&cast);
                break;
        }
    }

    if (m_keys['w']) {
		if (idUnitUnderCursor != UNIT_ID_NONE) {
			CastTargetCommandPacket cmd = CastTargetCommandPacket();
			cmd.spell_slot = 1;
			cmd.target = idUnitUnderCursor;
			net_manager_->SendPacket(&cmd);
		}
    }

    if (m_keys['e']) {
        float x, y;
        TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);

        CastCommandPacket cast = CastCommandPacket();
        cast.spell_slot = 2;
        cast.x = x;
        cast.y = 0;
        cast.z = y;
        net_manager_->SendPacket(&cast);
    }

    if (m_keys['r']) {
		if (idUnitUnderCursor != UNIT_ID_NONE) {
			CastTargetCommandPacket cmd = CastTargetCommandPacket();
			cmd.spell_slot = 3;
			cmd.target = idUnitUnderCursor;
			net_manager_->SendPacket(&cmd);
		}
    }

    for (int i = 0; i < 4; i++) {
        if (m_game.cooldowns[i] > 0) {
            m_game.cooldowns[i] -= dt;
        }
    }

    last_move = std::max(0.0, last_move - dt);

    if (!m_mouseButtons[2]) {
        last_move = 0;
    }

    if (last_move == 0 && m_mouseButtons[2] && m_mouseClicked[2] == 1) {
		if (idUnitUnderCursor != UNIT_ID_NONE && m_game.GetState()->GetHealth(idUnitUnderCursor) != nullptr) {
			last_move = 150;

			if (m_mouseButtons[2]) {
				AttackCommandPacket atk_pk = AttackCommandPacket();
				atk_pk.target_unit = idUnitUnderCursor;
				net_manager_->SendPacket(&atk_pk);
			}
		} else if (idUnitUnderCursor == UNIT_ID_NONE) {
            float x, y;
            TestIntersect(renderer, m_mouseClicked[0], m_mouseClicked[1], &x, &y);

            MoveCommandPacket mv = MoveCommandPacket();
            mv.x = x;
            mv.y = y;
            net_manager_->SendPacket(&mv);

            ParticleEffect* particle_system = ParticleEffect::Load("UI/MoveTo/move_to.pts", assetManager_);
            particle_system->position = { x, 0, y };
            m_vecGlobalParticles.push_back(particle_system);

            last_move = 150;
        }
    }

    // Network handling
    while (net_manager_->ReceivePacket()) {
    }

    m_game.Frame(dt);

    for(ParticleEffect* pEffect : m_vecGlobalParticles) {
        pEffect->Update(dt);
    }
    
    if(m_playerInput.bFocusUnit) {
        if (m_game.unit_id_received_) {
            // Snap to player
            if (TransformComponent_t* pTransform = m_game.GetState()->GetTransform(m_game.my_unit_id_)) {
                Vector3 vec3CamPos = m_game.GetLerpedPos(m_game.my_unit_id_, m_game.GetRenderTick() - std::floor(m_game.GetRenderTick()));
                m_camPos[0] = vec3CamPos.x;
                m_camPos[1] = 800.0f;
                m_camPos[2] = vec3CamPos.z + 533.0f;
            }
        }
        else {
            m_camPos[0] = 0;
            m_camPos[1] = 800.0f;
            m_camPos[2] = 0;
        }
    }

    std::erase_if(m_vecGlobalParticles, [](auto p) {
        if (p->destroy) {
            delete p;
            return true;
        }

        return false;
    });


    if (m_keys[' ']) {
    //    if (m_game.unit_id_received_) {
    //        // Snap to player
    //        GameObject* my_unit = GetGameObject(m_game.my_unit_id_);
    //        
    //        if (my_unit != nullptr) {
    //            m_camDir[0] = 0;
    //            m_camDir[1] = 0;
    //            m_camPos[0] = my_unit->position.x;
    //            m_camPos[1] = 1500.0f;
    //            m_camPos[2] = my_unit->position.z + 800.0f;
    //        }
    //    }
    //    else {
    //        m_camPos[0] = 0;
    //        m_camPos[2] = -1000;
    //    }

    }
    else {
        m_camPos[0] += m_camDir[0] * dt / 0.4;
        m_camPos[2] += m_camDir[1] * dt / 0.4;
    }

    // clamp camera position to avoid scrolling off map
    m_camPos[0] = std::min(std::max(m_camPos[0], m_map.camVolume.fLeft), m_map.camVolume.fRight);
    m_camPos[2] = std::max(std::min(m_camPos[2], m_map.camVolume.fFront), m_map.camVolume.fBack);

    m_pAudioSystem->SetListenerPosition({m_camPos[0], m_camPos[1], m_camPos[2]});
}

void Game::Render(CRenderer* renderer) {
    // ===== Loading Screen =====
    if (!net_manager_->IsConnected()) {
        renderer->RenderText(0, 0, 100, 100, "Connecting");
        return;
    }

    // Game Screen
    renderer->m_camera.position.x = m_camPos[0];
    renderer->m_camera.position.y = m_camPos[1];
    renderer->m_camera.position.z = m_camPos[2];

    if (m_game.GetState()->GetHealth(m_game.my_unit_id_) && m_game.GetState()->GetHealth(m_game.my_unit_id_)->bIsDead) {
        // desaturate
        PostProcess_t post;
        post.saturation = 0.2f;
        renderer->SetPostProcess(post);
    }

	renderer->DrawMap();
    renderer->Render(m_game.GetState(), m_game.GetRenderTick() - std::floor(m_game.GetRenderTick()));

    // ===============================================
    // probably should move this somewhere
    for(const ParticleEffect* pParticleEffect : m_vecGlobalParticles) {
        for(ParticleEmitter* pParticleEmitter : pParticleEffect->emitters_) {
            renderer->QueueParticle(pParticleEmitter);
        }
    }

    RenderGameUI(renderer);
}

void Game::RenderGameUI(CRenderer* renderer) {
    float frac = m_game.GetRenderTick() - std::floor(m_game.GetRenderTick());

    for (const auto& [id, health] : m_game.GetState()->GetAllHealth()) {
       double health_bar_height = 5;

        if(TransformComponent_t* pTransform = m_game.GetState()->GetTransform(id)) {
            Vector3 vec3WorldPos = m_game.GetLerpedPos(id, frac);
            Vector2 vec2Screen = renderer->m_camera.UnprojectWorldPoint({vec3WorldPos.x, vec3WorldPos.y + 110, vec3WorldPos.z}, windowWidth_, windowHeight_);
            double x = vec2Screen.x;
            double y = vec2Screen.y;
            
            float black[3] = { 0.0f, 0.0f, 0.0f };

            // TODO when to show title?
            if (const TitleComponent_t* titleComp = m_game.GetState()->GetTitle(id)) {
                renderer->RenderText(x - 50, y - 50, 100, 50, "Ploinky");
                renderer->FillRect(x - 71, y - 12, 20, 20, black);
                renderer->RenderText(x - 71, y - 12, 20, 20, "1");
                renderer->FillRect(x - 50, y - 10, 100, 15, black);
                health_bar_height = 15;
            }

            float color[3]{ 0, 1, 0 };

            if (m_game.GetState()->GetTeam(id)->eTeam == Team::TEAM_2) {
                color[0] = 1;
                color[1] = 0;
                color[2] = 0;
            }

            if (!m_game.GetState()->GetHealth(id)->bIsDead) {
                renderer->FillRect(x - 50, y - 10, ((float)health.nHealth / (float)health.nMaxHealth) * 100.0f, health_bar_height, color);
                renderer->DrawRect(x - 51, y - 11, 102, health_bar_height + 2, black);
            }
       }
    }

    int done_seconds = m_game.GetCurrentTick() / TICKRATE_HZ;
    int done_minutes = done_seconds / 60;
    done_seconds = done_seconds % 60;

    std::string time = "";

    if (done_minutes < 10) {
        time.append("0");
    }

    time.append(std::to_string(done_minutes)).append(":");

    if (done_seconds < 10) {
        time.append("0");
    }

    time.append(std::to_string(done_seconds));

    float black[3]{ 0, 0, 0 };
    renderer->FillRect(windowWidth_ / 2 - 50, 10, 100, 20, black);
    renderer->RenderText(windowWidth_ / 2 - 50, 10, 100, 20, time);

    if (!m_game.unit_id_received_) {
        return;
    }

    int y = windowHeight_ - 50;
    int x = windowWidth_ / 2 - 200;

    if(HealthComponent_t* pHealthComp = m_game.GetState()->GetHealth(m_game.my_unit_id_)) {
        int nPercentageHealth = (float)pHealthComp->nHealth / (float)pHealthComp->nMaxHealth * 400.0f;

        renderer->FillRect(x - 1, y - 1, 402, 27, black);

        float green[3]{ 0, 0.5, 0 };
        renderer->FillRect(x, y, nPercentageHealth, 25, green);

        renderer->RenderText(x, y, 400, 25, std::to_string(pHealthComp->nHealth).append("/").append(std::to_string(pHealthComp->nMaxHealth)).c_str());
    }

    float gray[3]{ 0.5, 0.5, 0.5 };

    if(m_game.unit_id_received_ && m_game.m_vecAbilities.size() == 4) {
        // Ability icons ?!
        y = windowHeight_ - 110;
        x = windowWidth_ / 2 - 115;

        renderer->DrawRect(x, y, 50, 50, black);
        renderer->DrawImage(x + 1, y + 1, 48, 48, m_game.m_vecAbilities.at(0).hIcon);
        if (m_game.cooldowns[0] != -1) {
            float cd_remaining = (float)m_game.cooldowns[0] / (float)m_game.total_cooldowns[0];
            renderer->RenderPartialCover(x + 1, y + 1, 48, 48, cd_remaining);
        }
        renderer->RenderText(x, y, 50, 50, "Q");

        x = windowWidth_ / 2 - 55;
        renderer->DrawRect(x, y, 50, 50, black);
        renderer->DrawImage(x + 1, y + 1, 48, 48, m_game.m_vecAbilities.at(1).hIcon);
        if (m_game.cooldowns[1] != -1) {
            float cd_remaining = (float)m_game.cooldowns[1] / (float)m_game.total_cooldowns[1];
            renderer->RenderPartialCover(x + 1, y + 1, 48, 48, cd_remaining);
        }
        renderer->RenderText(x, y, 50, 50, "W");

        x = windowWidth_ / 2 + 5;
        renderer->DrawRect(x, y, 50, 50, black);
        renderer->DrawImage(x + 1, y + 1, 48, 48, m_game.m_vecAbilities.at(2).hIcon);
        if (m_game.cooldowns[2] != -1) {
            float cd_remaining = (float)m_game.cooldowns[2] / (float)m_game.total_cooldowns[2];
            renderer->RenderPartialCover(x + 1, y + 1, 48, 48, cd_remaining);
        }
        renderer->RenderText(x, y, 50, 50, "E");

        x = windowWidth_ / 2 + 65;
        renderer->DrawRect(x, y, 50, 50, black);
        renderer->DrawImage(x + 1, y + 1, 48, 48, m_game.m_vecAbilities.at(3).hIcon);
        if (m_game.cooldowns[3] != -1) {
            float cd_remaining = (float)m_game.cooldowns[3] / (float)m_game.total_cooldowns[3];
            renderer->RenderPartialCover(x + 1, y + 1, 48, 48, cd_remaining);
        }
        renderer->RenderText(x, y, 50, 50, "R");

        if (InventoryComponent_t* pInventory = m_game.GetState()->GetInventory(m_game.my_unit_id_)) {
            int bx = 10;
            int by = windowHeight_ - 110;
            for (int i = 0; i < 6; i++) {
                int col = i % 3;
                int row = i / 3;
                if (pInventory->vecEntitiesInInventory.size() > i && pInventory->vecEntitiesInInventory.at(i) != INVALID_HANDLE) {
                    renderer->DrawImage(bx + (col * 50), by + (row * 50), 50, 50, m_hGenericIcon);
                } else {
                    renderer->FillRect(bx + (col * 50), by + (row * 50), 50, 50, black); 
                }
            }
        }
    }

    float hp = static_cast<float>(M_PI / 180.0);
    Ray ray = renderer->m_camera.CameraRay({ static_cast<float>(m_mousePos[0]), static_cast<float>(m_mousePos[1]) }, windowWidth_, windowHeight_);

    for (const auto& [id, transform] : m_game.GetState()->GetAllTransform()) {
        Sphere sphere(Vector3(transform.vec3Position.x, 25, transform.vec3Position.z), 50);
        if (TestCollision(ray, sphere) && m_game.GetState()->GetHealth(id)
            && m_game.GetState()->GetTeam(id)->eTeam != m_game.GetState()->GetTeam(m_game.my_unit_id_)->eTeam) {
            handler_->RequestCursor(CursorId::ATTACK_MOVE);
            break;
        }
    }

    renderer->FillRect(windowWidth_ - 100, 0, 100, 20, black);
    renderer->RenderText(windowWidth_ - 100, 0, 100, 20, std::to_string(m_game.m_iTeam1Score) + " - " + std::to_string(m_game.m_iTeam2Score));

    if (m_bGameHasEnded) {
        renderer->FillRect(windowWidth_ / 2 - 200, windowHeight_ / 2 - 50, 400, 200, black);
        renderer->RenderText(windowWidth_ / 2 - 200, windowHeight_ / 2 - 50, 400, 100, "Game Over!");
        if (m_eWinningTeam == Team::TEAM_1) {
            renderer->RenderText(windowWidth_ / 2 - 200, windowHeight_ / 2 + 50, 400, 100, "Team1 Win");
        } else {
            renderer->RenderText(windowWidth_ / 2 - 200, windowHeight_ / 2 + 50, 400, 100, "Team2 Win");
        }
    } else if (m_bRoundHasEnded) {
        renderer->FillRect(windowWidth_ / 2 - 200, windowHeight_ / 2 - 50, 400, 200, black);
        renderer->RenderText(windowWidth_ / 2 - 200, windowHeight_ / 2 - 50, 400, 100, "Round ended");
        if (m_eRoundWinningTeam == Team::TEAM_1) {
            renderer->RenderText(windowWidth_ / 2 - 200, windowHeight_ / 2 + 50, 400, 100, "Team1 Win");
        } else {
            renderer->RenderText(windowWidth_ / 2 - 200, windowHeight_ / 2 + 50, 400, 100, "Team2 Win");
        }
    }

    renderer->RenderChat(m_vecChat);

    renderer->RenderText(10, 10, 100, 20, std::to_string(m_nPing).append(" ms (").append(std::to_string(m_nLag)).append(")"));

}

void Game::TestIntersect(CRenderer* renderer, int mx, int my, float* x, float* y) {
    float hp = static_cast<float>(M_PI / 180.0);

    Vector2 screenCoord = { static_cast<float>(mx), static_cast<float>(my) };
    Vector3 rayOrigin = renderer->m_camera.position;
    mat_t persp = PMathMatPerspectiveRH(ToRadians(renderer->m_camera.fov), (float)windowWidth_ / (float)windowHeight_, renderer->m_camera.nearClip, renderer->m_camera.farClip);
    mat_t view = PMathMatRotation(renderer->m_camera.rotation.y, renderer->m_camera.rotation.x, renderer->m_camera.rotation.z) *
        PMathMatTranslation(rayOrigin.x, rayOrigin.y, rayOrigin.z);


    Vector3 relScreen = {
        screenCoord.x * 2.0f / (float)windowWidth_ - 1.0f,
        1.0f - (screenCoord.y * 2.0f) / (float)windowHeight_,
        1.0f
    };

    Vector4 rayClip = {
        relScreen.x,
        relScreen.y,
        1.0f,
        1.0f
    };

    mat_t perspInverse = PMathMatInverse(persp);

    Vector4 rayEye = perspInverse * rayClip;

    rayEye = { rayEye.x, rayEye.y, -1.0, 0.0 };

    Vector4 rw4 = (view * rayEye);
    Vector3 rayWorld = { rw4.x, rw4.y, rw4.z };

    rayWorld = rayWorld.Normalize();

    Vector3 planeNormal = { 0.0, 1.0, 0.0 };
    Vector3 planeOrigin = { 0.0, 0.0, 0.0 };

    float denom = planeNormal * rayWorld;

    if (fabs(denom) > 0.0001f) {
        float t = -(planeNormal * rayOrigin) / (planeNormal * rayWorld);
        *x = rayOrigin.x + rayWorld.x * t;
        *y = rayOrigin.z + rayWorld.z * t;
    }
}

void Game::Action(EInputAction eAction) {
    // TODO EXTRACT
    UnitId idUnitUnderCursor = UNIT_ID_NONE;
	float hp = static_cast<float>(M_PI / 180.0);
	Ray ray = renderer->m_camera.CameraRay({ static_cast<float>(m_mousePos[0]), static_cast<float>(m_mousePos[1]) }, windowWidth_, (float)windowHeight_);

    for(const auto& [id, pTransform] : m_game.GetState()->GetAllTransform()) {
        Capsule_t capsule = Capsule_t {
            .vec3Start = Vector3(pTransform.vec3Position.x, 0, pTransform.vec3Position.z),
            .vec3End = Vector3(pTransform.vec3Position.x, 200, pTransform.vec3Position.z),
            .fRadius = 50,
        };

		if (TestCollision(ray, capsule)) {
			// TODO does this work for multiple objects right behind each other?
			idUnitUnderCursor = id;
			break;
		}
    }

    if(eAction == EInputAction::GAME_ESCAPE) {
        handler_->OpenMainMenu();
    }

    if(eAction == EInputAction::GAME_FOCUS_UNIT) {
        m_playerInput.bFocusUnit = true;
    }

    if(eAction == EInputAction::GAME_STOP) {
        StopCommandPacket stop = StopCommandPacket();

        net_manager_->SendPacket(&stop);
    }

    if(eAction == EInputAction::GAME_SECONDARY) {
        if (idUnitUnderCursor != UNIT_ID_NONE && idUnitUnderCursor != m_game.my_unit_id_ && m_game.GetState()->GetHealth(idUnitUnderCursor)) {
			last_move = 150;

            AttackCommandPacket atk_pk = AttackCommandPacket();
            atk_pk.target_unit = idUnitUnderCursor;

            net_manager_->SendPacket(&atk_pk);
		} else if(idUnitUnderCursor != UNIT_ID_NONE && m_game.GetState()->GetPickupable(idUnitUnderCursor)) {
            CPickUpEntityCommand pickUpCmd = CPickUpEntityCommand();
            pickUpCmd.idUnit = idUnitUnderCursor;
            net_manager_->SendPacket(&pickUpCmd);
        } else if (idUnitUnderCursor == UNIT_ID_NONE) {
            float x, y;
            TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);

            MoveCommandPacket mv = MoveCommandPacket();
            mv.x = x;
            mv.y = y;
            net_manager_->SendPacket(&mv);

            ParticleEffect* particle_system = ParticleEffect::Load("assets/UI/move-to/move_to.pts", assetManager_);
            particle_system->position = { x, 0, y };
            m_vecGlobalParticles.push_back(particle_system);

            last_move = 150;
        }
    }

    if(eAction == EInputAction::GAME_CAST_SPELL_1) {
        switch(m_game.m_vecAbilities[0].eTargetType) {
            case EAbilityTargetType::UNIT:
                if (idUnitUnderCursor != UNIT_ID_NONE) {
                    Logger::FormatMsg("At unit %lld", idUnitUnderCursor);
                    CastTargetCommandPacket cmd = CastTargetCommandPacket();
                    cmd.spell_slot = 0;
                    cmd.target = idUnitUnderCursor;
                    net_manager_->SendPacket(&cmd);
                }
                break;
            default:
                float x, y;
                TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);
                
                CastCommandPacket cast = CastCommandPacket();
                cast.spell_slot = 0;
                cast.x = x;
                cast.y = 0;
                cast.z = y;
                net_manager_->SendPacket(&cast);
                break;
        }
    }
    if(eAction == EInputAction::GAME_CAST_SPELL_2) {
        switch(m_game.m_vecAbilities[1].eTargetType) {
            case EAbilityTargetType::UNIT:
                if (idUnitUnderCursor != UNIT_ID_NONE) {
                    Logger::FormatMsg("At unit %lld", idUnitUnderCursor);
                    CastTargetCommandPacket cmd = CastTargetCommandPacket();
                    cmd.spell_slot = 1;
                    cmd.target = idUnitUnderCursor;
                    net_manager_->SendPacket(&cmd);
                }
                break;
            default:
                float x, y;
                TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);
                
                CastCommandPacket cast = CastCommandPacket();
                cast.spell_slot = 1;
                cast.x = x;
                cast.y = 0;
                cast.z = y;
                net_manager_->SendPacket(&cast);
                break;
        }
    }
    if(eAction == EInputAction::GAME_CAST_SPELL_3) {
        switch(m_game.m_vecAbilities[2].eTargetType) {
            case EAbilityTargetType::UNIT:
                if (idUnitUnderCursor != UNIT_ID_NONE) {
                    Logger::FormatMsg("At unit %lld", idUnitUnderCursor);
                    CastTargetCommandPacket cmd = CastTargetCommandPacket();
                    cmd.spell_slot = 2;
                    cmd.target = idUnitUnderCursor;
                    net_manager_->SendPacket(&cmd);
                }
                break;
            default:
                float x, y;
                TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);
                
                CastCommandPacket cast = CastCommandPacket();
                cast.spell_slot = 2;
                cast.x = x;
                cast.y = 0;
                cast.z = y;
                net_manager_->SendPacket(&cast);
                break;
        }
    }
    if(eAction == EInputAction::GAME_CAST_SPELL_4) {
        switch(m_game.m_vecAbilities[3].eTargetType) {
            case EAbilityTargetType::UNIT:
                if (idUnitUnderCursor != UNIT_ID_NONE) {
                    Logger::FormatMsg("At unit %lld", idUnitUnderCursor);
                    CastTargetCommandPacket cmd = CastTargetCommandPacket();
                    cmd.spell_slot = 3;
                    cmd.target = idUnitUnderCursor;
                    net_manager_->SendPacket(&cmd);
                }
                break;
            default:
                float x, y;
                TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);
                
                CastCommandPacket cast = CastCommandPacket();
                cast.spell_slot = 3;
                cast.x = x;
                cast.y = 0;
                cast.z = y;
                net_manager_->SendPacket(&cast);
                break;
        }
    }

    if(eAction == EInputAction::GAME_USE_ENTITY_1) {
        InventoryComponent_t* pInv = m_game.GetState()->GetInventory(m_game.my_unit_id_);
        if (pInv && pInv->vecEntitiesInInventory.size() && pInv->vecEntitiesInInventory.at(0) != UNIT_ID_NONE) {
            float x, y;
            TestIntersect(renderer, m_mousePos[0], m_mousePos[1], &x, &y);
            
            CUseEntityPointCommand cmd = CUseEntityPointCommand();
            cmd.index = 0;
            cmd.x = x;
            cmd.y = y;
            net_manager_->SendPacket(&cmd);
        }
    }
    
    if(eAction == EInputAction::GAME_SCROLL_LEFT) {
        m_playerInput.bKeyScrollLeft = true;
    }
    
    if(eAction == EInputAction::GAME_SCROLL_RIGHT) {
        m_playerInput.bKeyScrollRight = true;
    }
    
    if(eAction == EInputAction::GAME_SCROLL_UP) {
        m_playerInput.bKeyScrollUp = true;
    }
    
    if(eAction == EInputAction::GAME_SCROLL_DOWN) {
        m_playerInput.bKeyScrollDown = true;
    }
}


void Game::ActionReleased(EInputAction eAction) {
    if(eAction == EInputAction::GAME_SCROLL_LEFT) {
        m_playerInput.bKeyScrollLeft = false;
    }
    
    if(eAction == EInputAction::GAME_SCROLL_RIGHT) {
        m_playerInput.bKeyScrollRight = false;
    }
    
    if(eAction == EInputAction::GAME_SCROLL_UP) {
        m_playerInput.bKeyScrollUp = false;
    }
    
    if(eAction == EInputAction::GAME_SCROLL_DOWN) {
        m_playerInput.bKeyScrollDown = false;
    }

    if(eAction == EInputAction::GAME_FOCUS_UNIT) {
        m_playerInput.bFocusUnit = false;
    }
}