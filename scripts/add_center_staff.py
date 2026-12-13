"""Reuse the link counters for team services and keep the separate Shiny Trial host."""

from pathlib import Path
import struct
import sys

from patch_mega_story import remove_generated_objects

TRAINING = 2074
MOVE_DESK = 2079
SETTINGS = 2265
LEAGUE_TEAM_DESK = 2266
SHINY_TRIAL_SCRIPT = 2081
NURSE_SPRITE = 335
LINK_RECEPTIONIST = 336
SHINY_TRIAL_HOST_SPRITE = 344
OBJECT = struct.Struct("<14HI")

# Center ground floors share one lobby layout. The Pokémon League has
# its own layout and healing counter.
CENTER_LOBBIES = (
    66, 78, 153, 160, 163, 178, 212, 222, 232, 264, 315, 350,
    363, 383, 389, 420, 428, 435, 453, 460, 463, 466, 480, 486,
)
LEAGUE = 271


def assign_counters(path: Path, bank: int) -> None:
    # Old builds added a separate team attendant. Keep every other local ID intact.
    remove_generated_objects(path, {MOVE_DESK: 0}, sprite=341)
    data = bytearray(path.read_bytes())
    offset = 4 + 20 * struct.unpack_from("<I", data)[0]
    count = struct.unpack_from("<I", data, offset)[0]
    desks = {(2, 4): TRAINING, (6, 4): MOVE_DESK, (11, 4): SETTINGS}
    if bank == LEAGUE:
        desks = {(3, 13): LEAGUE_TEAM_DESK, (19, 13): SETTINGS}
    found = set()
    for i in range(count):
        start = offset + 4 + i * OBJECT.size
        obj = OBJECT.unpack_from(data, start)
        if obj[1] != LINK_RECEPTIONIST or obj[12:14] not in desks:
            continue
        # Cherrygrove swaps two receptionists according to story flags.
        # Give both variants the same service without touching their flags.
        pos = obj[12:14]
        found.add(pos)
        struct.pack_into("<H", data, start + 10, desks[pos])
    if found != desks.keys():
        raise ValueError(f"{path}: missing link counters {desks.keys() - found}")
    path.write_bytes(data)


def add_staff_member(path: Path, x: int, z: int, sprite: int, script: int) -> None:
    data = path.read_bytes()
    count_offset = 4 + 20 * struct.unpack_from("<I", data)[0]
    count = struct.unpack_from("<I", data, count_offset)[0]
    start = count_offset + 4
    end = start + count * OBJECT.size
    objects = list(OBJECT.iter_unpack(data[start:end]))
    if not any(obj[1] == NURSE_SPRITE for obj in objects):
        raise ValueError(f"{path}: missing the Pokémon Center nurse")
    staff = [obj for obj in objects if obj[5] == script]
    if staff:
        if len(staff) != 1 or staff[0][1] != sprite or staff[0][12:14] != (x, z):
            raise ValueError(f"{path}: unexpected staff member for script {script}")
        return

    warp_count = struct.unpack_from("<I", data, end)[0]
    warps = [struct.unpack_from("<HH", data, end + 4 + j * 12) for j in range(warp_count)]
    if (x, z) in warps or any(
        abs(x - obj[12]) <= obj[10] and abs(z - obj[13]) <= obj[11] for obj in objects
    ):
        raise ValueError(f"{path}: staff position ({x}, {z}) is occupied")

    local_id = max(obj[0] for obj in objects) + 1
    attendant = OBJECT.pack(local_id, sprite, 15, 0, 0, script, 1,
                            0, 0, 0, 0, 0, x, z, 0)
    path.write_bytes(data[:count_offset] + struct.pack("<I", count + 1)
                     + data[start:end] + attendant + data[end:])


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    for bank in (*CENTER_LOBBIES, LEAGUE):
        path = directory / f"2_{bank:03d}"
        assign_counters(path, bank)
        # Two lobbies have an existing pedestrian at the default host position.
        host_x, host_z = (4, 21) if bank == LEAGUE else (7 if bank in (153, 212) else 6, 14)
        add_staff_member(path, host_x, host_z, SHINY_TRIAL_HOST_SPRITE, SHINY_TRIAL_SCRIPT)
