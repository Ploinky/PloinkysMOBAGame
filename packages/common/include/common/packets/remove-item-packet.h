#pragma once

#include "BasePacket.h"
#include <common/pmg_types.h>

class CRemoveItemPacket : public BasePacket {
public:
	CRemoveItemPacket() : BasePacket(PacketType::PCK_REMOVE_ITEM) {};
	CRemoveItemPacket(UnitId idUnit, int nIndex) : idUnit(idUnit), nIndex(nIndex), BasePacket(PacketType::PCK_REMOVE_ITEM) {};
	virtual void Read(std::vector<uint8_t>* data) override;
	virtual void Write(std::vector<uint8_t>* data) const override;
	int nIndex;
	UnitId idUnit;
};