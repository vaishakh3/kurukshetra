"""Bake the two Day 1 performances onto their own UE skeletons at 30 fps."""
from math import cos, radians, sin, sqrt

import unreal as u

V = u.Vector
Q = u.Quat
fps = 30
frames = 120


def ease(start, end, t):
    x = max(0, min(1, (t-start)/(end-start)))
    return x*x*(3-2*x)


def sample(t, keys):
    for a, b in zip(keys, keys[1:]):
        if t <= b[0]:
            k = ease(a[0], b[0], t)
            return [x+(y-x)*k for x, y in zip(a[1:], b[1:])]
    return keys[-1][1:]


def tilt(degrees):
    a = radians(degrees)*.5
    return Q(-sin(a), 0, 0, cos(a))


def turn(degrees):
    a = radians(degrees)*.5
    return Q(0, 0, -sin(a), cos(a))


def dot(a, b):
    return a.x*b.x + a.y*b.y + a.z*b.z


def length(v):
    return sqrt(dot(v, v))


def between(a, b):
    d = length(a)*length(b) + dot(a, b)
    return Q(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x, d).normalized()


class Rig:
    def __init__(self, skeleton):
        ref = skeleton.get_reference_pose()
        self.local = {str(n): ref.get_bone_pose(n, u.AnimPoseSpaces.LOCAL) for n in ref.get_bone_names()}
        self.bind = {n: ref.get_bone_pose(n, u.AnimPoseSpaces.WORLD) for n in self.local}

    def place(self, name, parent, rotation):
        base = self.bind[name]
        p = self.bind[parent]
        self.at[name] = self.at[parent] + self.rot[parent].rotate_vector(base.translation-p.translation)
        self.rot[name] = rotation
        self.keys[name] = (self.local[name].translation,
                           (self.rot[parent]*p.rotation).inversed() * (rotation*base.rotation))

    def torso(self, shift, lean, look, yaw):
        self.keys = {"Root": (self.local["Root"].translation + shift, self.local["Root"].rotation)}
        self.rot = {"Root": Q.IDENTITY}
        self.at = {"Root": self.bind["Root"].translation + shift}
        self.place("pelvis", "Root", tilt(.26*lean))
        self.place("spine_01", "pelvis", tilt(.57*lean))
        self.place("spine_02", "spine_01", tilt(.83*lean))
        self.place("spine_03", "spine_02", tilt(lean))
        self.place("neck_01", "spine_03", tilt(.5*(look+lean)))
        self.place("head", "neck_01", turn(yaw)*tilt(look))

    def limb(self, side, arm, target, pole, end):
        if arm:
            parent = "clavicle"+side
            self.place(parent, "spine_03", self.rot["spine_03"])
            names = ("upperarm", "lowerarm", "hand")
        else:
            parent = "pelvis"
            names = ("thigh", "calf", "foot")
        top, mid, tip = [n+side for n in names]
        self.place(top, parent, Q.IDENTITY)
        a = self.bind[mid].translation - self.bind[top].translation
        b = self.bind[tip].translation - self.bind[mid].translation
        reach = target - self.at[top]
        line = reach / length(reach)
        d = min(length(reach), length(a)+length(b)-.02)
        along = (d*d + dot(a,a) - dot(b,b))/(2*d)
        normal = pole - line*dot(line, pole)
        joint = line*along + normal*(sqrt(max(0, dot(a,a)-along*along))/length(normal))
        self.place(top, parent, between(a, joint))
        self.place(mid, top, between(b, line*d-joint))
        self.place(tip, mid, end)


def lift(rig, t):
    # Time, hips back/down, spine, line of sight, turn toward Mitra.
    back, drop, lean, gaze, yaw = sample(t, [
        (0, 0, 3, 9, 29, -10), (.68, 9, 55, 57, 48, 0),
        (.85, 10, 57, 58, 36, 0), (1.93, 0, 4, 8, 18, -14),
        (2.35, 1, 6, 11, 34, -35), (2.7, 1, 6, 11, 29, -23),
        (3.53, 9, 55, 57, 46, 0), (4, 0, 6, 23, 30, -32)])
    rig.torso(V(0, -back, -drop), lean, gaze, yaw)
    grip = ease(.02, .68, t) - ease(3.56, 4, t)
    angle = radians(19*(ease(.85, 1.93, t)-ease(2.7, 3.53, t)))
    y = 376 - 329*cos(angle) - 46.1*sin(angle)
    z = 62.5 + 329*sin(angle) - 46.1*cos(angle)
    for side, sign in (("_l", 1), ("_r", -1)):
        rig.limb(side, False, V(23*sign, 7*sign, 7.7), V(.57*sign, 1, 0), Q.IDENTITY)
        wrist = V(20*sign, (y-8)*grip + 12*(1-grip), (z+4)*grip + 95*(1-grip))
        rig.limb(side, True, wrist, V(.66*sign, -1, -1), tilt(19-16*grip))


def retreat(rig, t):
    # Weight goes onto the hands before the heels draw in, then the chest recovers.
    lean, gaze, yaw, bend, push = sample(t, [
        (0, -15, -18, 35, 0, 0), (.8, -21, 15, 8, 0, 0),
        (1.36, -30, 10, 0, 3, 1), (1.94, -22, 21, 5, 24, 1),
        (2.53, -10, 11, 24, 32, .75), (3.4, 3, -15, 39, 20, 0),
        (4, -3, -19, 41, 17, 0)])
    rig.torso(V(0, 0, -76+push*4), lean, gaze, yaw)
    for side, sign in (("_l", 1), ("_r", -1)):
        rig.limb(side, False, V(15*sign, 83-bend*(1+.34*sign), 10), V(.21*sign, 0, 1), tilt(-54))
        wrist = V(sign*29, -23+lean*.43, 12+4*push)
        rig.limb(side, True, wrist, V(.85*sign, -1, 0), tilt(36))


def bake(actor, name, action):
    assets = u.EditorAssetLibrary
    skeleton = assets.load_asset(f"/Game/Kuru/{actor}/base_Root_Skeleton")
    rig = Rig(skeleton)
    samples = []
    for frame in range(frames+1):
        action(rig, frame/fps)
        samples.append(rig.keys)
    folder = "/Game/Kuru/Motion"
    if assets.does_asset_exist(folder+"/"+name):
        clip = assets.load_asset(folder+"/"+name)
    else:
        factory = u.AnimSequenceFactory()
        factory.target_skeleton = skeleton
        clip = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.AnimSequence, factory)
    assert clip.get_skeleton() == skeleton
    controller = clip.controller
    controller.open_bracket("Bake "+name, False)
    try:
        controller.remove_all_bone_tracks(False)
        controller.set_frame_rate(u.FrameRate(fps, 1), False)
        controller.set_number_of_frames(u.FrameNumber(frames), False)
        for bone in rig.local:
            if bone not in samples[0]:
                continue
            assert controller.add_bone_curve(bone, False)
            positions, rotations = zip(*(s[bone] for s in samples))
            assert all(q.is_normalized() for q in rotations)
            assert controller.set_bone_track_keys(bone, list(positions), list(rotations),
                                                  [rig.local[bone].scale3d]*len(samples), False)
    finally:
        controller.close_bracket(False)
    assert assets.save_loaded_asset(clip, False)
    u.log(f"KURU_MOTION {name} {len(samples)} samples, {len(samples[0])} tracks")


bake("arjuna", "RaiseYoke", lift)
bake("man", "PullClear", retreat)
