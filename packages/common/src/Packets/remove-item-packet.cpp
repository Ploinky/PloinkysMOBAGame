#pragma once

#include <packets/remove-item-packet.h>

void CRemoveItemPacket::Read(std::vector<uint8_t>* data) {
	memcpy(&nIndex, data->data() + sizeof(packet_header_t), sizeof(nIndex));
	memcpy(&idUnit, data->data() + sizeof(packet_header_t) + sizeof(nIndex), sizeof(idUnit));
}

void CRemoveItemPacket::Write(std::vector<uint8_t>* data) const {
	packet_header_t header{};
	header.type = type;
	header.size = sizeof(packet_header_t) + sizeof(nIndex) + sizeof(idUnit);

	size_t offset = data->size();
	data->resize(data->size() + header.size);
	memcpy(data->data() + offset, &header, sizeof(packet_header_t));
	memcpy(data->data() + offset + sizeof(packet_header_t), &nIndex, sizeof(nIndex));
	memcpy(data->data() + offset + sizeof(packet_header_t) + sizeof(nIndex), &idUnit, sizeof(idUnit));
}