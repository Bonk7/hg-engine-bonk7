"""Verify the Evolution Ball and evolution chain bounds in a packed test.nds."""
from pathlib import Path
from struct import unpack_from

from ndspy.narc import NARC
from ndspy.rom import NintendoDSRom


def main():
    rom = NintendoDSRom.fromFile("test.nds")
    items = NARC(rom.getFileByName("a/0/1/7")).files
    icons = NARC(rom.getFileByName("a/0/1/8")).files
    names = Path("data/text/222.txt").read_text().splitlines()
    ball = names.index("Evolution Ball")
    nest = names.index("Nest Ball")
    assert unpack_from("<H", items[ball])[0] == 7500
    assert items[ball][2:] == items[names.index("Dark Ball")][2:]
    assert icons[2 * ball + 2:2 * ball + 4] == icons[2 * nest + 2:2 * nest + 4]
    overlay = rom.loadArm9Overlays(idsToLoad=[153])[153]
    assert overlay.ramAddress == 0x023C0400 and 0 < overlay.ramSize <= 0x3C00
    assert overlay.data == Path("build/output_CaptureBallEffects.bin").read_bytes()

    evolutions = NARC(rom.getFileByName("a/0/3/4")).files
    forms = NARC(rom.getFileByName("a/0/2/8")).files[11]

    def targets(index):
        data = evolutions[index]
        assert len(data) >= 9 * 6
        for offset in range(0, 9 * 6, 6):
            method, _, target = unpack_from("<HHH", data, offset)
            if not method:
                continue
            species, form = target & 0x7FF, target >> 11
            assert 0 < species < len(forms) // 64, (index, species)
            if form:
                mapped = unpack_from("<H", forms, 64 * species + (form - 1) * 2)[0]
                # Unavailable Alcremie patterns must fall back to Vanilla Cream.
                if not mapped or mapped & 0x8000:
                    assert (species, form) in {(919, 7), (919, 8)}
                else:
                    species = mapped
            yield species

    for index in range(len(evolutions)):
        for second in targets(index):
            for final in targets(second):
                # No family may silently outgrow the two-step capture loop.
                assert not list(targets(final)), (index, second, final)
    print(f"Checked Evolution Ball, overlay and {len(evolutions)} evolution records")


if __name__ == "__main__":
    main()
