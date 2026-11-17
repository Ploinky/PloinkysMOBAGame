#pragma once

#include "game/server-game-state.h"

class CItemRemovedEvent : public IGameEvent {
public:
    CItemRemovedEvent(UnitId idUnit, int nIndex) : idUnit(idUnit), nIndex(nIndex) {};

    virtual std::type_index GetType() const override { return typeid(CItemRemovedEvent); };

    UnitId idUnit;
    int nIndex;
};