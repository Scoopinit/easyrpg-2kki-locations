/*
 * This file is part of EasyRPG Player.
 *
 * EasyRPG Player is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * EasyRPG Player is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with EasyRPG Player. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sstream>

#include "location_overlay.h"
#include "baseui.h"
#include "bitmap.h"
#include "drawable_mgr.h"
#include "filefinder.h"
#include "font.h"
#include "game_map.h"
#include "game_player.h"
#include "main_data.h"
#include "output.h"
#include "scene.h"
#include "text.h"

using namespace std::chrono_literals;

// How long the name stays fully visible, and how long it takes to fade out
static constexpr auto hold_time = 3s;
static constexpr auto fade_time = 1s;

static constexpr const char* kLocationsFile = "locations.txt";

// Safety limits, so a broken or unusual file can't use lots of memory
static constexpr std::size_t kMaxLineLength = 1024;
static constexpr std::size_t kMaxNameBytes = 120;
static constexpr int kMaxEntries = 50000;

/** Shortens a UTF-8 string to at most max_bytes without splitting a character. */
static std::string TruncateUtf8(const std::string& text, std::size_t max_bytes) {
	if (text.size() <= max_bytes) {
		return text;
	}
	std::size_t cut = max_bytes;
	// Step back over continuation bytes (10xxxxxx)
	while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80) {
		--cut;
	}
	return text.substr(0, cut);
}

LocationOverlay::LocationOverlay() :
	Drawable(Priority_Overlay + 90, Drawable::Flags::Global)
{
	DrawableMgr::Register(this);
}

void LocationOverlay::LoadFile() {
	load_attempted = true;

	auto is = FileFinder::Game().OpenInputStream(kLocationsFile);
	if (!is) {
		Output::Debug("LocationOverlay: no {} in the game folder, location names disabled", kLocationsFile);
		return;
	}

	std::string line;
	int count = 0;
	while (std::getline(is, line)) {
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		if (line.empty() || line[0] == '#' || line.size() > kMaxLineLength) {
			continue;
		}
		if (count >= kMaxEntries) {
			Output::Debug("LocationOverlay: stopped after {} entries", kMaxEntries);
			break;
		}

		// Split on tabs (keeps empty fields)
		std::vector<std::string> fields;
		std::string::size_type start = 0;
		while (true) {
			auto pos = line.find('\t', start);
			fields.push_back(line.substr(start, pos == std::string::npos ? std::string::npos : pos - start));
			if (pos == std::string::npos) {
				break;
			}
			start = pos + 1;
		}
		if (fields.size() < 6 || fields[5].empty()) {
			continue;
		}

		Area area;
		area.name = TruncateUtf8(fields[5], kMaxNameBytes);
		int map_id = 0;
		try {
			map_id = std::stoi(fields[0]);
			if (!fields[1].empty() && !fields[2].empty() && !fields[3].empty() && !fields[4].empty()) {
				area.x1 = std::stoi(fields[1]);
				area.y1 = std::stoi(fields[2]);
				area.x2 = std::stoi(fields[3]);
				area.y2 = std::stoi(fields[4]);
				area.has_rect = true;
			}
			if (fields.size() >= 7 && !fields[6].empty()) {
				area.prev_map = std::stoi(fields[6]);
			}
		} catch (...) {
			continue;
		}

		areas[map_id].push_back(std::move(area));
		++count;
	}

	Output::Debug("LocationOverlay: loaded {} location entries", count);
}

std::string LocationOverlay::Lookup(int map_id, int prev_id, int x, int y) const {
	auto it = areas.find(map_id);
	if (it == areas.end()) {
		return {};
	}

	auto in_rect = [&](const Area& area) {
		return !area.has_rect || (x >= area.x1 && x <= area.x2 && y >= area.y1 && y <= area.y2);
	};

	// 1. Entries for the map we came from
	if (prev_id > 0) {
		for (const auto& area : it->second) {
			if (area.prev_map == prev_id && in_rect(area)) {
				return area.name;
			}
		}
	}

	// 2. Areas with coordinates win over the whole-map name
	const Area* fallback = nullptr;
	for (const auto& area : it->second) {
		if (area.prev_map != 0) {
			continue;
		}
		if (area.has_rect) {
			if (in_rect(area)) {
				return area.name;
			}
		} else if (!fallback) {
			fallback = &area;
		}
	}
	return fallback ? fallback->name : std::string();
}

void LocationOverlay::Show(const std::string& name) {
	if (name.empty()) {
		visible = false;
		return;
	}
	if (name != current_name || !bitmap) {
		current_name = name;
		dirty = true;
	}
	visible = true;
	shown_at = Game_Clock::GetFrameTime();
	opacity = 255;
}

void LocationOverlay::Toggle() {
	if (visible) {
		visible = false;
	} else if (!current_name.empty()) {
		Show(current_name);
	}
}

void LocationOverlay::Update() {
	// Only active while walking around a map
	if (!Scene::instance || Scene::instance->type != Scene::Map || !Main_Data::game_player) {
		visible = false;
		return;
	}

	if (!load_attempted) {
		LoadFile();
	}
	if (areas.empty()) {
		return;
	}

	int map_id = Game_Map::GetMapId();
	if (map_id != last_map_id) {
		prev_map_id = last_map_id;
		last_map_id = map_id;
	}

	std::string name = Lookup(map_id, prev_map_id, Main_Data::game_player->GetX(), Main_Data::game_player->GetY());
	if (name != current_name) {
		if (name.empty()) {
			// Unknown spot: keep the last name stored for the toggle, but hide it
			visible = false;
		} else {
			Show(name);
		}
	}

	if (!visible) {
		return;
	}

	auto elapsed = Game_Clock::GetFrameTime() - shown_at;
	if (elapsed < hold_time) {
		opacity = 255;
	} else if (elapsed < hold_time + fade_time) {
		auto fade = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed - hold_time).count();
		auto total = std::chrono::duration_cast<std::chrono::milliseconds>(fade_time).count();
		opacity = static_cast<int>(255 - (255 * fade) / total);
	} else {
		visible = false;
	}
}

void LocationOverlay::Draw(Bitmap& dst) {
	if (!visible || opacity <= 0 || current_name.empty()) {
		return;
	}

	if (dirty) {
		Rect rect = Text::GetSize(*Font::DefaultBitmapFont(), current_name);
		bitmap = Bitmap::Create(rect.width + 4, rect.height + 2, true);
		bitmap->Clear();
		bitmap->Fill(Color(0, 0, 0, 140));
		Text::Draw(*bitmap, 2, 1, *Font::DefaultBitmapFont(), Color(255, 255, 255, 255), current_name);
		bitmap_rect = Rect(0, 0, rect.width + 4, rect.height + 2);
		dirty = false;
	}

	// Sit below the FPS counter when it is turned on
	int y = (DisplayUi && DisplayUi->RenderFps()) ? 16 : 2;
	dst.Blit(1, y, *bitmap, bitmap_rect, opacity);
}
