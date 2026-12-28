"""The colours of the night. Each is (red, green, blue), and the console can show 0-7 of each.

The lake has four sets: dusk and night, both dark and glowing.
The game mixes them. The first palette is the mist, the second the water, the third what is really
there, and the fourth is what the water reflects of it.
"""

MIST_AND_WATER = "backdrop sky1 sky2 sky3 sky4 sky5 hill hill_haze tree_back tree_front tree_edge house window star moon pad".split()
BOATS = "none outline hull_dark hull coat_dark coat coat_band skin hood oar flame glow ring ring_faint feather feather_shade".split()


LIT_WINDOW = (7, 5, 1)


def palette(names, **colours):
    return [colours.get(name, (0, 0, 0)) for name in names]


def mist(thick, thin, behind, ghost, faint):
    return palette(MIST_AND_WATER, backdrop=behind, sky1=thick, sky2=thin, sky3=behind, sky4=behind, sky5=behind, hill=faint, hill_haze=faint,
                   tree_back=faint, tree_front=ghost, tree_edge=faint, house=ghost, window=faint,
                   star=(2, 1.2, 2), moon=LIT_WINDOW, pad=(3.4, 2.4, 2.4))  # the cabin's walls, window and trim, see lake.py


def boat(shade):
    dim = lambda *c: tuple(v * shade for v in c)
    return palette(BOATS, outline=dim(0, 0, 1), hull_dark=dim(2, 1, 2), hull=dim(4, 3, 3), coat_dark=dim(1, 2, 3), coat=dim(2, 3, 5), coat_band=dim(6, 6, 6),
                   skin=dim(5, 4, 4), hood=dim(2, 3, 4), oar=dim(6, 4.9, 3.2), flame=(7, 7, 4), glow=(7, 4, 1), ring=dim(6, 6, 7), ring_faint=dim(4, 4, 6),
                   feather=(6, 6, 7), feather_shade=(4, 4, 6))


def mirrored(water, strength):
    """The boats' reflections: their own colours, taken towards the water's."""
    names = ("outline hull_dark hull coat_dark coat coat_band skin hood oar ring ring_faint feather feather_shade").split()
    own = dict(zip(BOATS, boat(1)))
    # Darker, and a little bluer. With eight steps of each colour, plain darkening turns grey into green.
    mixed = {n: tuple(w + (o * 0.6 + tint - w) * strength for o, w, tint in zip(own[n], water, (0, -0.3, 0.6))) for n in names}
    # Not quite the water's colour even when they are gone, or yellow light would come back through green.
    warm = {n: own[n] if strength else (water[0] + 0.4, water[1] - 0.4, water[2] - 0.4) for n in ("flame", "glow")}
    return palette(BOATS, **mixed, **warm)


def waiting_stars(skies):
    """The colours of the stars that haven't come out yet, see lake.py."""
    return dict(hill_haze=skies[2], tree_edge=skies[3], house=skies[4])


def water(skies, shore, trees_behind, hills, star, moon, pad, window):
    return palette(MIST_AND_WATER, **{f"sky{i + 1}": c for i, c in enumerate(skies)}, hill=hills, tree_back=trees_behind, tree_front=shore,
                   **waiting_stars(skies), window=window, star=star, moon=moon, pad=pad)


MOONLIGHT = dict(ring=(4, 7, 7), ring_faint=(1, 5, 6))


def lake(night_mist, lit_mist, dark_skies, glowing_skies, shore, trees, hills, pad):
    """The water is dark until something stirs it. When it glows, everything on the shore is a dark shape against it."""
    def state(mist_colours, skies, water_colours, reflections):
        boats = boat(0.85)
        for name, colour in MOONLIGHT.items():
            boats[BOATS.index(name)] = colour
        return mist(*mist_colours) + water_colours + boats + reflections
    dark = water(dark_skies, (0, 0, 1), (0, 0, 1.6), (0, 0.4, 2), (5, 5, 7), (6, 6, 5), (0, 1, 1), LIT_WINDOW)
    glowing = water(glowing_skies, shore, trees, hills, glowing_skies[0], (7, 7, 6), pad, LIT_WINDOW)
    unlit = state(night_mist, dark_skies, dark, mirrored(dark_skies[3], 0.35))
    lit = state(lit_mist, glowing_skies, glowing, mirrored(glowing_skies[3], 0.9))
    return [unlit, halfway(unlit, lit)]


def halfway(dark, light):
    """The glow stops at a deep blue. Any brighter, and it wouldn't be night, and the stars wouldn't show."""
    return [tuple(d + (l - d) * 0.47 for d, l in zip(*pair)) for pair in zip(dark, light)]


LAKE_DUSK = lake(
    ((1, 1, 3), (1, 1, 2.6), (0, 1, 2), (0, 0, 1.6), (0, 1, 2.4)),
    ((1, 3, 4), (1, 2, 4), (1, 2, 3), (0, 1, 2), (0, 2, 3)),
    [(0, 1, 2.6), (0, 0.6, 2.4), (0, 0, 2.2), (0, 0, 2), (0, 0, 1.4)],
    [(4, 7, 6), (2, 6, 6), (1, 4.6, 6), (0, 3, 5), (0, 1.6, 4)],
    (0, 1, 2), (0, 2.4, 3.6), (1, 4, 5), (0, 2, 2))

LAKE_NIGHT = lake(
    ((1, 1, 3), (1, 1, 2.6), (0.4, 0.8, 2), (0, 0, 1.6), (0.4, 0.8, 2.4)),
    ((2, 2.4, 5), (1.4, 2, 4), (1, 1.6, 4), (0, 0.6, 2), (1, 1.6, 3.4)),
    [(0.2, 0.6, 2.6), (0, 0.4, 2.4), (0, 0, 2.2), (0, 0, 2), (0, 0, 1.4)],
    [(4, 6, 7), (3, 5, 7), (1.4, 3.6, 7), (0.6, 2.4, 6), (0, 1.2, 4)],
    (0, 0.4, 2), (0.8, 1.8, 4), (1.4, 3, 5.6), (0.4, 1, 2.4))


# The stars when they shine, from the horizon and up.
STARLIGHT = [(7, 7, 7), (6, 6, 7), (5, 5, 7)]
