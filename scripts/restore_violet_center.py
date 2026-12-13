"""Remove the retired lobby shortcuts from previously patched Violet scripts."""
from pathlib import Path
import sys


def restore(path: Path, rom: str) -> None:
    if not path.read_bytes().endswith(b"VIOLET_QOL\0\0"):
        return
    # The old patch overwrote three offsets in the original script table.
    from ndspy.narc import NARC
    from ndspy.rom import NintendoDSRom

    scripts = NintendoDSRom.fromFile(rom).getFileByName("a/0/1/2")
    path.write_bytes(NARC(scripts).files[860])


if __name__ == "__main__":
    restore(Path(sys.argv[1]), sys.argv[2])
