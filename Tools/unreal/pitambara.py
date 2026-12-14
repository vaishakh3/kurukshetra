"""Bake Krishna's woven shoulder and waist cloth (NumPy, SciPy, Pillow)."""
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter


def bake(out, n=1024):
    rng = np.random.default_rng(18)
    tau = 2 * np.pi
    y, x = (np.indices((n, n)) + .5) / n

    def noise(sigma):
        sample = gaussian_filter(rng.standard_normal(x.shape), sigma, mode="wrap")
        return sample / sample.std()

    # UVs run along the shoulder. The narrower top of the drape uses V=.26 to .77.
    across = np.minimum(y, 1-y)
    phase = tau*x
    t = y + .008*np.sin(phase + 12*y) + .005*np.cos(2*phase - 9*y)
    folds = np.zeros_like(x)
    for pos, radius, amplitude in ((.17,.015,.44), (.32,.019,.66), (.398,.034,.81),
                                   (.52,.014,.37), (.58,.023,.9), (.68,.013,.43), (.84,.026,.51)):
        crease = (t-pos + .01*np.sin(phase+pos*23)) / radius
        folds += amplitude * (.78 + .22*np.cos(phase+pos*33)) * (
            .55*np.exp(-((crease-1.5)/1.5)**2) - np.exp(-crease**2))

    # A pair of red selvedges, each with a gold lotus bud and two petals per repeat.
    d = np.minimum(abs(across-.291), abs(across-.05))
    along = 2*((x*9) % 1)-1
    v = np.where(across < .17, across-.05, across-.291) / .024
    a = abs(along)
    red = (d < .026) | (abs(d-.04) < .003)
    gold = ((abs(v) + a*2.9 < .87)
            | ((abs(v - 1.7*a + .91) + .75*abs(a-.46) < .37) & (a < .79))
            | (abs(d-.021) < .002) | (abs(d-.032) < .002))
    # Spaced florets rather than a uniform field of dots.
    u = (x*5 + .5*np.floor(y*6)) % 1 - .5
    w = (y*6) % 1 - .5
    r = np.hypot(u, w)
    petals = (r < .135 + .042*np.cos(6*np.arctan2(w, u))) & (r > .04) & (across > .35)
    weave = np.sin(tau*216*x)*np.sin(tau*264*y)
    grain = noise(.6)
    dye = noise((1, 14))*.016 + noise(11)*.023 + .026*grain + .04*weave
    color = np.full((n, n, 3), (179., 115., 26.))
    color[petals] = (214, 159, 61)
    color[red] = (123, 43, 21)
    color[gold] = (224, 172, 77)
    color *= (1 + dye + .27*np.minimum(folds, 0))[...,None]
    relief = gaussian_filter(.61*gold + .32*red + .48*petals, 1.2, mode="wrap")
    h = 7*folds + relief + .075*weave + .042*grain
    nx, ny = [(np.roll(h, 1, axis) - np.roll(h, -1, axis))*.5 for axis in (1, 0)]
    normal = np.stack((nx, ny, np.ones_like(nx)), axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    for suffix, pixels in (("D", color), ("N", 127.5 * (normal+1))):
        Image.fromarray(np.rint(pixels).clip(0, 255).astype("uint8")).save(out/f"Krishna_Pit_{suffix}.png")


if __name__ == "__main__":
    folder = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb/Pitambara"
    folder.mkdir(parents=True, exist_ok=True)
    bake(folder)
