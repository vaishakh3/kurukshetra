"""Paint the Youth UV layout for Sudha and Roha. Ila retains the original maps."""
from io import BytesIO
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates


def bake(root):
    folder = root / "Intermediate/KuruGlb/Portraits"
    folder.mkdir(parents=True, exist_ok=True)
    data = (root / "Web/public/assets/youth.glb").read_bytes()
    end = 20 + struct.unpack_from("<I", data, 12)[0]
    gltf = json.loads(data[20:end])
    rng = np.random.default_rng(340)

    def texture(name):
        image = next(i for i in gltf["images"] if i["name"] == name)
        view = gltf["bufferViews"][image["bufferView"]]
        start = end + 8 + view.get("byteOffset", 0)
        return Image.open(BytesIO(data[start:start+view["byteLength"]]))

    def save(name, pixels):
        Image.fromarray(pixels.round().clip(0, 255).astype("uint8")).save(folder/(name+"_D.png"))

    # Rotate the atlas so the brow, nose, lip and chin are on a vertical axis.
    skin = np.rot90(np.array(texture("Youth_Skin_D").convert("RGB")), -1)
    assert skin.shape == (2048, 2048, 3)
    window = np.s_[1472:, 640:1344]
    base = skin[window].astype(float)
    y, u = np.indices(base.shape[:2], dtype=float)
    x = u-349
    side = abs(x)

    def spot(a, b, w, h):
        return np.exp(-((x-a)/w)**2-((y-b)/h)**2)

    def noise(scale):
        sample = gaussian_filter(rng.normal(size=x.shape), scale)
        return sample/sample.std()

    def warp(vertical):
        return np.stack([map_coordinates(channel, [y+vertical, u], order=1, mode="nearest")
                         for channel in base.transpose(2, 0, 1)], axis=2)

    def paint(name, face, tint):
        result = skin * np.array(tint, dtype=np.float32)
        result[window] = face * tint
        save(name, np.rot90(result))

    # Fuller low brows, softer pigment, fine folded skin at the eye and mouth.
    brow = np.exp(-((side-75)/62)**4-((y-218)/17)**4)
    face = warp(brow * (side-65)*.13)
    face += (brow * 14)[..., None]
    h = y + .55*noise(1.3) + .85*noise(4)
    fold = np.zeros_like(x)

    def crease(distance, weight, width):
        fold[:] += weight * (np.exp(-(distance/width)**2) -
                             .45*np.exp(-((distance-2*width)/(1.55*width))**2))

    for height, width in [(156, 54), (171, 85), (186, 68)]:
        crease(h-height+.0011*x*x, 13*np.exp(-(x/width)**4), 1.35)
    for slope in (-.18, .07, .34):
        crease(h-246-slope*(side-104), 19*np.exp(-((side-129)/20)**2), 1.45)
    crease(h-266+.005*(side-68)**2, 18*np.exp(-((side-78)/35)**4), 2)
    crease(59-side-.005*(h-395)**2, 18*np.exp(-((y-360)/49)**4), 4)
    fold += 12*np.exp(-((side-71)/39)**2-((y-259)/16)**2)
    fold += 11*spot(0, 441, 33, 11)
    cheeks = np.exp(-((side-110)/76)**2-((y-303)/49)**2)
    fold += cheeks*(4*noise(2)+5*noise(7))
    for sign in (-1, 1):
        for a, b, radius in rng.uniform([70, 260, .7], [159, 325, 3.8], (58, 3)):
            fold += rng.uniform(5, 28)*spot(sign*a, b, radius, .78*radius)
    face -= fold[..., None]
    pigment = np.clip((1.05-(x/13)**2-((y-202)/10)**2)*6+noise(.9)*.22, 0, 1)
    face += pigment[..., None]*([132, 32, 19]-face)
    paint("Sudha", face, [.93, .88, .86])

    # Roha has a lifted left brow, sun-darkened cheeks and a dusty temple.
    face = warp(brow*(4*np.tanh(x/20)-3))
    mark = np.clip(2-((x/12)**2+((y-205)/9)**2), 0, 1)
    face += mark[..., None]*(np.roll(base, 22, axis=0)-face)
    face += cheeks[..., None]*[4, -9, -7]
    grit = .18*noise(.6)+.28*noise(4)+.21*noise(14)
    dust = (spot(-147, 254, 40, 93)+spot(104, 371, 58, 47)) * np.clip(.29+grit, 0, .78)
    face += dust[..., None]*([191, 148, 107]-face)
    face -= 42*spot(76, 357, 4, 3)[..., None]
    paint("Roha", face, [.81, .76, .75])

    # Follow the direction of each hair card and preserve its original cutout.
    hair = np.array(texture("Youth_Hair").convert("RGBA"), dtype=float)
    assert hair.shape[:2] == (256, 256)
    v, t = np.indices(hair.shape[:2])
    silver = np.zeros_like(t, dtype=float)
    for at, phase, width in rng.uniform([0, 0, .34], [256, 6.28, 1.24], (46, 3)):
        line = t-at-.85*np.sin(v/51+phase)
        silver = np.maximum(silver, rng.uniform(.3, .94)*np.exp(-(line/width)**2))
    hair[:, :, :3] += silver[..., None]*[158, 155, 147]
    save("SudhaStrands", hair)


if __name__ == "__main__":
    bake(Path(__file__).resolve().parents[2])
