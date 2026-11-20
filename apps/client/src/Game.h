#pragma once

#include <map>
#include <unordered_map>
#include <vector>

#include <common/pmg_physics.h>
#include <common/PMG_Common.h>

#include "IClientState.h"
#include "IClientStateHandler.h"
#include "ClientNetworkManager.h"
#include "Renderer.h"
#include "Model.h"
#include "client-asset-manager.h"
#include "game/client-game.h"
#include "game/client-game-state.h"
#include "AudioSystem.h"

class NavMesh;
class NavigationCellGrid;
class Mesh;

typedef struct {
    Vector2 pos;
    float rot;
    uint64_t unitId;
} unit_t;

typedef struct {
    bool bKeyScrollLeft;
    bool bKeyScrollRight;
    bool bKeyScrollUp;
    bool bKeyScrollDown;
    bool bFocusUnit;
} PlayerInput_t;

class Game : public IClientState {
public:
	Game(ClientNetworkManager* server, IClientStateHandler* handler, int width, int height);
    ~Game();

    ClientNetworkManager* net_manager_;
    CRenderer* renderer;
    CClientAssetManager* assetManager_;
        
    void Update(float dt) override;
    void Render(CRenderer* renderer) override;

    void RenderGameUI(CRenderer* renderer);

    void TestIntersect(CRenderer* renderer, int mx, int my, float* x, float* y);

    virtual void CharTyped(uint32_t ch) override;
    virtual void KeyPressed(uint32_t key) override;
    virtual void KeyReleased(uint32_t key) override;
    virtual void MouseButtonPressed(int button) override;
    virtual void MouseButtonReleased(int button) override;
    virtual void MouseMoved(int screenX, int screenY) override;

    virtual void Action(EInputAction eAction) override;
    virtual void ActionReleased(EInputAction eAction) override;

    std::vector<ParticleEffect*> m_vecGlobalParticles;

    CClientGame m_game;

    NavMesh* m_navMesh;
    NavigationCellGrid* m_navGrid;

    NetworkHandlerManager<PacketType, std::function<void(std::vector<uint8_t>)>> packet_manager;

    // Tick we are currently simulating FROM
    // ALWAYS simulating towards current_tick_ + 1
    double last_move = 0;

    // Keyboard input
    bool m_keys[0xFF]{ 0 };

    bool m_mouseButtons[3]{ 0 };
    int m_mousePos[2]{ 0 };

    int m_mouseClicked[3] = { 0, 0, 0 };
    int m_camDir[2] = { 0, 0 };
    float m_camPos[3] = { 0, 800.0f, 533.0f };

    int cooldowns[4] = { -1, -1 , -1 , -1 };
    int total_cooldowns[4] = { -1, -1 , -1 , -1 };

    bool m_bGameHasEnded;
    Team m_eWinningTeam;

    bool m_bRoundHasEnded = false;
    Team m_eRoundWinningTeam;

    int m_nPing = 0;
    float m_fRefreshPing = -1;
    int m_nLag = 0;

    std::vector<std::string> m_vecChat;

    HBitmap m_hGenericIcon = INVALID_HANDLE;
    // TODO
    AudioSystem* m_pAudioSystem;
    HSound m_hThunderstrikeSound = INVALID_HANDLE;
    HSound m_hStormcallerAttack = INVALID_HANDLE;

    PlayerInput_t m_playerInput;
    CMapData m_map;
};
