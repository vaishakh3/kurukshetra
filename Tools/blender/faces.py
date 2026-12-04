"""Face designs for the principals, kept apart from the costume scripts so a face can be iterated on its own (see face_lab.py).
The faces are built for the people of the story: deep brown and rain-cloud skin, long lotus-petal eyes lined with kohl, full lips, strong straight noses, heavy drawn brows."""
ARJUNA = dict(
    macro=dict(gender=1.0, age=0.52, muscle=0.86, weight=0.42, height=0.62, proportions=0.9, race={"asian": 0.20, "caucasian": 0.44, "african": 0.36}),
    targets={"head-rectangular": 0.35, "head-fat-decr": 0.35, "chin-bones-incr": 0.6, "chin-prominent-incr": 0.3, "chin-width-incr": 0.3, "chin-jaw-drop-incr": 0.25,
             "l-cheek-bones-incr": 0.6, "r-cheek-bones-incr": 0.6, "l-cheek-volume-decr": 0.4, "r-cheek-volume-decr": 0.4,
             "nose-hump-incr": 0.3, "nose-scale-vert-incr": 0.35, "nose-point-down": 0.3, "nose-greek-incr": 0.3, "nose-nostrils-width-incr": 0.15, "nose-scale-depth-incr": 0.25,
             "l-eye-scale-incr": 0.45, "r-eye-scale-incr": 0.45, "l-eye-corner2-up": 0.4, "r-eye-corner2-up": 0.4, "l-eye-height2-incr": 0.4, "r-eye-height2-incr": 0.4,
             "eyebrows-trans-down": 0.5, "eyebrows-angle-down": 0.15, "eyebrows-trans-forward": 0.4,
             "mouth-upperlip-volume-incr": 0.35, "mouth-lowerlip-volume-incr": 0.5, "mouth-scale-horiz-incr": 0.15, "mouth-cupidsbow-incr": 0.4, "mouth-scale-depth-incr": 0.2,
             "neck-scale-horiz-incr": 0.4},
    skin="middleage_asian_male", tone=(0.255, 0.128, 0.068), stubble=0.7, lip_tint=(1.15, 0.72, 0.62),
    chroma=1.0,
    marks=dict(brow=1.0, kohl=0.6, moustache=1.0, tilak="flame", brow_thick=0.0068))
KRISHNA = dict(
    macro=dict(gender=1.0, age=0.40, muscle=0.62, weight=0.42, height=0.58, proportions=0.9, race={"asian": 0.24, "caucasian": 0.42, "african": 0.34}),
    targets={"head-oval": 0.9, "head-scale-horiz-decr": 0.35, "head-fat-decr": 0.3, "chin-jaw-drop-incr": 0.3, "chin-width-decr": 0.1, "chin-bones-incr": 0.2, "l-cheek-bones-incr": 0.35, "r-cheek-bones-incr": 0.35, "l-cheek-volume-incr": 0.15, "r-cheek-volume-incr": 0.15, "chin-prominent-incr": 0.25,
             "nose-scale-vert-incr": 0.25, "nose-greek-incr": 0.35, "nose-point-down": 0.15, "nose-width2-decr": 0.15,
             "l-eye-scale-incr": 0.6, "r-eye-scale-incr": 0.6, "l-eye-corner2-up": 0.6, "r-eye-corner2-up": 0.6, "l-eye-height2-incr": 0.25, "r-eye-height2-incr": 0.25, "l-eye-trans-out": 0.2, "r-eye-trans-out": 0.2,
             "eyebrows-angle-up": 0.25, "eyebrows-trans-up": 0.15,
             "mouth-angles-up": 0.6, "mouth-cupidsbow-incr": 0.5, "mouth-upperlip-volume-incr": 0.4, "mouth-lowerlip-volume-incr": 0.55, "mouth-dimples-in": 0.3},
    skin="young_asian_male", tone=(0.060, 0.105, 0.215), stubble=0.0, lip_tint=(1.9, 0.62, 0.80), chroma=0.12,
    marks=dict(brow=1.0, kohl=0.95, moustache=0.0, tilak="urdhva", hair_col=(0.008, 0.008, 0.012), brow_arch=0.0048, brow_thick=0.0068, tilak_size=0.72))
# Cast templates (cast.py). Several named people share a template; these give each template its own face.
CAST = dict(
    Man=dict(targets={"head-oval": 0.3, "l-cheek-bones-incr": 0.4, "r-cheek-bones-incr": 0.4, "nose-scale-vert-incr": 0.25, "nose-nostrils-width-incr": 0.25, "nose-greek-incr": 0.2,
                      "l-eye-scale-incr": 0.35, "r-eye-scale-incr": 0.35, "l-eye-corner2-up": 0.3, "r-eye-corner2-up": 0.3, "mouth-lowerlip-volume-incr": 0.4, "mouth-upperlip-volume-incr": 0.25,
                      "eyebrows-trans-down": 0.3, "chin-bones-incr": 0.3},
             marks=dict(brow=1.0, kohl=0.35, moustache=0.9, tilak="flame", tilak_size=0.8, brow_thick=0.0062)),
    Soldier=dict(targets={"head-square": 0.45, "chin-width-incr": 0.4, "chin-bones-incr": 0.5, "nose-hump-incr": 0.35, "nose-width2-incr": 0.2, "nose-scale-vert-incr": 0.2,
                          "l-cheek-volume-decr": 0.4, "r-cheek-volume-decr": 0.4, "eyebrows-trans-down": 0.5, "eyebrows-angle-down": 0.25, "l-eye-scale-incr": 0.2, "r-eye-scale-incr": 0.2,
                          "mouth-scale-horiz-incr": 0.2, "mouth-lowerlip-volume-incr": 0.3, "neck-scale-horiz-incr": 0.4},
                 marks=dict(brow=1.0, kohl=0.3, moustache=1.0, tilak=None, brow_thick=0.0070)),
    Elder=dict(targets={"head-rectangular": 0.45, "nose-hump-incr": 0.45, "nose-scale-vert-incr": 0.4, "nose-point-down": 0.35, "l-cheek-bones-incr": 0.55, "r-cheek-bones-incr": 0.55,
                        "l-cheek-volume-decr": 0.5, "r-cheek-volume-decr": 0.5, "eyebrows-trans-down": 0.4, "l-eye-scale-incr": 0.2, "r-eye-scale-incr": 0.2, "chin-prominent-incr": 0.3},
               marks=dict(brow=0.9, kohl=0.25, moustache=1.0, tilak="tripundra", hair_col=(0.36, 0.36, 0.34), brow_thick=0.0075)),
    Youth=dict(targets={"head-oval": 0.7, "l-eye-scale-incr": 0.7, "r-eye-scale-incr": 0.7, "l-eye-corner2-up": 0.5, "r-eye-corner2-up": 0.5, "l-eye-height2-incr": 0.2, "r-eye-height2-incr": 0.2,
                        "nose-scale-vert-incr": 0.15, "nose-width2-decr": 0.2, "nose-greek-incr": 0.2, "mouth-lowerlip-volume-incr": 0.5, "mouth-upperlip-volume-incr": 0.35, "mouth-cupidsbow-incr": 0.4,
                        "l-cheek-bones-incr": 0.3, "r-cheek-bones-incr": 0.3, "chin-width-decr": 0.2},
               marks=dict(brow=1.0, kohl=0.9, moustache=0.0, tilak="bindi", brow_arch=0.0045, brow_thick=0.0048), lip_tint=(1.45, 0.66, 0.62)),
    # named people who used to share a template
    Bhima=dict(targets={"head-square": 0.6, "chin-width-incr": 0.6, "chin-bones-incr": 0.6, "chin-jaw-drop-incr": 0.3, "nose-width2-incr": 0.45, "nose-nostrils-width-incr": 0.4, "nose-volume-incr": 0.3,
                        "l-cheek-volume-incr": 0.3, "r-cheek-volume-incr": 0.3, "eyebrows-trans-down": 0.6, "eyebrows-angle-down": 0.35, "mouth-scale-horiz-incr": 0.35,
                        "mouth-lowerlip-volume-incr": 0.45, "neck-scale-horiz-incr": 0.8, "neck-scale-depth-incr": 0.6, "l-eye-scale-incr": 0.15, "r-eye-scale-incr": 0.15},
               marks=dict(brow=1.0, kohl=0.3, moustache=1.0, tilak="flame", tilak_size=1.0, brow_thick=0.0080)),
    Yudhishthira=dict(targets={"head-oval": 0.5, "head-rectangular": 0.25, "nose-scale-vert-incr": 0.4, "nose-greek-incr": 0.35, "nose-width2-decr": 0.2, "l-cheek-bones-incr": 0.35, "r-cheek-bones-incr": 0.35,
                               "l-cheek-volume-decr": 0.3, "r-cheek-volume-decr": 0.3, "l-eye-scale-incr": 0.4, "r-eye-scale-incr": 0.4, "l-eye-corner2-down": 0.25, "r-eye-corner2-down": 0.25,
                               "eyebrows-angle-up": 0.3, "mouth-scale-horiz-decr": 0.15, "mouth-lowerlip-volume-incr": 0.25, "chin-height-incr": 0.3},
                      marks=dict(brow=1.0, kohl=0.4, moustache=0.75, tilak="urdhva", tilak_size=0.7, brow_thick=0.0056, brow_arch=0.0042)),
    Drona=dict(targets={"head-triangular": 0.35, "head-rectangular": 0.2, "nose-hump-incr": 0.6, "nose-point-down": 0.5, "nose-scale-vert-incr": 0.3, "nose-width2-decr": 0.2,
                        "l-cheek-bones-incr": 0.7, "r-cheek-bones-incr": 0.7, "l-cheek-volume-decr": 0.7, "r-cheek-volume-decr": 0.7, "eyebrows-trans-down": 0.55, "eyebrows-angle-down": 0.3,
                        "mouth-scale-horiz-decr": 0.2, "chin-prominent-incr": 0.4, "chin-width-decr": 0.3, "l-eye-scale-decr": 0.15, "r-eye-scale-decr": 0.15},
               marks=dict(brow=1.0, kohl=0.2, moustache=1.0, tilak="tripundra", brow_thick=0.0066)))
