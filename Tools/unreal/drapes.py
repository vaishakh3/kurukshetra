"""Weave three upper cloths for the shared Youth rig. Bake with NumPy, SciPy and Pillow."""
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter


def bake(folder, n=1024):
    rng = np.random.default_rng(711)
    tau = np.pi * 2
    v, u = (np.indices((n, n)) + .5) / n
    # The centre of the cloth crosses the UV seam; its edges are near U=±.46.
    x = (u + .5) % 1 - .5
    edge = abs(x)

    def grain(scale):
        a = gaussian_filter(rng.standard_normal(x.shape), scale, mode="wrap")
        return a / a.std()

    folds = np.zeros_like(u)
    for i, (p, width, strength) in enumerate([
            (-.385, .017, .6), (-.288, .037, .78), (-.14, .023, 1),
            (-.035, .031, .71), (.042, .013, .55), (.19, .027, .8), (.36, .018, .65)]):
        wave = tau * v + 2.37 * i
        crease = (x - p + .026*np.sin(wave) + .012*np.sin(wave*2)) / width
        folds += strength * (.65 + .35*np.cos(wave)) * (
            .4*np.exp(-((crease-1.45)/1.4)**2) - np.exp(-crease**2))
    weave = np.sin(172*tau*u) * np.cos(232*tau*v)
    slub = grain((.5, 19))
    fleck = grain(.6)
    dye = 1 + .047*weave + .038*slub + .044*fleck + .031*grain(9) + .33*folds
    border = (edge > .294) & (edge < .416)
    piping = (abs(edge-.276) < .004) | (abs(edge-.421) < .006) | (abs(edge-.305) < .005)
    h = 9*folds + .075*weave + .045*fleck + .05*slub + gaussian_filter(.52*piping + .27*border, 1)
    nx, ny = [(np.roll(h, 1, axis)-np.roll(h, -1, axis))*.5 for axis in (1, 0)]
    normal = np.stack((nx, ny, np.ones_like(nx)), axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)

    def save(name, rgb):
        Image.fromarray(np.rint(rgb).clip(0, 255).astype("uint8")).save(folder/(name+".png"))

    save("Drape_N", 127.5*(1+normal))

    def fabric(name, ground, band, thread, pattern, centre):
        col = np.full((*x.shape, 3), ground, dtype=float)
        col[border] = band
        col[piping | (border & pattern)] = thread
        col[centre & (edge < .25)] = thread
        save(name+"_D", col*dye[..., None])

    # A fish swims towards each shoulder, with an eye, gill and a forked tail.
    across = (edge-.359)/.045
    along = ((np.sign(x)*v*8) % 1 - .5)*2
    a = along - .18
    fish = (a/.66)**2 + (across/.73)**2 < 1
    fish |= (along < -.35) & (abs(across) < (-along-.33)*1.6) & (along > -.66-.26*abs(across))
    fish &= ((along-.55)**2 + (across-.12)**2 > .009) & (abs(along-.31-.32*across**2) > .036)
    fish |= (abs(across) > .44) & (abs(across) < .93) & (abs(along-.04) < .32-.26*abs(across))
    bud = (v*6 + .5*np.floor(u*5)) % 1 - .5
    stem = (u*5) % 1 - .5
    fabric("Ila", (39,69,80), (128,41,28), (216,164,85), fish,
           abs(bud)*2.7 + abs(stem) < .145)

    vine = np.sin(tau*10*v)
    leaf = (abs(across-.42*vine) < .095) | (abs(across+.5*vine) < .42*(abs(vine)-.29))
    fabric("Sudha", (177,118,55), (72,52,34), (231,190,114), leaf,
           (np.hypot(stem, bud*2.7) < .2) & (np.hypot(stem, bud*2.7) > .12))
    chevron = abs((v*24+.42*abs(across)) % 1 - .5) < .135
    fabric("Roha", (111,42,29), (60,34,26), (183,136,81), chevron, abs(edge-.2) < .003)


if __name__ == "__main__":
    out = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb/Drapes"
    out.mkdir(parents=True, exist_ok=True)
    bake(out)
