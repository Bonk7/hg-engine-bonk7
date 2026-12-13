"""Check the first leader teams and packed Dark Ball data after building test.nds."""
import re
from pathlib import Path
from struct import unpack_from

from ndspy.narc import NARC
from ndspy.rom import NintendoDSRom


def main():
    trainers = Path("data/Trainers.c").read_text()
    aces = {}
    for team in re.split(r"^    \[\d+\] =", trainers, flags=re.MULTILINE):
        leader = re.search(r"trainerClass = TRAINERCLASS_LEADER_(\w+)", team)
        if leader and leader[1] not in aces:
            aces[leader[1]] = max(map(int, re.findall(r"\.level = (\d+)", team)))
    johto = "FALKNER BUGSY WHITNEY MORTY CHUCK JASMINE PRYCE CLAIR".split()
    levels = [aces.pop(name) for name in johto] + sorted(aces.values()) + [100]
    source = Path("src/individual/CaptureBallEffects.c").read_text()
    table = source.split("levels[] = {")[1].split("}")[0]
    assert len(levels) == 17 and levels == list(map(int, re.findall(r"\d+", table))), levels

    rom = NintendoDSRom.fromFile("test.nds")
    items = NARC(rom.getFileByName("a/0/1/7")).files
    icons = NARC(rom.getFileByName("a/0/1/8")).files
    texts = NARC(rom.getFileByName("a/0/2/7")).files
    names = Path("data/text/222.txt").read_text().splitlines()
    dark = names.index("Dark Ball")
    assert items[dark] == items[names.index("Shiny Ball")]
    assert icons[2 * dark + 2][:4] == b"RGCN" and icons[2 * dark + 3][:4] == b"RLCN"
    assert icons[2 * dark + 2:2 * dark + 4] == icons[28:30]  # Dusk Ball art
    assert icons[2 * dark + 2:2 * dark + 4] != icons[-4:-2]
    assert len(icons) == 2 * len(names) + 6  # Includes dummy and return.
    assert unpack_from("<H", texts[222])[0] == len(names)
    for bank in (221, 223, 224):
        assert unpack_from("<H", texts[bank])[0] == len(names) - names.index("Shiny Ball")
    print("Dark Ball item, icons, text and levels verified", levels)


if __name__ == "__main__":
    main()
