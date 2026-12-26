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


def broken(skies, trace):
    """In broken water, everything takes the colour of the water around it."""
    names = {f"sky{i + 1}": c for i, c in enumerate(skies)}
    far, near = skies[1], skies[3]
    names |= dict(hill=far, hill_haze=far, tree_back=skies[2], tree_front=trace, tree_edge=skies[2], house=trace, window=trace, star=near, moon=near, reed=near)
    return palette(MIST_AND_WATER, **names)


def boat(shade=1.0):
    dim = lambda *c: tuple(v * shade for v in c)
    return palette(BOATS, outline=dim(0, 0, 1), hull_dark=dim(2, 1, 2), hull=dim(4, 3, 3), coat_dark=dim(1, 2, 3), coat=dim(2, 3, 5), coat_band=dim(6, 6, 6),
                   skin=dim(5, 4, 4), hood=dim(2, 3, 4), oar=dim(5, 4, 4), flame=(7, 7, 4), glow=(7, 4, 1), ring=dim(6, 6, 7), ring_faint=dim(4, 4, 6),
                   smudge=dim(3, 3, 4), smudge_faint=dim(4, 4, 5))


def mirrored(water, strength, smudge, smudge_faint):
    """The boats' reflections: their own colours, taken towards the water's."""
    names = ("outline hull_dark hull coat_dark coat coat_band skin hood oar ring ring_faint").split()
    own = dict(zip(BOATS, boat()))
    # Darker, and a little bluer. With eight steps of each colour, plain darkening turns grey into green.
    mixed = {n: tuple(w + (o * 0.6 + tint - w) * strength for o, w, tint in zip(own[n], water, (0, -0.3, 0.6))) for n in names}
    warm = {n: tuple(w + (o - w) * (1 if strength else 0) for o, w in zip(own[n], water)) for n in ("flame", "glow")}
    return palette(BOATS, **mixed, **warm, smudge=smudge, smudge_faint=smudge_faint)


def place(mist_colours, broken_water, still_water, boats, water, smudges):
    return [mist_colours + broken_water + boats + mirrored(water, 0, *smudges),
            mist_colours + still_water + boats + mirrored(water, 1, *smudges)]


DUSK_SKIES = [(4, 3, 4), (3.6, 3, 4), (3, 2.4, 4), (2, 2, 4), (2, 2, 3)]
NIGHT_SKIES = [(2, 2, 3), (1.6, 2, 3), (1, 1.4, 3), (1, 1, 3), (0, 1, 2)]

LAKE_DUSK = place(
    mist((5, 4, 5), (4, 4, 5), (4, 3, 5), (3, 2, 4), (3.6, 3, 4)),
    broken(DUSK_SKIES, (3, 2.2, 4)),
    palette(MIST_AND_WATER, sky1=(7, 5, 3), sky2=(6, 4, 4), sky3=(4, 3, 4), sky4=(3, 2, 4), sky5=(1, 1, 3), hill=(3, 2, 4), hill_haze=(4, 3, 4),
            tree_back=(1, 1, 3), tree_front=(0, 0, 1), tree_edge=(1, 2, 2), house=(2, 1, 1), window=(7, 5, 1), star=(6, 5, 5), moon=(7, 7, 5), reed=(0, 1, 1)),
    boat(), (2, 2, 4), ((3, 3, 4), (3, 3, 5)))

LAKE_NIGHT = place(
    mist((2, 3, 4), (2, 2, 4), (1, 2, 3), (1, 1, 2), (1, 1, 3)),
    broken(NIGHT_SKIES, (1, 1.2, 3)),
    palette(MIST_AND_WATER, sky1=(2, 3, 5), sky2=(1, 2, 4), sky3=(1, 1, 4), sky4=(0, 1, 3), sky5=(0, 0, 2), hill=(1, 1, 3), hill_haze=(1, 2, 4),
            tree_back=(0, 1, 2), tree_front=(0, 0, 1), tree_edge=(0, 1, 1), house=(0, 0, 1), window=(7, 5, 1), star=(5, 5, 7), moon=(7, 7, 6), reed=(0, 0, 1)),
    boat(0.8), (1, 1, 3), ((1, 2, 3), (2, 2, 4)))
