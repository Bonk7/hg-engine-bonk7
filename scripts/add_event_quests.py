"""Place the regional event researchers and gift NPCs."""
from pathlib import Path
import sys

from patch_mega_story import add_quest_object


QUEST_SIGN = 1052


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    # Fixed IDs so the common script can stage the departure in Ilex Forest.
    ilex = directory / "2_114"
    add_quest_object(ilex, 10, 21, 1051, 2263, 2917, local_id=90)
    add_quest_object(ilex, 14, 21, 1040, 2264, 2918, local_id=91)
    for bank, x, z, sprite, script, *hide_flag in (
        (169, 4, 24, 99, 2260),   # Dark Cave, Route 31 side researcher
        (169, 8, 21, QUEST_SIGN, 2261),   # Scratches by the path
        (169, 7, 12, QUEST_SIGN, 2262, 2915),  # Dunsparce burrow
        (39, 347, 166, 328, 2250),  # Route 38, farm worker
        (39, 322, 173, QUEST_SIGN, 2251),   # Stripped stalks
        (39, 300, 185, 1017, 2252, 2901), # Farfetch'd
        (44, 649, 200, 344, 2253),  # Route 45, hiker
        (44, 655, 199, QUEST_SIGN, 2254),   # First bridge sign
        (44, 661, 199, QUEST_SIGN, 2255),   # Second bridge sign
        (44, 662, 201, QUEST_SIGN, 2256, 2905),  # Gligar ledge
        (17, 1413, 305, 347, 2257), # Route 12, fisherman
        (17, 1426, 318, QUEST_SIGN, 2258),  # Tide line
        (17, 1412, 334, QUEST_SIGN, 2259, 2909), # Kingler shell pile
        (107, 13, 28, QUEST_SIGN, 2244),  # Sprout Tower notice
        (150, 10, 16, QUEST_SIGN, 2245),  # Sprout Tower beam mark
        (150, 12, 13, 352, 2246),  # Falkner
        (5, 14, 25, QUEST_SIGN, 2247),    # Burned Tower notice
        (204, 22, 17, QUEST_SIGN, 2248),  # Burned Tower lantern sign
        (204, 25, 17, 355, 2249),  # Morty
        (116, 25, 14, 99, 2239),  # Mt. Mortar entrance survey
        (237, 18, 46, QUEST_SIGN, 2240),  # Mt. Mortar 2F survey marker
        (118, 27, 48, 99, 2241),  # Whirl Islands survey
        (228, 18, 36, QUEST_SIGN, 2242),  # Whirl Islands B1F tide marker
        (148, 25, 27, 1050, 2188),  # Union Cave: Onix and its three singing stones
        (148, 19, 23, 84, 2189),
        (148, 24, 28, 84, 2190),
        (148, 23, 26, 84, 2191),
        (424, 9, 14, 99, 2182),   # Pewter Museum
        (158, 3, 4, 325, 2183),  # Kurt's house
        (129, 8, 4, 341, 2184),  # Mahogany east house
        (93, 50, 84, 344, 2187),  # National Park
        (292, 5, 7, 99, 2185),   # Ruins of Alph research center
    ):
        add_quest_object(directory / f"2_{bank:03d}", x, z, sprite, script, *hide_flag)

    # Officer, western suspect, eastern suspect. Both suspects wear civilian clothes.
    cases = {
        33: (34, (464, 469), (453, 471, 345), (469, 463, 346)),
        37: (38, (392, 217), (387, 207, 41), (396, 195, 42)),
        48: (147, (102, 340), (84, 322, 333), (102, 346, 325)),
        6: (11, (1298, 273), (1292, 268, 348), (1305, 282, 327)),
        7: (12, (1263, 239), (1254, 240, 341), (1267, 247, 37)),
    }
    source = Path(__file__).resolve().parents[1] / "data/rocket_cases.def"
    routes = [int(line.split(",")[0].split("(")[1]) for line in source.read_text().splitlines()
              if line.startswith("ROCKET_CASE(")]
    if routes != list(cases):
        raise ValueError("Rocket case scripts and placements must be in the same order")
    for index, route in enumerate(routes):
        bank, officer, west, east = cases[route]
        for offset, (x, z, sprite) in enumerate(((*officer, 34), west, east)):
            add_quest_object(directory / f"2_{bank:03d}", x, z, sprite, 2267 + index * 3 + offset)

    source = Path(__file__).resolve().parents[1] / "data/route_aces.def"
    rows = [line.removeprefix("ROUTE_ACE(").removesuffix(")").split(", ")
            for line in source.read_text().splitlines() if line.startswith("ROUTE_ACE(")]
    routes = [int(row[0]) for row in rows]
    if routes != [route for route in range(1, 49) if route != 23]:
        raise ValueError("Expected one Ace per HeartGold route in script order")
    for index, row in enumerate(rows):
        bank, x, z = map(int, row[1:4])
        sprite = {"M": 324, "F": 327}[row[5]]
        add_quest_object(directory / f"2_{bank:03d}", x, z, sprite, 2192 + index)
