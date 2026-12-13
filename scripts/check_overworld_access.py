"""Run after make from the repository root for the US HeartGold build.

Check new and relocated objects against the packed terrain. This is a geometric
screen, not a proof of story progression, bridge heights or NPC movement.
"""
from collections import defaultdict, deque
from pathlib import Path
from struct import Struct, unpack_from

from ndspy.narc import NARC
from ndspy.rom import NintendoDSRom

DIRECTIONS = ((1, 0), (-1, 0), (0, -1), (0, 1))  # jump tiles 56..59
BLOCKED = 0x8000


def parse_events(data):
    offset = 0

    def group(fmt):
        nonlocal offset
        count, = unpack_from("<I", data, offset)
        record = Struct(fmt)
        start = offset + 4
        offset = start + record.size * count
        return list(record.iter_unpack(data[start:offset]))

    signs = {s[2:4] for s in group("<HHiiiHxx")}
    objects = group("<14HI")
    warps = {w[:2] for w in group("<4HI")}
    return objects, warps, signs


def terrain(matrix, map_id, lands):
    width, height, has_headers, has_altitudes, name_size = matrix[:5]
    count = width * height
    start = 5 + name_size
    headers = unpack_from(f"<{count}H", matrix, start) if has_headers else [map_id] * count
    models = unpack_from(f"<{count}H", matrix, start + count * (2 * has_headers + has_altitudes))
    inside, outside = {}, {}
    for index, header in enumerate(headers):
        if header != map_id and not any(
            0 <= j < count and headers[j] == map_id
            for j in (index - 1, index + 1, index - width, index + width)
        ):
            continue
        model = models[index]
        if model >= len(lands) or len(lands[model]) < 2068:
            continue
        data = lands[model]
        # HGSS inserts a variable-length section before the 32x32 attribute grid.
        extra, = unpack_from("<H", data, 18)
        if sum(unpack_from("<4I", data)) + 20 + extra != len(data):
            raise ValueError(f"Unknown land layout in model {model}")
        tiles = inside if header == map_id else outside
        for n, value in enumerate(unpack_from("<1024H", data, 20 + extra)):
            tiles[index % width * 32 + n % 32, index // width * 32 + n // 32] = value
    return inside, outside


def adjacent(pos):
    return {(pos[0] + dx, pos[1] + dz) for dx, dz in DIRECTIONS}


def interaction_tiles(inside, pos):
    # A player can speak across a counter (behavior 0x80) but cannot walk on it.
    x, z = pos
    tiles = adjacent(pos)
    for dx, dz in DIRECTIONS:
        if inside.get((x + dx, z + dz), 0) & 255 == 0x80:
            tiles.add((x + dx * 2, z + dz * 2))
    return tiles


def position_conflict(objects, old, pos):
    occupants = [o for o in objects if o[12:14] == pos]
    if len(occupants) < 2:
        return False
    # Cherrygrove uses mutually exclusive open/closed staff on the same tile.
    return not (len(occupants) == 2 and {o[4] for o in occupants} == {789, 790}
                and all(o[1] == 336 and o[0] in old and old[o[0]][12:14] == pos
                        and old[o[0]][4] == o[4] for o in occupants))


def reachable(inside, outside, warps, obstacles):
    # Allow water traversal with field moves. Never walk backwards over ledges.
    def passable(value):
        return not value & BLOCKED and not 56 <= (value & 255) <= 59

    free = {p for p, value in inside.items() if passable(value)} - obstacles
    seen = {p for p in free if any(passable(outside.get(q, BLOCKED)) for q in adjacent(p))}
    for warp in warps:
        seen.update(free & (adjacent(warp) | {warp}))
    queue = deque(seen)
    while queue:
        x, z = queue.popleft()
        for dx, dz in DIRECTIONS:
            pos = x + dx, z + dz
            value = inside.get(pos, BLOCKED)
            jump = (value & 255) - 56
            if 0 <= jump < 4:
                if DIRECTIONS[jump] != (dx, dz) or value & BLOCKED:
                    continue
                pos = x + 2 * dx, z + 2 * dz
            if pos in free and pos not in seen:
                seen.add(pos)
                queue.append(pos)
    return seen


def main():
    rom = NintendoDSRom.fromFile("test.nds")
    original = NintendoDSRom.fromFile("rom.nds")
    matrices = NARC(rom.getFileByName("a/0/4/1")).files
    lands = NARC(rom.getFileByName("a/0/6/5")).files
    events = NARC(rom.getFileByName("a/0/3/2")).files
    base = NARC(original.getFileByName("a/0/3/2")).files
    headers = Path("base/arm9.bin").read_bytes()
    maps = defaultdict(list)
    for map_id in range(540):
        matrix, bank = unpack_from("<H10xH", headers, 0xF6BE0 + 24 * map_id + 4)
        if matrix < len(matrices):
            maps[bank].append((map_id, matrix))

    expected = {}
    for line in Path("data/route_aces.def").read_text().splitlines():
        if line.startswith("ROUTE_ACE("):
            route, bank, x, z = map(int, line[10:].split(",")[:4])
            expected[2192 + len(expected)] = (bank, x, z)
    failures = []
    checked = 0
    for bank, data in enumerate(events):
        if bank < len(base) and data == base[bank]:
            continue
        old = {obj[0]: obj for obj in parse_events(base[bank])[0]} if bank < len(base) else {}
        objects, warps, signs = parse_events(data)
        changed = [o for o in objects if o[0] not in old or old[o[0]][12:] != o[12:]
                   or (o[5] >= 2000 and old[o[0]][5] != o[5])]
        if not changed:
            continue
        obstacles = signs | {o[12:14] for o in objects if not o[4] or o in changed}
        accessible = set()
        for map_id, matrix in maps[bank]:
            inside, outside = terrain(matrices[matrix], map_id, lands)
            seen = reachable(inside, outside, warps, obstacles)
            for obj in changed:
                pos = obj[12:14]
                if not inside.get(pos, BLOCKED) & BLOCKED and interaction_tiles(inside, pos) & seen:
                    accessible.add(pos)
        for obj in changed:
            checked += 1
            pos = obj[12:14]
            script = obj[5]
            if 2192 <= script <= 2238 and expected.pop(script, None) != (bank, *pos):
                failures.append(f"Unexpected Ace {script} in bank {bank} at {pos}")
            if pos not in accessible or pos in signs | warps or position_conflict(objects, old, pos):
                failures.append(f"Check bank {bank}, script {script}, tile {pos}")
    if expected:
        failures.append(f"Missing Ace scripts {sorted(expected)}")
    print(f"Checked {checked} changed objects, {len(failures)} issues")
    if failures:
        raise SystemExit("\n".join(failures))


if __name__ == "__main__":
    main()
