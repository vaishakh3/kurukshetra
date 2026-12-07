"""Face designs for the principals, kept apart from the costume scripts so a face can be iterated on its own (see face_lab.py).
The faces are built for the people of the story: deep brown and rain-cloud skin, long lotus-petal eyes lined with kohl, strong straight noses, heavy drawn brows."""
ARJUNA = dict(
    macro=dict(gender=1.0, age=0.52, muscle=0.86, weight=0.42, height=0.62, proportions=0.9, race={"asian": 0.2, "caucasian": 0.8, "african": 0.0}),
    targets={"head-rectangular": 0.35, "head-fat-decr": 0.35, "chin-bones-incr": 0.6, "chin-prominent-incr": 0.3, "chin-width-incr": 0.3, "chin-jaw-drop-incr": 0.25,
             "l-cheek-bones-incr": 0.6, "r-cheek-bones-incr": 0.6, "l-cheek-volume-decr": 0.4, "r-cheek-volume-decr": 0.4,
             "nose-hump-incr": 0.3, "nose-scale-vert-incr": 0.35, "nose-point-down": 0.3, "nose-greek-incr": 0.3, "nose-scale-depth-incr": 0.25,
             "l-eye-scale-incr": 0.45, "r-eye-scale-incr": 0.45, "l-eye-corner2-up": 0.4, "r-eye-corner2-up": 0.4, "l-eye-height2-incr": 0.2, "r-eye-height2-incr": 0.2, "fu:eyeBlinkLeft": 0.16, "fu:eyeBlinkRight": 0.16,   # lids at rest over the iris: wide open with white all round, he looked startled
             "eyebrows-trans-down": 0.5, "eyebrows-angle-down": 0.15, "eyebrows-trans-forward": 0.4,
             "mouth-upperlip-volume-incr": 0.1, "mouth-lowerlip-volume-incr": 0.2, "mouth-scale-horiz-incr": 0.15, "mouth-cupidsbow-incr": 0.4, "mouth-scale-depth-incr": 0.2,
             "neck-scale-horiz-incr": 0.4},
    skin="middleage_asian_male", tone=(0.235, 0.135, 0.085), stubble=0.7, lip_tint=(1.15, 0.72, 0.62),
    chroma=1.0, life=1.0,
    marks=dict(brow=1.0, kohl=0.45, moustache=1.0, tilak="flame", brow_thick=0.0068))
# Krishna follows the painted and screen tradition: shyama, the slate blue of a rain cloud rather than a flat bright blue; a young, full oval face;
# long lotus-petal eyes under lowered lids; soft arched brows; and the held half smile.
KRISHNA = dict(
    macro=dict(gender=1.0, age=0.37, muscle=0.55, weight=0.42, height=0.58, proportions=0.95, race={"asian": 0.2, "caucasian": 0.8, "african": 0.0}),
    targets={"head-oval": 0.8, "head-scale-horiz-decr": 0.4, "chin-width-decr": 0.25, "chin-bones-decr": 0.0,
             "l-cheek-bones-incr": 0.2, "r-cheek-bones-incr": 0.2, "l-cheek-volume-incr": 0.2, "r-cheek-volume-incr": 0.2,
             "nose-scale-vert-incr": 0.2, "nose-greek-incr": 0.25, "nose-scale-horiz-decr": 0.45, "nose-nostrils-width-decr": 0.4, "nose-point-width-decr": 0.45, "nose-volume-decr": 0.5, "nose-flaring-decr": 0.3,
             "l-eye-scale-incr": 1.0, "r-eye-scale-incr": 1.0, "l-eye-corner2-up": 0.4, "r-eye-corner2-up": 0.4, "l-eye-height2-incr": 0.25, "r-eye-height2-incr": 0.25, "l-eye-height1-incr": 0.3, "r-eye-height1-incr": 0.3, "l-eye-height3-incr": 0.3, "r-eye-height3-incr": 0.3,
             "l-eye-trans-in": 0.3, "r-eye-trans-in": 0.3, "l-eye-bag-decr": 0.8, "r-eye-bag-decr": 0.8,
             "eyebrows-trans-up": 0.1, "eyebrows-angle-up": 0.1, "head-age-decr": 0.35,
             "mouth-angles-up": 0.5, "mouth-cupidsbow-incr": 0.5, "mouth-upperlip-volume-incr": 0.12, "mouth-lowerlip-volume-incr": 0.22, "mouth-scale-horiz-decr": 0.12,
             "fu:mouthSmileLeft": 0.42, "fu:mouthSmileRight": 0.42,
             "fu:eyeBlinkLeft": 0.27, "fu:eyeBlinkRight": 0.27},
    skin="young_asian_male", tone=(0.046, 0.071, 0.132), stubble=0.0, lip_tint=(2.9, 1.05, 1.0), chroma=0.12, life=0.25, pores=0.55,
    marks=dict(brow=1.0, kohl=0.5, kohl_width=0.0025, kohl_wing=0.005, moustache=0.0, tilak="urdhva", hair_col=(0.008, 0.008, 0.012), brow_arch=0.0095, brow_thick=0.0062, tilak_size=1.0))
KRISHNA["eyes"] = dict(iris=(0.11, 0.046, 0.018), sclera=(0.80, 0.75, 0.70)); KRISHNA["micro"] = 0.2; KRISHNA["even"] = 0.9; KRISHNA["brow_hair"] = 0.0
# the sculpt over the generated head, as (centre, radius, move) strokes placed from the nose tip (nz, ny), chin (cz) and mouth (mz)
KRISHNA["sculpt"] = lambda nz, ny, cz, mz, e: [
    ((0.058, ny + 0.062, mz - 0.012), 0.052, (-0.0040, 0.0, 0.0010)),    # jaw angles drawn in a little: a soft oval, not a square
    ((0.044, ny + 0.034, mz + 0.012), 0.032, (0.0004, -0.0008, 0.0003)), # cheeks young, but not a ball: the fullness is held under the bone
    ((0.0, ny + 0.022, cz + 0.010), 0.024, (0.0, -0.0026, 0.0006)),      # chin small but carried forward: a jaw line, not a round ball
    ((0.0, ny + 0.004, nz), 0.022, ("pinch", 0.26)),                     # nose tip and wings finer
    ((0.0, ny + 0.012, nz + 0.030), 0.024, (0.0, -0.0014, 0.0)),         # bridge straight
    ((0.0, ny + 0.018, mz + 0.006), 0.014, (0.0, -0.0012, 0.0010)),      # upper lip's bow lifted
    ((e[0], e[1] + 0.006, e[2]), 0.030, ("scale", (0.21, 0.0, 0.11))),   # large, long lotus eyes: lids, lashes and eyeball grown together about the eye's centre
    ((e[0] + 0.016, e[1] + 0.008, e[2] + 0.001), 0.014, (0.0012, 0.0, 0.0012)),  # outer corner drawn out and a touch up
    ((0.056, ny + 0.062, cz + 0.030), 0.055, (-0.0075, 0.0, 0.0)),       # lower jaw slimmer toward the chin
    ((0.0, ny + 0.008, nz - 0.001), 0.024, ("pinch", 0.30)),             # nostril wings closer
    ((0.047, ny + 0.030, nz + 0.020), 0.020, (0.0008, -0.0016, 0.0006)),  # cheekbones carried forward and out: structure under the skin
    ((0.040, ny + 0.040, mz + 0.002), 0.020, (-0.0014, 0.0014, 0.0)),     # the hollow under them, slight
    ((0.027, ny + 0.014, e[2] + 0.017), 0.020, (0.0, -0.0013, 0.0)),      # brow ridge: the eyes sit under it, not on the surface
]
# Cast templates (cast.py). Several named people share a template; these give each template its own face.
CAST = dict(
    Man=dict(targets={"head-oval": 0.3, "l-cheek-bones-incr": 0.4, "r-cheek-bones-incr": 0.4, "nose-scale-vert-incr": 0.25, "nose-nostrils-width-incr": 0.25, "nose-greek-incr": 0.2,
                      "l-eye-scale-incr": 0.35, "r-eye-scale-incr": 0.35, "l-eye-corner2-up": 0.3, "r-eye-corner2-up": 0.3, "mouth-lowerlip-volume-incr": 0.4, "mouth-upperlip-volume-incr": 0.455,
                      "eyebrows-trans-down": 0.3, "chin-bones-incr": 0.3},
             marks=dict(brow=1.0, kohl=0.35, moustache=0.9, tilak="flame", tilak_size=0.8, brow_thick=0.0062)),
    Soldier=dict(targets={"head-square": 0.45, "chin-width-incr": 0.4, "chin-bones-incr": 0.5, "nose-hump-incr": 0.35, "nose-width2-incr": 0.2, "nose-scale-vert-incr": 0.2,
                          "l-cheek-volume-decr": 0.4, "r-cheek-volume-decr": 0.4, "eyebrows-trans-down": 0.5, "eyebrows-angle-down": 0.25, "l-eye-scale-incr": 0.2, "r-eye-scale-incr": 0.2,
                          "mouth-scale-horiz-incr": 0.2, "mouth-lowerlip-volume-incr": 0.3, "neck-scale-horiz-incr": 0.4},
                 marks=dict(brow=1.0, kohl=0.3, moustache=1.0, tilak=None, brow_thick=0.0070)),
    Elder=dict(targets={"head-rectangular": 0.45, "nose-hump-incr": 0.45, "nose-scale-vert-incr": 0.4, "nose-point-down": 0.35, "l-cheek-bones-incr": 0.55, "r-cheek-bones-incr": 0.55,
                        "l-cheek-volume-decr": 0.5, "r-cheek-volume-decr": 0.5, "eyebrows-trans-down": 0.4, "l-eye-scale-incr": 0.2, "r-eye-scale-incr": 0.2, "chin-prominent-incr": 0.3},
               marks=dict(brow=0.9, kohl=0.25, moustache=1.0, tilak="tripundra", hair_col=(0.36, 0.36, 0.34), brow_thick=0.0075)),
    Youth=dict(targets={"head-oval": 0.7, "l-eye-scale-incr": 0.42, "r-eye-scale-incr": 0.42, "fu:eyeBlinkLeft": 0.14, "fu:eyeBlinkRight": 0.14, "l-eye-corner2-up": 0.5, "r-eye-corner2-up": 0.5, "l-eye-height2-incr": 0.2, "r-eye-height2-incr": 0.2,
                        "nose-scale-vert-incr": 0.15, "nose-width2-decr": 0.2, "nose-greek-incr": 0.2, "mouth-lowerlip-volume-incr": 0.5, "mouth-upperlip-volume-incr": 0.35, "mouth-cupidsbow-incr": 0.4,
                        "l-cheek-bones-incr": 0.3, "r-cheek-bones-incr": 0.3, "chin-width-decr": 0.2},
               marks=dict(brow=1.0, kohl=0.9, moustache=0.0, tilak="bindi", brow_arch=0.0045, brow_thick=0.0048), lip_tint=(1.45, 0.66, 0.62), scalp=dict(side=0.10, front=0.56)),
    # Ghatotkacha, "pot-headed and hairless": a great round bare skull, heavy brow shelf, broad flat nose bridge kept narrow at the tip, wide mouth, long pointed ears
    Ghatotkacha=dict(targets={"head-round": 0.7, "head-scale-horiz-incr": 0.45, "head-back-scale-depth-incr": 0.5, "forehead-scale-vert-incr": 0.6, "forehead-temple-incr": 0.4, "chin-width-incr": 0.8, "chin-bones-incr": 0.9,
                              "chin-prognathism-incr": 0.35, "chin-jaw-drop-incr": 0.4, "eyebrows-trans-down": 0.9, "eyebrows-angle-down": 0.6, "eyebrows-trans-forward": 0.8, "l-eye-scale-incr": 0.45, "r-eye-scale-incr": 0.45,
                              "nose-hump-incr": 0.5, "nose-scale-vert-incr": 0.3, "nose-volume-incr": 0.35, "mouth-scale-horiz-incr": 0.8, "mouth-lowerlip-volume-incr": 0.3, "l-cheek-bones-incr": 0.8, "r-cheek-bones-incr": 0.8,
                              "l-ear-shape-pointed": 0.9, "r-ear-shape-pointed": 0.9, "l-ear-scale-incr": 0.8, "r-ear-scale-incr": 0.8, "l-ear-wing-incr": 0.5, "r-ear-wing-incr": 0.5, "l-ear-lobe-incr": 0.8, "r-ear-lobe-incr": 0.8,
                              "neck-scale-horiz-incr": 1.0, "neck-scale-depth-incr": 0.8},
                     scalp=dict(front=9, side=9, back=9), stubble=0.25, lip_tint=(1.05, 0.72, 0.70),
                     marks=dict(brow=1.0, kohl=0.9, moustache=1.5, tilak="flame", tilak_size=1.3, brow_thick=0.0095)),
    Boy=dict(targets={"head-round": 0.5, "l-eye-scale-incr": 0.6, "r-eye-scale-incr": 0.6, "l-cheek-volume-incr": 0.4, "r-cheek-volume-incr": 0.4, "nose-scale-vert-decr": 0.2, "chin-width-decr": 0.2, "mouth-lowerlip-volume-incr": 0.3},
             marks=dict(brow=0.9, kohl=0.35, moustache=0.0, tilak=None, brow_thick=0.0046), stubble=0.0),
    # named people who used to share a template
    Bhima=dict(targets={"head-square": 0.6, "chin-width-incr": 0.6, "chin-bones-incr": 0.6, "chin-jaw-drop-incr": 0.3, "nose-width2-incr": 0.45, "nose-nostrils-width-incr": 0.4, "nose-volume-incr": 0.3,
                        "l-cheek-volume-incr": 0.3, "r-cheek-volume-incr": 0.3, "eyebrows-trans-down": 0.6, "eyebrows-angle-down": 0.35, "mouth-scale-horiz-incr": 0.35,
                        "mouth-lowerlip-volume-incr": 0.45, "neck-scale-horiz-incr": 0.8, "neck-scale-depth-incr": 0.6, "l-eye-scale-incr": 0.15, "r-eye-scale-incr": 0.15},
               marks=dict(brow=1.0, kohl=0.3, moustache=1.0, tilak="flame", tilak_size=1.0, brow_thick=0.0080)),
    Yudhishthira=dict(targets={"head-oval": 0.5, "head-rectangular": 0.25, "nose-scale-vert-incr": 0.4, "nose-greek-incr": 0.35, "nose-width2-decr": 0.2, "l-cheek-bones-incr": 0.35, "r-cheek-bones-incr": 0.35,
                               "l-cheek-volume-decr": 0.3, "r-cheek-volume-decr": 0.3, "l-eye-scale-incr": 0.4, "r-eye-scale-incr": 0.4, "l-eye-corner2-down": 0.25, "r-eye-corner2-down": 0.25,
                               "eyebrows-angle-up": 0.3, "mouth-scale-horiz-decr": 0.15, "mouth-lowerlip-volume-incr": 0.25, "chin-height-incr": 0.3},
                      marks=dict(brow=1.0, kohl=0.4, moustache=1.6, tilak="urdhva", tilak_size=0.7, brow_thick=0.0056, brow_arch=0.0042)),
    Drona=dict(targets={"head-triangular": 0.35, "head-rectangular": 0.2, "nose-hump-incr": 0.6, "nose-point-down": 0.5, "nose-scale-vert-incr": 0.3, "nose-width2-decr": 0.2,
                        "l-cheek-bones-incr": 0.7, "r-cheek-bones-incr": 0.7, "l-cheek-volume-decr": 0.7, "r-cheek-volume-decr": 0.7, "eyebrows-trans-down": 0.55, "eyebrows-angle-down": 0.3,
                        "mouth-scale-horiz-decr": 0.2, "chin-prominent-incr": 0.4, "chin-width-decr": 0.3, "l-eye-scale-decr": 0.15, "r-eye-scale-decr": 0.15},
               marks=dict(brow=1.0, kohl=0.2, moustache=1.0, tilak="tripundra", brow_thick=0.0066)),
    Nakula=dict(targets={"head-oval": 0.6, "head-diamond": 0.2, "nose-scale-vert-incr": 0.2, "nose-width2-decr": 0.3, "nose-greek-incr": 0.4, "l-cheek-bones-incr": 0.5, "r-cheek-bones-incr": 0.5,
                         "l-eye-scale-incr": 0.5, "r-eye-scale-incr": 0.5, "l-eye-corner2-up": 0.45, "r-eye-corner2-up": 0.45, "mouth-upperlip-volume-incr": 0.3, "mouth-lowerlip-volume-incr": 0.4,
                         "mouth-cupidsbow-incr": 0.3, "chin-width-decr": 0.25, "chin-bones-incr": 0.2},
                marks=dict(brow=1.0, kohl=0.6, moustache=0.0, tilak="bindi", tilak_size=0.8, brow_arch=0.0044, brow_thick=0.0054)),
    Kripa=dict(targets={"head-rectangular": 0.5, "nose-scale-vert-incr": 0.5, "nose-hump-incr": 0.25, "nose-width2-decr": 0.25, "l-cheek-volume-decr": 0.5, "r-cheek-volume-decr": 0.5,
                        "l-cheek-bones-incr": 0.3, "r-cheek-bones-incr": 0.3, "eyebrows-angle-up": 0.25, "l-eye-corner2-down": 0.3, "r-eye-corner2-down": 0.3, "chin-height-incr": 0.4,
                        "mouth-scale-horiz-decr": 0.25},
               marks=dict(brow=1.0, kohl=0.2, moustache=0.9, tilak="tripundra", brow_thick=0.0058)),
    Shalya=dict(targets={"head-round": 0.4, "head-square": 0.3, "nose-width2-incr": 0.35, "nose-volume-incr": 0.35, "nose-nostrils-width-incr": 0.3, "l-cheek-volume-incr": 0.45, "r-cheek-volume-incr": 0.45,
                         "chin-width-incr": 0.45, "chin-jaw-drop-incr": 0.35, "eyebrows-trans-down": 0.35, "mouth-scale-horiz-incr": 0.3, "mouth-lowerlip-volume-incr": 0.4, "neck-scale-horiz-incr": 0.5,
                         "l-eye-scale-decr": 0.1, "r-eye-scale-decr": 0.1},
                marks=dict(brow=1.0, kohl=0.35, moustache=1.0, tilak="flame", tilak_size=1.1, brow_thick=0.0076)),
    # Satyaki of the Vrishnis: a seasoned commander and a father of grown sons; a long firm face, strong nose, level brows
    Satyaki=dict(targets={"head-oval": 0.35, "head-rectangular": 0.25, "nose-scale-vert-incr": 0.35, "nose-greek-incr": 0.3, "nose-width2-decr": 0.1, "l-cheek-bones-incr": 0.45, "r-cheek-bones-incr": 0.45,
                          "l-cheek-volume-decr": 0.25, "r-cheek-volume-decr": 0.25, "chin-bones-incr": 0.35, "chin-width-incr": 0.2, "eyebrows-trans-down": 0.25, "l-eye-scale-incr": 0.25, "r-eye-scale-incr": 0.25,
                          "mouth-lowerlip-volume-incr": 0.25, "neck-scale-horiz-incr": 0.3},
                 marks=dict(brow=1.0, kohl=0.35, moustache=1.0, tilak="urdhva", tilak_size=0.85, brow_thick=0.0068)),
    # Dhrishtadyumna of Panchala, the commander: a young prince's face, lean and sharp, high cheekbones, straight narrow nose, hard jaw
    Dhrishtadyumna=dict(targets={"head-diamond": 0.35, "head-oval": 0.2, "nose-greek-incr": 0.4, "nose-width2-decr": 0.3, "nose-scale-vert-incr": 0.2, "l-cheek-bones-incr": 0.6, "r-cheek-bones-incr": 0.6,
                                 "l-cheek-volume-decr": 0.4, "r-cheek-volume-decr": 0.4, "chin-bones-incr": 0.3, "chin-jaw-drop-incr": 0.2, "eyebrows-angle-up": 0.3, "mouth-scale-horiz-decr": 0.15},
                        marks=dict(brow=1.0, kohl=0.4, moustache=0.7, tilak="flame", tilak_size=1.0, brow_thick=0.0064)),
    # Visoka, Bhima's driver: a lean working man past forty, weathered, broad nose, hollow cheeks, worried brows
    Visoka=dict(targets={"head-rectangular": 0.3, "nose-width2-incr": 0.3, "nose-volume-incr": 0.2, "l-cheek-volume-decr": 0.5, "r-cheek-volume-decr": 0.5, "l-cheek-bones-incr": 0.3, "r-cheek-bones-incr": 0.3,
                         "eyebrows-angle-down": 0.35, "chin-width-decr": 0.2, "mouth-lowerlip-volume-incr": 0.2, "neck-scale-horiz-decr": 0.2},
                marks=dict(brow=1.0, kohl=0.0, moustache=1.0, tilak=None, brow_thick=0.0070)),
    # Shankha, Virata's last son: barely twenty, a round open face not yet set, soft jaw, full mouth, no moustache to speak of
    Shankha=dict(targets={"head-round": 0.35, "head-oval": 0.25, "l-cheek-volume-incr": 0.3, "r-cheek-volume-incr": 0.3, "chin-width-decr": 0.2, "nose-width2-decr": 0.15, "nose-scale-vert-decr": 0.15,
                          "l-eye-scale-incr": 0.3, "r-eye-scale-incr": 0.3, "eyebrows-trans-up": 0.2, "mouth-upperlip-volume-incr": 0.25, "mouth-lowerlip-volume-incr": 0.3},
                 marks=dict(brow=1.0, kohl=0.35, moustache=0.25, tilak="flame", tilak_size=0.9, brow_thick=0.0058)),
    # Virata, king of the Matsyas: an old king gone heavy, broad square face, full cheeks, wide short nose, a heavy white moustache
    Virata=dict(targets={"head-square": 0.45, "head-round": 0.2, "l-cheek-volume-incr": 0.45, "r-cheek-volume-incr": 0.45, "nose-width2-incr": 0.3, "nose-volume-incr": 0.25, "nose-scale-vert-decr": 0.1,
                         "chin-width-incr": 0.35, "chin-jaw-drop-incr": 0.2, "eyebrows-trans-down": 0.2, "mouth-scale-horiz-incr": 0.15, "neck-scale-horiz-incr": 0.45, "neck-double-incr": 0.4},
                marks=dict(brow=1.0, kohl=0.2, moustache=1.0, tilak="urdhva", tilak_size=0.9, brow_thick=0.0072)),
    # Abhimanyu, son of Arjuna and Subhadra: sixteen, his father's oval face not yet hardened, wide clear eyes, soft cheeks, short straight nose, full mouth, no moustache
    Abhimanyu=dict(targets={"head-oval": 0.5, "head-round": 0.2, "l-eye-scale-incr": 0.35, "r-eye-scale-incr": 0.35, "l-cheek-volume-incr": 0.2, "r-cheek-volume-incr": 0.2, "nose-scale-vert-decr": 0.2,
                            "nose-width2-decr": 0.2, "chin-width-decr": 0.25, "chin-bones-decr": 0.15, "mouth-lowerlip-volume-incr": 0.3, "mouth-upperlip-volume-incr": 0.15, "eyebrows-trans-up": 0.1, "neck-scale-horiz-decr": 0.2},
                   marks=dict(brow=1.0, kohl=0.35, moustache=0.0, tilak="urdhva", tilak_size=0.7, brow_arch=0.002, brow_thick=0.0056)),
    # Karna: mid-thirties, lean long face, high cheekbones, straight high-bridged nose, level brows, firm narrow mouth, trimmed moustache; a face that gives nothing away
    Karna=dict(targets={"head-oval": 0.35, "head-rectangular": 0.25, "l-cheek-bones-incr": 0.4, "r-cheek-bones-incr": 0.4, "l-cheek-volume-decr": 0.3, "r-cheek-volume-decr": 0.3, "nose-hump-incr": 0.15, "nose-scale-vert-incr": 0.25,
                        "nose-width2-decr": 0.15, "chin-bones-incr": 0.2, "chin-width-decr": 0.1, "mouth-scale-horiz-decr": 0.1, "mouth-lowerlip-volume-decr": 0.1, "fu:eyeBlinkLeft": 0.12, "fu:eyeBlinkRight": 0.12},
               marks=dict(brow=1.0, kohl=0.15, moustache=0.55, tilak="urdhva", tilak_size=0.6, brow_thick=0.0064)),
    # Jayadratha, king of Sindhu: about forty, heavy square face, low straight brows, thick nose, wide thin mouth, full moustache
    Jayadratha=dict(targets={"head-square": 0.5, "head-rectangular": 0.2, "nose-width2-incr": 0.3, "nose-volume-incr": 0.3, "nose-hump-incr": 0.2, "chin-width-incr": 0.35, "chin-bones-incr": 0.3, "eyebrows-trans-down": 0.4,
                             "fu:eyeBlinkLeft": 0.15, "fu:eyeBlinkRight": 0.15, "mouth-scale-horiz-incr": 0.3, "mouth-lowerlip-volume-decr": 0.2, "neck-scale-horiz-incr": 0.3, "l-cheek-bones-incr": 0.2, "r-cheek-bones-incr": 0.2},
                    marks=dict(brow=1.0, kohl=0.0, moustache=1.0, tilak=None, brow_thick=0.0078)),
    # Iravan, son of Arjuna and the Naga princess Ulupi: about nineteen, long narrow face, large long eyes tilted up at the corner, fine straight nose, full mouth, almost no moustache
    Iravan=dict(targets={"head-oval": 0.6, "head-diamond": 0.2, "l-eye-scale-incr": 0.4, "r-eye-scale-incr": 0.4, "l-eye-corner2-up": 0.45, "r-eye-corner2-up": 0.45, "fu:eyeBlinkLeft": 0.1, "fu:eyeBlinkRight": 0.1,
                         "nose-scale-vert-incr": 0.2, "nose-width2-decr": 0.3, "nose-greek-incr": 0.25, "l-cheek-bones-incr": 0.4, "r-cheek-bones-incr": 0.4, "l-cheek-volume-decr": 0.2, "r-cheek-volume-decr": 0.2,
                         "chin-width-decr": 0.25, "mouth-lowerlip-volume-incr": 0.3, "mouth-upperlip-volume-incr": 0.2, "neck-scale-horiz-decr": 0.15},
                marks=dict(brow=1.0, kohl=0.6, moustache=0.15, tilak="bindi", tilak_size=0.8, brow_arch=0.003, brow_thick=0.0054)),
    # Vetra, a spearman of the king's ring: early twenties, a broad plain farm face, heavy brows, short wide nose, strong jaw, thin first moustache
    Vetra=dict(targets={"head-square": 0.35, "head-round": 0.15, "nose-width2-incr": 0.35, "nose-scale-vert-decr": 0.2, "nose-volume-incr": 0.2, "chin-width-incr": 0.3, "chin-bones-incr": 0.2,
                        "eyebrows-trans-down": 0.3, "eyebrows-angle-down": 0.2, "l-cheek-bones-incr": 0.25, "r-cheek-bones-incr": 0.25, "mouth-scale-horiz-incr": 0.2, "mouth-lowerlip-volume-incr": 0.25},
               marks=dict(brow=1.0, kohl=0.0, moustache=0.45, tilak=None, brow_thick=0.0074)),
    # Harita, a scout: about thirty, thin and sun-dark, long narrow face, sharp hooked nose, hollow cheeks, narrow watchful eyes
    Harita=dict(targets={"head-oval": 0.3, "head-triangular": 0.3, "nose-hump-incr": 0.45, "nose-scale-vert-incr": 0.3, "nose-width2-decr": 0.2, "l-cheek-volume-decr": 0.6, "r-cheek-volume-decr": 0.6,
                         "l-cheek-bones-incr": 0.45, "r-cheek-bones-incr": 0.45, "chin-width-decr": 0.35, "fu:eyeBlinkLeft": 0.18, "fu:eyeBlinkRight": 0.18, "neck-scale-horiz-decr": 0.3, "mouth-scale-horiz-decr": 0.15},
                marks=dict(brow=1.0, kohl=0.0, moustache=0.8, tilak=None, brow_thick=0.0060)),
    # Kuvala, the water-master: past fifty, stout, round soft face, full cheeks, broad nose, grey moustache
    Kuvala=dict(targets={"head-round": 0.55, "l-cheek-volume-incr": 0.5, "r-cheek-volume-incr": 0.5, "nose-width2-incr": 0.35, "nose-volume-incr": 0.3, "chin-width-incr": 0.2, "neck-double-incr": 0.45,
                         "neck-scale-horiz-incr": 0.35, "eyebrows-trans-up": 0.15, "mouth-scale-horiz-incr": 0.15, "mouth-lowerlip-volume-incr": 0.2},
                marks=dict(brow=1.0, kohl=0.0, moustache=1.0, tilak="urdhva", tilak_size=0.7, brow_thick=0.0068)),
    # Shikhandi, prince of Panchala, born Drupada's daughter: fine-boned oval face, clean jaw, no moustache, level brows, long straight nose, a firm narrow mouth
    Shikhandi=dict(targets={"head-oval": 0.5, "head-diamond": 0.15, "l-cheek-bones-incr": 0.35, "r-cheek-bones-incr": 0.35, "l-cheek-volume-decr": 0.25, "r-cheek-volume-decr": 0.25, "chin-width-decr": 0.3,
                            "nose-scale-vert-incr": 0.25, "nose-width2-decr": 0.25, "l-eye-scale-incr": 0.2, "r-eye-scale-incr": 0.2, "fu:eyeBlinkLeft": 0.12, "fu:eyeBlinkRight": 0.12,
                            "mouth-scale-horiz-decr": 0.2, "mouth-lowerlip-volume-incr": 0.15, "eyebrows-trans-down": 0.15, "neck-scale-horiz-decr": 0.25},
                   marks=dict(brow=1.0, kohl=0.5, moustache=0.0, tilak="flame", tilak_size=0.85, brow_thick=0.0056), stubble=0.0),
    # Manika, an old woman of the river people: small round weathered face, heavy lids, broad flat nose, thin mouth
    Manika=dict(targets={"head-round": 0.45, "head-oval": 0.2, "fu:eyeBlinkLeft": 0.28, "fu:eyeBlinkRight": 0.28, "nose-width2-incr": 0.3, "nose-scale-vert-decr": 0.2, "nose-volume-incr": 0.2,
                         "l-cheek-volume-decr": 0.45, "r-cheek-volume-decr": 0.45, "l-cheek-bones-incr": 0.35, "r-cheek-bones-incr": 0.35, "mouth-lowerlip-volume-decr": 0.3, "mouth-upperlip-volume-decr": 0.3,
                         "eyebrows-trans-down": 0.2, "chin-width-decr": 0.1},
                marks=dict(brow=1.0, kohl=0.25, moustache=0.0, tilak=None, brow_thick=0.0044), lip_tint=(1.2, 0.8, 0.74), scalp=dict(side=0.10, front=0.56)),
    # Alambusha, the rakshasa: a long heavy skull, deep brow, hooked nose, wide thin mouth, pointed ears; gaunt where Ghatotkacha is broad
    Alambusha=dict(targets={"head-rectangular": 0.6, "head-scale-vert-incr": 0.4, "forehead-scale-vert-incr": 0.5, "chin-bones-incr": 0.8, "chin-prognathism-incr": 0.3, "chin-jaw-drop-incr": 0.5,
                            "eyebrows-trans-down": 0.9, "eyebrows-angle-down": 0.7, "eyebrows-trans-forward": 0.7, "nose-hump-incr": 0.8, "nose-scale-vert-incr": 0.5, "nose-greek-incr": 0.3,
                            "mouth-scale-horiz-incr": 0.7, "mouth-lowerlip-volume-decr": 0.3, "l-cheek-bones-incr": 0.8, "r-cheek-bones-incr": 0.8, "l-cheek-volume-decr": 0.7, "r-cheek-volume-decr": 0.7,
                            "l-ear-shape-pointed": 0.9, "r-ear-shape-pointed": 0.9, "l-ear-scale-incr": 0.6, "r-ear-scale-incr": 0.6},
                   marks=dict(brow=1.0, kohl=0.9, moustache=0.6, tilak=None, brow_thick=0.0078)),
    # Girika, keeper of the Matsya butts: an old servant, long thin face, heavy nose, sunken cheeks
    Girika=dict(targets={"head-rectangular": 0.4, "head-oval": 0.2, "nose-hump-incr": 0.35, "nose-volume-incr": 0.3, "nose-scale-vert-incr": 0.25, "l-cheek-volume-decr": 0.6, "r-cheek-volume-decr": 0.6,
                         "eyebrows-trans-down": 0.3, "chin-bones-incr": 0.2, "mouth-scale-horiz-decr": 0.15, "neck-scale-horiz-decr": 0.3},
                marks=dict(brow=1.0, kohl=0.0, moustache=1.0, tilak=None, brow_thick=0.0066)))
