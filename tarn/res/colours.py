"""The colours of the night. Each is (red, green, blue), and the console can show 0-7 of each.

Every place has four sets: how it begins and how it ends, both in broken and in still water.
The game mixes them. The first palette is the mist, the second the water, the third what is really
there, and the fourth is the boats' reflections.
"""

MIST_AND_WATER = "backdrop sky1 sky2 sky3 sky4 sky5 hill hill_haze tree_back tree_front tree_edge house window star moon reed".split()
BOATS = "none outline hull_dark hull coat_dark coat coat_band skin hood oar flame glow ring ring_faint smudge smudge_faint".split()


def palette(names, **colours):
    return [colours.get(name, (0, 0, 0)) for name in names]


def mist(thick, thin, behind, ghost, faint):
    return palette(MIST_AND_WATER, backdrop=behind, sky1=thick, sky2=thin, sky3=behind, sky4=behind, sky5=behind, hill=faint, hill_haze=faint,
                   tree_back=faint, tree_front=ghost, tree_edge=faint, house=ghost, window=faint, star=behind, moon=behind, reed=ghost)


def broken(skies, shore, trees_behind):
    """In broken water, the shore is only a dark shape. What gives the way away takes the colour of the
    water around it: the lantern, lit windows, reeds, stars and the moon."""
    names = {f"sky{i + 1}": c for i, c in enumerate(skies)}
    far, near = skies[1], skies[3]
    names |= dict(hill=far, hill_haze=far, tree_back=trees_behind, tree_front=shore, tree_edge=shore, house=shore, window=shore, star=near, moon=near, reed=near)
    return palette(MIST_AND_WATER, **names)


def boat(shade, smudge, smudge_faint):
    dim = lambda *c: tuple(v * shade for v in c)
    return palette(BOATS, outline=dim(0, 0, 1), hull_dark=dim(2, 1, 2), hull=dim(4, 3, 3), coat_dark=dim(1, 2, 3), coat=dim(2, 3, 5), coat_band=dim(6, 6, 6),
                   skin=dim(5, 4, 4), hood=dim(2, 3, 4), oar=dim(6, 4.9, 3.2), flame=(7, 7, 4), glow=(7, 4, 1), ring=dim(6, 6, 7), ring_faint=dim(4, 4, 6),
                   smudge=smudge, smudge_faint=smudge_faint)


def mirrored(water, strength, smudge, smudge_faint):
    """The boats' reflections: their own colours, taken towards the water's."""
    names = ("outline hull_dark hull coat_dark coat coat_band skin hood oar ring ring_faint").split()
    own = dict(zip(BOATS, boat(1, smudge, smudge_faint)))
    # Darker, and a little bluer. With eight steps of each colour, plain darkening turns grey into green.
    mixed = {n: tuple(w + (o * 0.6 + tint - w) * strength for o, w, tint in zip(own[n], water, (0, -0.3, 0.6))) for n in names}
    # Not quite the water's colour even when they are gone, or yellow light would come back through green.
    warm = {n: own[n] if strength else (water[0] + 0.4, water[1] - 0.4, water[2] - 0.4) for n in ("flame", "glow")}
    return palette(BOATS, **mixed, **warm, smudge=smudge, smudge_faint=smudge_faint)


def place(mist_colours, broken_water, still_water, shade, water, smudges):
    boats = boat(shade, *smudges)
    return [mist_colours + broken_water + boats + mirrored(water, 0, *smudges),
            mist_colours + still_water + boats + mirrored(water, 1, *smudges)]


DUSK_SKIES = [(4, 3, 4), (3.6, 3, 4), (3, 2.4, 4), (2, 2, 4), (2, 2, 3)]
NIGHT_SKIES = [(2, 2, 3), (1.6, 2, 3), (1, 1.4, 3), (1, 1, 3), (0, 1, 2)]

LAKE_DUSK = place(
    mist((5, 4, 5), (4, 4, 5), (4, 3, 5), (3, 2, 4), (3.6, 3, 4)),
    broken(DUSK_SKIES, (1, 1, 3), (2, 1.4, 3)),
    palette(MIST_AND_WATER, sky1=(7, 5, 3), sky2=(6, 4, 4), sky3=(4, 3, 4), sky4=(3, 2, 4), sky5=(1, 1, 3), hill=(3, 2, 4), hill_haze=(4, 3, 4),
            tree_back=(1, 1, 3), tree_front=(0, 0, 1), tree_edge=(1, 2, 2), house=(2, 1, 1), window=(7, 5, 1), star=(6, 5, 5), moon=(7, 7, 5), reed=(0, 1, 1)),
    1, (2, 2, 4), ((3, 3, 5), (6, 5, 4)))

LAKE_NIGHT = place(
    mist((2, 3, 4), (2, 2, 4), (1, 2, 3), (1, 1, 2), (1, 1, 3)),
    broken(NIGHT_SKIES, (0, 0, 2), (0, 1, 2)),
    palette(MIST_AND_WATER, sky1=(2, 3, 5), sky2=(1, 2, 4), sky3=(1, 1, 4), sky4=(0, 1, 3), sky5=(0, 0, 2), hill=(1, 1, 3), hill_haze=(1, 2, 4),
            tree_back=(0, 1, 2), tree_front=(0, 0, 1), tree_edge=(0, 1, 1), house=(0, 0, 1), window=(7, 5, 1), star=(5, 5, 7), moon=(7, 7, 6), reed=(0, 0, 1)),
    0.8, (1, 1, 3), ((2, 2, 4), (4, 4, 4)))


def sky(skies, cloud, belly):
    """The real sky. Until dawn it's all the colour of mist."""
    return palette(MIST_AND_WATER, backdrop=skies[0], **{f"sky{i + 1}": c for i, c in enumerate(skies)}, hill=belly, hill_haze=cloud)


def sea(skies, cloud, belly, glint):
    return palette(MIST_AND_WATER, **{f"sky{i + 1}": c for i, c in enumerate(skies)}, hill=belly, hill_haze=cloud, tree_edge=glint)


FIRST_LIGHT = (3, 4, 5)
SEA_FIRST_LIGHT = place(
    sky([(5, 5, 6), (4, 4, 6), FIRST_LIGHT, FIRST_LIGHT, FIRST_LIGHT], FIRST_LIGHT, FIRST_LIGHT),
    sea([(3, 4, 5), (3, 4, 5), (2.6, 3, 5), (2, 3, 4.4), (1.4, 2, 4)], (3, 3.6, 5), (3, 3.6, 5), (4, 5, 6)),
    sea([(6, 5, 6), (5, 5, 6), (3, 4, 6), (2, 3, 5), (1, 2, 4)], (5, 5, 6), (4, 4, 6), (5, 6, 7)),
    0.9, (2, 3, 5), ((3, 4, 5), (5, 5, 6)))

SEA_SUNRISE = place(
    sky([(7, 6, 3), (7, 5, 4), (6, 5, 6), (4, 5, 7), (2, 4, 7)], (7, 7, 5), (7, 4, 4)),
    sea([(6, 5, 4), (5, 4, 5), (4, 4, 6), (3, 4, 6), (2, 3, 5)], (5, 4, 5), (5, 4, 5), (7, 6, 5)),
    sea([(7, 5, 3), (6, 4, 4), (5, 4, 5), (3, 4, 6), (1, 3, 6)], (7, 6, 5), (6, 3, 4), (7, 7, 5)),
    1, (3, 4, 6), ((3, 4, 5), (5, 5, 6)))
