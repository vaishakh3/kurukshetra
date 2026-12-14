"""Bake a periodic cloud bank, self-shadowing towards the field's low sun."""
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates


def bake(n=1024):
    rng = np.random.default_rng(1218)

    def noise(width, stretch=1.):
        field = gaussian_filter(rng.standard_normal((n, n)).astype("f"),
                                (width, stretch * width), mode="wrap")
        return (field - field.mean()) / field.std()

    y, x = np.indices((n, n), dtype="f")
    flow = (y + noise(40) * 14 + noise(9) * 3, x + noise(56) * 23 + noise(12) * 4)

    def warp(field):
        return map_coordinates(field, flow, order=1, mode="grid-wrap")

    bank = warp(noise(70, 1.8) + .66 * noise(23, 1.5) + .37 * noise(8))
    billows = sum((r / 8) ** .55 * abs(noise(r)) for r in (8, 4, 2, 1, .5))
    height = np.clip(.52 * bank + .62 - .32 * billows, 0, 1)
    depth = np.zeros_like(height)
    # Project each higher layer back along the sun vector (0.75, 0.45, 0.24).
    for i in range(1, 41):
        cover = np.roll(height, (i, -round(i * 5 / 3)), axis=(0, 1))
        depth += np.maximum(0, cover - height * .4 - i / 40)
    light = np.exp(-depth * .25 - height * .9)
    cirrus = warp(noise(13, 6) + .65 * noise(3, 9) + .35 * noise(1, 12))
    channels = np.stack((height, light, np.clip(.24 * cirrus, 0, 1)), axis=-1)
    return Image.fromarray(np.uint8(channels * 255))


if __name__ == "__main__":
    output = Path(__file__).resolve().parents[2] / "Intermediate/KuruGlb"
    output.mkdir(parents=True, exist_ok=True)
    bake().save(output / "CloudSheet.png")
