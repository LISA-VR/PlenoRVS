"""Pinhole views of a plenoptic image from its depth or disparity map, rendered by the plenoptic RVS of this folder.

    python scripts/synthesize.py --camera camera.json --image raw.png --disparity u.exr --out out/ --pose 1 0 --pose -1 0
    python scripts/synthesize.py --camera camera.json --image raw.png --depth depth.exr --out out/ --spiral 24

Camera model (all lengths in mm): main lens of focal length F at distance D from the micro-lens array, sensor at s behind the array,
micro-images of diameter d_px pixels. A disparity u is the distance (px) between the pixels that see the same scene point in two
adjacent micro-images (--relative: the map holds u - d_px). The main lens images that point at z = -s d_px / (d_px - u) from the array
(z < 0: behind it, Galilean; z > 0: in front of it, Keplerian), at v = D - z from the main lens; the point lies at depth 1 / (1/F - 1/v).

The virtual cameras are pinholes at the main lens, looking along the optical axis, with half the resolution of the plenoptic image and a
field of view that covers the sensor at the median depth of the map (--focal-px overrides it). Each --pose Y Z moves one in the plane of
the main lens, in units of the aperture radius r_a (Y to the left, Z up); --spiral N renders N poses on a spiral of radius --radius r_a.
With --target X Y Z (mm: X forward from the main lens, Y left, Z up), every view turns towards that scene point.
r_a is aperture_radius_mm when the camera file gives it, else the radius at which a micro-lens sees the whole main lens across one micro-
image (d_px pixel_mm D / s / 2).

Writes in --out: view_NNN.png (one per pose, in the order given), poses.json (pose -> position in mm), and rvs/ (the depth map, the RVS
camera, profile and configuration files, rvs.log). RVS renders with OpenGL: it needs an X display with GLX; without DISPLAY, an Xvfb is
started for the run.
"""
import argparse
import json
import os
import shutil
import subprocess
import time

os.environ.setdefault("OPENCV_IO_ENABLE_OPENEXR", "1")
import cv2          # noqa: E402
import numpy as np  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
RVS = os.path.join(HERE, "..", "build", "bin", "rvs")
FAR_Z = 0.99        # largest image distance kept, as a fraction of D - F (the image of infinity)


def load_camera(path):
    """Camera file: diameter, center, layout, focal_mm, lens_mla_mm, mla_sensor_mm, pixel_mm and optionally aperture_radius_mm, at the top
    level or in "camera" and "optics" blocks."""
    c = json.load(open(path))
    c = {**c.get("camera", {}), **c.get("optics", {}), **{k: v for k, v in c.items() if k not in ("camera", "optics")}}
    missing = [k for k in ("diameter", "center", "layout", "focal_mm", "lens_mla_mm", "mla_sensor_mm", "pixel_mm") if k not in c]
    if missing:
        raise KeyError(f"{path} lacks {missing}")
    if int(c["layout"]) not in (0, 1):
        raise ValueError("plenoptic RVS renders hexagonal lattices only (layout 0: lens rows, 1: lens columns)")
    return c


def aperture_radius(c):
    if c.get("aperture_radius_mm"):
        return float(c["aperture_radius_mm"])
    return float(c["diameter"]) * float(c["pixel_mm"]) * float(c["lens_mla_mm"]) / float(c["mla_sensor_mm"]) / 2


def image_distance(u, c, z_min=-5.0):
    """u [px] -> z [mm], the main-lens image from the lens array, kept within [z_min, z_far]: z_far lies just before the image of infinity
    D - F, so that every pixel gets a finite depth (RVS renders infinite depths black)."""
    d, s, D, F = (float(c[k]) for k in ("diameter", "mla_sensor_mm", "lens_mla_mm", "focal_mm"))
    z_far = (D - F) - (1.0 - FAR_Z) * abs(D - F)
    with np.errstate(divide="ignore", invalid="ignore"):
        z = -s * d / (d - np.asarray(u, np.float64))
    return np.clip(np.nan_to_num(z, nan=z_min, posinf=D - F, neginf=z_min), z_min, z_far)


def depth_from_disparity(u, c, z_min=-5.0, far=1e6):
    """u [px] -> depth [mm] from the main lens; depths beyond `far` become `far`."""
    D, F = float(c["lens_mla_mm"]), float(c["focal_mm"])
    with np.errstate(divide="ignore", invalid="ignore"):
        depth = 1.0 / (1.0 / F - 1.0 / (D - image_distance(u, c, z_min)))
    return np.where(np.isfinite(depth) & (depth > 0) & (depth < far), depth, far).astype(np.float32)


def rvs_camera_file(path, c, size, v_mid, focal_px=None):
    """The plenoptic camera and a pinhole at the main lens, in the RVS camera format (OMAF axes: x forward, y left, z up)."""
    w, h = size
    F, pix, s, D = (float(c[k]) for k in ("focal_mm", "pixel_mm", "mla_sensor_mm", "lens_mla_mm"))
    ow, oh = w // 2 // 2 * 2, h // 2 // 2 * 2
    if focal_px is None:                                                # v_mid: the main-lens image of the median depth, from the main lens
        focal_px = ow * v_mid / (w * pix)
    common = {"Position": [0.0, 0.0, 0.0], "Rotation": [0.0, 0.0, 0.0], "Depthmap": 1, "Background": 0, "Depth_range": [0.1, 1e6],
              "BitDepthColor": 8, "BitDepthDepth": 16, "ColorSpace": "YUV420", "DepthColorSpace": "YUV420"}
    pl = {"Name": "plenoptic", **common, "Resolution": [w, h], "Projection": "Plenoptic", "Focal": [F / pix, F / pix],
          "Principle_point": [w / 2.0, h / 2.0], "plenopticDiameter": float(c["diameter"]), "plenopticCenter": [float(x) for x in c["center"]],
          "plenopticPixelSize": pix, "plenopticS": s, "plenopticD": D, "plenopticF": F, "plenopticConfig": int(c["layout"])}
    ph = {"Name": "pinhole", **common, "Resolution": [ow, oh], "Projection": "Perspective", "Focal": [focal_px, focal_px],
          "Principle_point": [ow / 2.0, oh / 2.0]}
    json.dump({"Version": "2.0", "Content_name": "plenoptic", "Fps": 1, "Frames_number": 1, "Informative": {"New_units": "m"}, "cameras": [pl, ph]},
              open(path, "w"), indent=1)
    return pl, ph


class Display:
    """DISPLAY for RVS: the current one, else an Xvfb with GLX for the duration of the `with` block."""

    def __enter__(self):
        self.proc = None
        if os.environ.get("DISPLAY"):
            self.display = os.environ["DISPLAY"]
            return self
        xvfb = shutil.which("Xvfb")
        if xvfb is None:
            raise RuntimeError("no DISPLAY and no Xvfb: RVS needs an X display with GLX")
        n = next(n for n in range(90, 200) if not os.path.exists(f"/tmp/.X{n}-lock"))
        self.display = f":{n}"
        self.proc = subprocess.Popen([xvfb, self.display, "-screen", "0", "1280x1024x24", "+extension", "GLX", "-nolisten", "tcp"],
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(50):
            if os.path.exists(f"/tmp/.X11-unix/X{n}"):
                break
            time.sleep(0.1)
        return self

    def __exit__(self, *exc):
        if self.proc:
            self.proc.terminate()
            self.proc.wait()


def look_at(position, target):
    """RVS rotation [yaw, pitch, roll] (degrees) of a camera at `position` looking at `target` (a positive pitch turns the view down)."""
    d = np.asarray(target, float) - np.asarray(position, float)
    return [float(np.degrees(np.arctan2(d[1], d[0]))), float(np.degrees(np.arctan2(-d[2], np.hypot(d[0], d[1])))), 0.0]


def synthesize(camera, image, out, poses, disparity=None, depth=None, relative=False, focal_px=None, z_min=-5.0, target=None, rvs=RVS):
    """poses: [(y, z)] in units of r_a; target: (x, y, z) mm or None. Returns the paths of the rendered views."""
    c = load_camera(camera)
    out = os.path.abspath(out)
    work = os.path.join(out, "rvs")
    os.makedirs(work, exist_ok=True)
    img = cv2.imread(image, cv2.IMREAD_UNCHANGED)
    if img is None:
        raise FileNotFoundError(image)
    h, w = img.shape[:2]
    m = np.load(disparity or depth) if (disparity or depth).endswith(".npy") else cv2.imread(disparity or depth, cv2.IMREAD_UNCHANGED)
    if m is None:
        raise FileNotFoundError(disparity or depth)
    m = np.asarray(m if m.ndim == 2 else m[..., 0], np.float32)
    if m.shape != (h, w):
        raise ValueError(f"map {m.shape} and image {(h, w)} differ")
    if disparity:
        u = m + float(c["diameter"]) if relative else m
        z = depth_from_disparity(u, c, z_min)
        v_mid = float(c["lens_mla_mm"]) - float(image_distance(float(np.median(u)), c, z_min))
    else:
        z = np.where(np.isfinite(m) & (m > 0), m, 1e6).astype(np.float32)
        v_mid = 1.0 / (1.0 / float(c["focal_mm"]) - 1.0 / float(np.median(z)))
    depth_path = os.path.join(work, "depth.exr")
    cv2.imwrite(depth_path, z)

    cam_path = os.path.join(work, "cameras.json")
    pl, ph = rvs_camera_file(cam_path, c, (w, h), v_mid, focal_px)
    ra = aperture_radius(c)
    views = [dict(ph, Name=f"view_{k:03d}", Position=[0.0, float(y * ra), float(zz * ra)]) for k, (y, zz) in enumerate(poses)]
    if target is not None:
        for v in views:
            v["Rotation"] = look_at(v["Position"], target)
    json.dump(dict(json.load(open(cam_path)), cameras=[pl, ph] + views), open(cam_path, "w"), indent=1)

    near, far = float(np.percentile(z, 1)), float(np.percentile(z, 99))
    color_p, depth_p = os.path.join(work, "profile_color.json"), os.path.join(work, "profile_depth.json")
    json.dump({"Version": "5.0", "ProfileName": "c", "cameras": [dict(Name="plenoptic", FilePath=os.path.abspath(image), BitDepth=16 if img.dtype == np.uint16 else 8,
                                                                     ColorSpace="YUV420", Resolution=[w, h])]}, open(color_p, "w"), indent=1)
    json.dump({"Version": "5.0", "ProfileName": "d", "cameras": [dict(Name="plenoptic", FilePath=depth_path, BitDepth=16, ColorSpace="YUV400", Resolution=[w, h],
                                                                     Depth_range=[near, max(far, near * 1.001)], HasInvalidDepth=False)]}, open(depth_p, "w"), indent=1)
    config = {"Version": "5.0", "InputCameraParameterFile": cam_path, "VirtualCameraParameterFile": cam_path,
              "InputCameraNames": ["plenoptic"], "VirtualCameraNames": [v["Name"] for v in views],
              "ProfileColor": [color_p], "ProfileDepth": [depth_p],
              "ProfileOutputColor": dict(FilePath=os.path.join(work, "rvs_.png"), BitDepth=8, ColorSpace="YUV420", Resolution=ph["Resolution"]),
              "StartFrame": 0, "NumberOfFrames": 1, "Precision": 1.0, "ColorSpace": "RGB",
              "ViewSynthesisMethod": "Triangles", "BlendingMethod": "Simple", "BlendingFactor": 5.0, "QualityType": "TriangleSide"}
    config_path = os.path.join(work, "rvs_config.json")
    json.dump(config, open(config_path, "w"), indent=1)

    rvs = os.path.abspath(rvs)
    with Display() as disp, open(os.path.join(work, "rvs.log"), "w") as log:
        env = dict(os.environ, DISPLAY=disp.display, OPENCV_IO_ENABLE_OPENEXR="1")
        r = subprocess.run([rvs, config_path], stdout=log, stderr=subprocess.STDOUT, env=env, cwd=os.path.dirname(rvs))
    if r.returncode:
        raise RuntimeError(f"RVS failed (exit {r.returncode}), see {work}/rvs.log")
    paths = []
    for v in views:                                                     # RVS names its outputs <base>_<camera>_<colour profile>_<depth profile>.png
        src = os.path.join(work, f"rvs__{v['Name']}_c_d.png")
        if not os.path.exists(src):
            raise RuntimeError(f"RVS wrote no image for {v['Name']}, see {work}/rvs.log")
        paths.append(os.path.join(out, v["Name"] + ".png"))
        os.replace(src, paths[-1])
    json.dump({os.path.basename(p): {"pose_ra": list(pq), "position_mm": v["Position"], "rotation_deg": v["Rotation"]} for p, pq, v in zip(paths, poses, views)},
              open(os.path.join(out, "poses.json"), "w"), indent=1)
    return paths


def spiral(n, radius):
    t = np.linspace(0.0, 1.0, n)
    return [(float(radius * a * np.cos(4 * np.pi * a)), float(radius * a * np.sin(4 * np.pi * a))) for a in t]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--camera", required=True, help="camera file (see the README)")
    ap.add_argument("--image", required=True, help="plenoptic image (8- or 16-bit)")
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--disparity", help="disparity map u (px), .exr or .npy, same size as the image")
    g.add_argument("--depth", help="depth map (mm, from the main lens), .exr or .npy, same size as the image")
    ap.add_argument("--relative", action="store_true", help="the disparity map holds u - d_px")
    ap.add_argument("--out", required=True)
    ap.add_argument("--pose", nargs=2, type=float, action="append", metavar=("Y", "Z"), help="view position in the main-lens plane (r_a); repeatable")
    ap.add_argument("--spiral", type=int, default=0, help="N views on a two-turn spiral out to --radius")
    ap.add_argument("--radius", type=float, default=1.0, help="spiral radius (r_a)")
    ap.add_argument("--target", nargs=3, type=float, metavar=("X", "Y", "Z"), help="scene point every view looks at (mm; X forward, Y left, Z up)")
    ap.add_argument("--focal-px", type=float, help="focal length of the virtual pinholes (px)")
    ap.add_argument("--z-min", type=float, default=-5.0, help="smallest image distance from the lens array (mm)")
    ap.add_argument("--rvs", default=RVS, help="RVS executable")
    a = ap.parse_args()
    poses = (a.pose or []) + (spiral(a.spiral, a.radius) if a.spiral else [])
    if not poses:
        poses = [(0.0, 0.0)]
    for p in synthesize(a.camera, a.image, a.out, poses, a.disparity, a.depth, a.relative, a.focal_px, a.z_min, a.target, a.rvs):
        print(p)


if __name__ == "__main__":
    main()
