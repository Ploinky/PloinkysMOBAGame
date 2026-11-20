#ifndef _SERVER_GAME_H_
#define _SERVER_GAME_H_

#include "common/data/game-data.h"

#include "server-game-state.h"
#include "../systems/systems.h"

class CServerGame {
public:
    void Start(CGameData gameData, NavMesh* pNavMesh);
    void Input(const IGameEvent& evt);
    void Tick();
    CServerGameState* GetState();

    // TEMP
    UnitId AddPlayer();

private:
    bool m_bIsStarted = false;
    CServerGameState m_gameState;
    CGameData m_gameData;
};

#endif