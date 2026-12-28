#!/usr/bin/env python3
"""
Builds locations.txt for the Yume 2kki location-name overlay.

Uses the same two sources as YNOproject:
  1. The "Map IDs" pages on Yume Wiki (one name per map, Accessible maps only)
  2. ynoproject/ynolocations 2kki/config.json (overrides, and coordinate
     boxes for maps that contain several worlds)

Output format (tab separated), read by src/location_overlay.cpp:
  map_id <TAB> x1 <TAB> y1 <TAB> x2 <TAB> y2 <TAB> name
x1..y2 are empty for entries that cover the whole map.

Usage:  python3 make_locations.py [output_path]
"""

import json
import re
import sys
import time
import urllib.parse
import urllib.request

WIKI_API = "https://yume.wiki/api.php"
INDEX_PAGE = "Yume_2kki:Map_IDs"
YNO_CONFIG = "https://raw.githubusercontent.com/ynoproject/ynolocations/master/2kki/config.json"
USER_AGENT = "easyrpg-2kki-locations/1.0 (location overlay generator)"


def http_get(url):
    req = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=60) as resp:
                return resp.read().decode("utf-8")
        except Exception as e:
            if attempt == 2:
                raise
            print(f"  retrying ({e})", file=sys.stderr)
            time.sleep(3)


def wiki_wikitext(page):
    query = urllib.parse.urlencode({
        "action": "parse", "format": "json", "prop": "wikitext", "page": page,
    })
    data = json.loads(http_get(f"{WIKI_API}?{query}"))
    if "parse" not in data:
        raise RuntimeError(f"Wiki page not found: {page}: {data}")
    return data["parse"]["wikitext"]["*"]


LINK_RE = re.compile(r"\[\[\s*(?:Yume[ _])?2kki:([^\]|]+)(?:\|([^\]]+))?\]\]", re.IGNORECASE)


def clean(text):
    text = re.sub(r"<[^>]+>", "", text)
    text = text.replace("'''", "").replace("''", "")
    return " ".join(text.split())


def parse_map_ids_page(wikitext):
    """Returns {map_id: name} for Accessible maps that link to a world page."""
    result = {}
    for row in re.split(r"\n\|-", wikitext):
        cells = []
        for line in row.split("\n"):
            line = line.strip()
            if line.startswith("|") and not line.startswith("|}") and not line.startswith("|-"):
                cell = line[1:]
                # Drop inline cell styling: | style="..." | value
                if "|" in cell and "=" in cell.split("|", 1)[0] and "[[" not in cell.split("|", 1)[0]:
                    cell = cell.split("|", 1)[1]
                cells.append(cell.strip())
        if len(cells) < 4:
            continue
        m = re.match(r"#?\s*(\d{4})", cells[0])
        if not m:
            continue
        map_id = int(m.group(1))
        if clean(cells[3]).lower() != "accessible":
            continue
        link = LINK_RE.search(cells[2])
        if not link:
            continue
        name = clean(link.group(2) or link.group(1))
        if name:
            result[map_id] = name
    return result


def entry_name(value):
    """A config value can be a string, an object with a title, or an object
    keyed by previous map id (with an 'else' fallback)."""
    if isinstance(value, str):
        return value
    if isinstance(value, dict):
        if "title" in value:
            return value["title"]
        if "else" in value:
            return entry_name(value["else"])
        for v in value.values():
            name = entry_name(v)
            if name:
                return name
    return None


def main():
    out_path = sys.argv[1] if len(sys.argv) > 1 else "locations.txt"

    # 1. Wiki Map IDs pages
    print("Reading Map IDs index...", file=sys.stderr)
    index = wiki_wikitext(INDEX_PAGE)
    # Sub-pages are linked as e.g. [[/0001-0400]]; collect every NNNN-NNNN range
    ranges = sorted(set(re.findall(r"(\d{4}-\d{4})", index)))
    if not ranges:
        # Fall back to the known 400-map page size
        ranges = [f"{start:04d}-{start + 399:04d}" for start in range(1, 6000, 400)]

    names = {}
    for r in ranges:
        print(f"Reading Map IDs/{r}...", file=sys.stderr)
        try:
            page = wiki_wikitext(f"{INDEX_PAGE}/{r}")
        except RuntimeError:
            print("  (page does not exist, skipping)", file=sys.stderr)
            continue
        found = parse_map_ids_page(page)
        print(f"  {len(found)} accessible maps", file=sys.stderr)
        names.update(found)
        time.sleep(1)  # be polite to the wiki

    # 2. YNO overrides
    print("Reading ynolocations config...", file=sys.stderr)
    config = json.loads(http_get(YNO_CONFIG))
    ignored = {int(x) for x in config.get("ignoredMapIds", [])}

    entries = {}  # map_id -> list of (coords or None, name, prev_map or None)
    for map_id, name in names.items():
        entries[map_id] = [(None, name, None)]

    for key, value in config.get("mapLocations", {}).items():
        map_id = int(key)
        items = value if isinstance(value, list) else [value]
        new = []
        for item in items:
            name = entry_name(item)
            if not name:
                continue
            # Name depends on the previous map: {"0415": ..., "else": ...}
            if isinstance(item, dict) and "title" not in item and "coords" not in item:
                for prev, value in item.items():
                    if prev.isdigit():
                        prev_name = entry_name(value)
                        if prev_name:
                            new.append((None, prev_name, int(prev)))
            coords = None
            if isinstance(item, dict) and isinstance(item.get("coords"), dict):
                c = item["coords"]
                # -1 on an axis means "the whole width/height of the map"
                x1, x2 = (0, 99999) if c["x1"] < 0 else (c["x1"], c["x2"])
                y1, y2 = (0, 99999) if c["y1"] < 0 else (c["y1"], c["y2"])
                coords = (x1, y1, x2, y2)
            new.append((coords, name, None))
        if new:
            # Unconditional entries first, so older cores that ignore the
            # previous-map column still pick the default name
            new.sort(key=lambda e: e[2] is not None)
            entries[map_id] = new

    for map_id in ignored:
        entries.pop(map_id, None)

    # 3. Write
    lines = [
        "# Yume 2kki location names for the EasyRPG location overlay",
        f"# Generated: {time.strftime('%Y-%m-%d', time.gmtime())} (UTC) from the wiki and ynolocations as of that date",
        "# Sources: Yume Wiki Map IDs pages (https://yume.wiki/2kki/Map_IDs)",
        "#          and ynoproject/ynolocations (https://github.com/ynoproject/ynolocations)",
        "# License: CC BY-NC-SA 4.0 (https://creativecommons.org/licenses/by-nc-sa/4.0/)",
        "# Credit Yume Wiki and YNOproject; no commercial use; share alike.",
        "# Format: map_id<TAB>x1<TAB>y1<TAB>x2<TAB>y2<TAB>name[<TAB>previous_map_id]",
    ]
    count = 0
    for map_id in sorted(entries):
        for coords, name, prev in entries[map_id]:
            name = name.replace("\t", " ").strip()
            cols = [str(map_id), *(map(str, coords) if coords else ["", "", "", ""]), name]
            if prev is not None:
                cols.append(str(prev))
            lines.append("\t".join(cols))
            count += 1

    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")

    print(f"Wrote {count} entries for {len(entries)} maps to {out_path}", file=sys.stderr)
    if len(entries) < 500:
        raise RuntimeError("Suspiciously few maps found; the wiki format may have changed")


if __name__ == "__main__":
    main()
