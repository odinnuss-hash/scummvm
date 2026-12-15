/* ScummVM - Graphic Adventure Engine
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * RetroSuite-Bruecke (Floyd-HD): meldet Raum, Zone und Inventar an die
 * RetroSuite, damit deren Hilfe-Overlay (Stufe 2/3) den passenden
 * Loesungsabschnitt und fehlende Gegenstaende anzeigen kann.
 * Geschrieben wird retrosuite-status.json im Spielstand-Ordner -
 * nur wenn sich etwas aendert, hoechstens einmal pro Sekunde.
 */

#include "agos/agos.h"
#include "agos/intern.h"

#include "common/savefile.h"
#include "common/str.h"
#include "common/system.h"

namespace AGOS {

static Common::String retroJsonEscape(const char *s) {
	Common::String out;
	for (; s && *s; ++s) {
		const unsigned char c = (unsigned char)*s;
		if (c == '"' || c == '\\') {
			out += '\\';
			out += (char)c;
		} else if (c < 0x20) {
			out += ' ';
		} else {
			out += (char)c;
		}
	}
	return out;
}

void AGOSEngine::retroSuiteTick() {
	const uint32 now = _system->getMillis();
	if (now - _retroSuiteLastTick < 1000)
		return;
	_retroSuiteLastTick = now;

	if (_itemArrayPtr == nullptr || _itemArraySize == 0)
		return;

	Item *self = me();
	if (self == nullptr)
		return;

	Common::String json = Common::String::format(
		"{\"spiel\":\"%s\",\"raum\":%d,\"superRaum\":%d,\"zone\":%d,\"inventar\":[",
		getGameId() == GID_FEEBLEFILES ? "feeble" : "agos",
		(int)_currentRoom, (int)_superRoomNumber, (int)_vgaCurZoneNum);

	bool first = true;
	uint guard = 0;
	uint16 id = self->child;
	while (id != 0 && id < _itemArraySize && guard++ < 256) {
		Item *it = _itemArrayPtr[id];
		if (it == nullptr)
			break;
		const byte *name = getStringPtrByID(it->itemName);
		if (!first)
			json += ",";
		json += Common::String::format("{\"id\":%d,\"name\":\"", (int)id);
		json += retroJsonEscape((const char *)name);
		json += "\"}";
		first = false;
		id = it->next;
	}
	json += "]}";

	if (json == _retroSuiteLast)
		return;
	_retroSuiteLast = json;

	Common::OutSaveFile *out = _saveFileMan->openForSaving("retrosuite-status.json", false);
	if (out) {
		out->writeString(json);
		out->finalize();
		delete out;
	}
}

} // End of namespace AGOS
