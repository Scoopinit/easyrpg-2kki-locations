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

#ifndef EP_LOCATION_OVERLAY_H
#define EP_LOCATION_OVERLAY_H

#include <string>
#include <unordered_map>
#include <vector>
#include "drawable.h"
#include "memory_management.h"
#include "rect.h"
#include "game_clock.h"

/**
 * LocationOverlay class.
 *
 * Shows the name of the current location (YNOproject style) when the
 * player enters a new area, then fades it out. Names are read from a
 * "locations.txt" file in the game folder. Without that file the overlay
 * does nothing.
 *
 * File format, one entry per line, tab separated:
 *   map_id <TAB> x1 <TAB> y1 <TAB> x2 <TAB> y2 <TAB> name [<TAB> previous_map_id]
 * The optional last column limits an entry to arriving from that map.
 * Leave x1..y2 empty for an entry that covers the whole map.
 * Lines starting with '#' are comments.
 */
class LocationOverlay : public Drawable {
public:
	LocationOverlay();

	void Draw(Bitmap& dst) override;

	/** Called once per frame. Detects area changes and handles the fade. */
	void Update();

	/** Shows the current name again, or hides it if it is showing. */
	void Toggle();

private:
	struct Area {
		bool has_rect = false;
		int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
		/** Only use this name when arriving from this map (0 = any) */
		int prev_map = 0;
		std::string name;
	};

	void LoadFile();
	std::string Lookup(int map_id, int prev_map_id, int x, int y) const;
	void Show(const std::string& name);

	std::unordered_map<int, std::vector<Area>> areas;
	bool load_attempted = false;

	int last_map_id = 0;
	int prev_map_id = 0;

	std::string current_name;
	BitmapRef bitmap;
	Rect bitmap_rect;
	bool dirty = false;

	bool visible = false;
	Game_Clock::time_point shown_at;
	int opacity = 0;
};

#endif
