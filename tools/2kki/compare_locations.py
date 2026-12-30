#!/usr/bin/env python3
"""
Compares two locations.txt files and prints what changed, so new names can
be checked by eye before a release (for example, to spot wiki vandalism).

Usage:  python3 compare_locations.py OLD_FILE NEW_FILE [REPORT_FILE]
The report is Markdown. If REPORT_FILE is given it is also appended there
(GitHub Actions passes $GITHUB_STEP_SUMMARY so it shows on the run page).
"""

import sys


def load(path):
    """Returns {(map_id, x1, y1, x2, y2, prev): name}."""
    entries = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\r\n")
            if not line or line.startswith("#"):
                continue
            cols = line.split("\t")
            if len(cols) < 6:
                continue
            prev = cols[6] if len(cols) > 6 else ""
            key = (cols[0], cols[1], cols[2], cols[3], cols[4], prev)
            entries[key] = cols[5]
    return entries


def describe(key):
    map_id, x1, y1, x2, y2, prev = key
    text = f"map {int(map_id):04d}"
    if x1:
        text += f" ({x1},{y1})-({x2},{y2})"
    if prev:
        text += f", from map {int(prev):04d}"
    return text


def main():
    old_path, new_path = sys.argv[1], sys.argv[2]
    report_path = sys.argv[3] if len(sys.argv) > 3 else None

    old, new = load(old_path), load(new_path)
    added = sorted(k for k in new if k not in old)
    removed = sorted(k for k in old if k not in new)
    renamed = sorted(k for k in new if k in old and new[k] != old[k])

    lines = ["## Location name changes since the last release", ""]
    if not (added or removed or renamed):
        lines.append("No changes.")
    if renamed:
        lines += [f"### Renamed ({len(renamed)})", ""]
        lines += [f"- {describe(k)}: **{old[k]}** → **{new[k]}**" for k in renamed]
        lines.append("")
    if added:
        lines += [f"### Added ({len(added)})", ""]
        lines += [f"- {describe(k)}: **{new[k]}**" for k in added]
        lines.append("")
    if removed:
        lines += [f"### Removed ({len(removed)})", ""]
        lines += [f"- {describe(k)}: ~~{old[k]}~~" for k in removed]
        lines.append("")

    report = "\n".join(lines) + "\n"
    print(report)
    if report_path:
        with open(report_path, "a", encoding="utf-8") as f:
            f.write(report)


if __name__ == "__main__":
    main()
