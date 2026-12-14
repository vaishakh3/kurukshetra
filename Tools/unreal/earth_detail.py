"""Bake a seamless 3.2 m relief tile for dress_world.py (numpy, scipy, Pillow)."""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter


N = 1024
rng = np.random.default_rng(1981)


def noise(radius):
    a = gaussian_filter(rng.standard_normal((N, N)), radius, mode="wrap")
    return a / a.std()


def bake():
    deposits = noise(24)
    sand, grit = noise(.45), noise(1.9)
    grit *= np.clip(.7 + deposits * .38, .15, 1.6)
    height = sand * .14 + grit * .42 + noise(6) * .6
    colour = 127 + sand * 13 + grit * 12 - deposits * 4
    for _ in range(3400):
        x, y = rng.integers(N, size=2)
        if deposits[y, x] < rng.uniform(-1.6, .4):
            continue
        radius = rng.uniform(1., 2.7) ** 2
        n = int(1.7 * radius + 1)
        v, u = np.mgrid[-n:n+1, -n:n+1]
        at = ((v+y) % N, (u+x) % N)
        a = rng.uniform(0, np.pi)
        r = np.hypot(u*np.cos(a) + v*np.sin(a),
                     (v*np.cos(a) - u*np.sin(a)) * rng.uniform(1, 2))
        d = r / radius + .12 * grit[at]
        stone = np.clip(1.3 - d, 0, 1)
        rim = np.exp(-((d-1.05) * 3) ** 2)
        height[at] += stone * radius * .55 - rim * .23
        colour[at] += rng.uniform(-53, 38) * stone - rim * 26

    stalks = Image.new("L", (N, N))
    brush = ImageDraw.Draw(stalks)
    for _ in range(520):
        x, y = rng.integers(N, size=2)
        if deposits[y, x] < -.4:
            continue
        a = rng.normal(.6, .85)
        length = rng.uniform(4, 31)
        dx, dy = length * np.cos(a), length * np.sin(a)
        value = int(rng.integers(82, 256))
        for i in (x, x-N, x+N):
            for j in (y, y-N, y+N):
                brush.line([(i,j), (i+dx*.45-dy*.05,j+dy*.45+dx*.05),
                            (i+dx,j+dy)], fill=value)
    straw = gaussian_filter(np.asarray(stalks, dtype=float)/255, .5, mode="wrap")
    height += straw * 1.2
    colour += straw * 128
    height = gaussian_filter(height, .5, mode="wrap")
    slopes = [(np.roll(height, 1, axis) - np.roll(height, -1, axis)) / 2 for axis in (1,0)]
    scale = 127 / np.sqrt(1 + sum(s*s for s in slopes))
    tile = np.dstack([128 + s*scale for s in slopes] + [colour])
    out = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb"
    out.mkdir(exist_ok=True, parents=True)
    Image.fromarray(np.clip(tile, 0, 255).astype("uint8")).save(out / "EarthDetail.png")


if __name__ == "__main__":
    bake()
