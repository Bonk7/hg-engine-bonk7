"""Build three display states per route from the same list as the Ace battles."""
from pathlib import Path
import re
import sys

items = dict(re.findall(r"^#define ITEM_(\w+)\s+(\d+)", Path("include/constants/item.h").read_text(), re.M))
names = Path(sys.argv[1]).read_text().splitlines()
pages = []
for line in Path("data/route_aces.def").read_text().splitlines():
    if not line.startswith("ROUTE_ACE("):
        continue
    route, _, _, _, trainer, _, _, _, _, _, prize = line[10:-1].split(", ")
    for status in ("Challenge available", "Prize ready to collect", "Prize collected"):
        pages.append(r"\n".join((f"Route {route} - Ace {trainer}", status, f"Prize: {names[int(items[prize])]}")))
for line in Path("data/route_ace_rematches.def").read_text().splitlines():
    if not line.startswith("ACE_REMATCH("):
        continue
    route, _, trainer, _, _, prize, *_ = line[12:-1].split(", ")
    for status in ("Rematch available", "Rematch prize waiting", "Rematch complete"):
        pages.append(r"\n".join((f"Route {route} - Ace {trainer}", status, f"Prize: {names[int(items[prize])]}")))
Path(sys.argv[2]).write_text("\n".join(pages) + "\n")
