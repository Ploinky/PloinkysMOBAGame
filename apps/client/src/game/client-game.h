#ifndef CLIENT_GAME_H
#define CLIENT_GAME_H

#include "client-game-state.h"
#include "../client-asset-manager.h"
#include "../IClientStateHandler.h"
#include "../AudioSystem.h"

typedef struct {
    unsigned long long received;
    std::vector<std::vector<uint8_t>> Data;
} game_tick_t;


typedef struct {
    std::string strName;
    HBitmap hIcon;
    EAbilityTargetType eTargetType;
} UIAbility_t;

class CClientGame {
public:
    void Start(CGameData gameData, NavMesh* pNavMesh, CClientAssetManager* clientAssetManager, IClientStateHandler* handler, AudioSystem* pAudioSystem);
    void Input(const std::vector<uint8_t>& data);
    void Frame(float dt);
    CClientGameState* GetState();

    uint64_t GetCurrentTick();
    float GetRenderTick();
    void IncrementTick();
    Vector3 GetLerpedPos(UnitId id, float frac);
    
    // TODO
    bool unit_id_received_ = false;
    UnitId my_unit_id_;
    std::vector<UIAbility_t> m_vecAbilities = std::vector<UIAbility_t>(4);
    int m_iTeam1Score;
    int m_iTeam2Score;
    CClientGameState m_gameState;

    int cooldowns[4] = { -1, -1 , -1 , -1 };
    int total_cooldowns[4] = { -1, -1 , -1 , -1 };

private:

    uint64_t m_uCurrentTick;
    float m_fRenderTick;
    std::vector<game_tick_t> ticks;


    void SpawnUnit(UnitId id);
    void SpawnUnit(UnitId unitId, std::string entityId, Team team, Vector3 pos);
    void DespawnUnit(UnitId id);



    // TODO
    CClientAssetManager* assetManager_;
    IClientStateHandler* handler_;
    game_tick_t m_receivingTick;

};

#endif