# Micro-Image Domain View Synthesizer for Free Navigation with Focused Plenoptic Cameras

Project page: https://lisa-vr.github.io/PlenoRVS/

View synthesis from a single plenoptic image and its depth or disparity map, with a plenoptic version of the Reference View Synthesizer (RVS). The micro-images are unprojected with the thin-lens model of a focused plenoptic camera, meshed, and rendered to pinhole cameras placed within the main-lens aperture.

## Code

- `rvs/`: the renderer (C++ and OpenGL shaders).
  - `src/`, `include/`: unprojection, meshing, blending, camera and configuration files.
  - `rvs-plenoptic/`: the executable.
  - `shaders/`: the OpenGL shaders.
- `scripts/synthesize.py`: renders pinhole views from a camera file, the plenoptic image and its depth or disparity map.
- `examples/deer.json`: a camera file.

## Building

Requires CMake 3.24 or later, a C++20 compiler, and the OpenGL and X11 development files. CMake downloads glm and OpenCV 4.9, and builds OpenCV with OpenEXR. To use an installed OpenCV 4 with OpenEXR instead, add `-DUSE_SYSTEM_OPENCV=ON`.

```
cmake -S . -B build
cmake --build build -j
```

This writes `build/bin/rvs` and its shaders (`build/bin/shaders`).

RVS renders with OpenGL and needs an X display with GLX. On a machine without a display, install Xvfb: `synthesize.py` starts one for each run.

## Usage

The script needs Python 3 with NumPy and OpenCV (`pip install numpy opencv-python`).

```
python scripts/synthesize.py --camera examples/deer.json --image deer.png --disparity u.exr --out views/ --pose 1 0 --pose -1 0
python scripts/synthesize.py --camera examples/deer.json --image deer.png --depth depth.exr --out views/ --spiral 24
```

- `--disparity`: the distance `u` (px) between the pixels that see the same scene point in two adjacent micro-images. Add `--relative` when the map holds `u - d_px`, with `d_px` the micro-image diameter.
- `--depth`: the depth from the main lens, in mm.
- The maps are `.exr` or `.npy` files with the size of the image.
- `--pose Y Z`: the position of a view in the plane of the main lens, in units of the aperture radius `r_a`, with Y to the left and Z up. `--pose 0 0` is the centre of the main lens. `--spiral N` renders N views on a two-turn spiral out to `--radius` `r_a`.
- `--target X Y Z`: a scene point (mm, X forward from the main lens, Y left, Z up) that every view turns towards. Without it, the views look along the optical axis.

`--out` receives one `view_NNN.png` per pose, `poses.json` with the position of each view in mm, and `rvs/` with the depth map, the RVS files and the log.

## Camera file

| key | meaning |
|---|---|
| `diameter` | micro-image diameter `d_px` (px) |
| `center` | (x, y) of one micro-lens centre (px) |
| `layout` | 0: hexagonal lattice with lens rows, 1: hexagonal lattice with lens columns |
| `focal_mm` | main-lens focal length `F` |
| `lens_mla_mm` | distance `D` between the main lens and the micro-lens array |
| `mla_sensor_mm` | distance `s` between the micro-lens array and the sensor |
| `pixel_mm` | pixel size |
| `aperture_radius_mm` | optional: aperture radius `r_a` |

The keys can also sit in two blocks, `camera` (lattice) and `optics` (lengths).

## Camera model

All lengths are in mm. A scene point seen at disparity `u` is imaged by the main lens at `z = -s d_px / (d_px - u)` from the micro-lens array. `z < 0` lies behind the array (Galilean camera) and `z > 0` in front of it (Keplerian camera). The point lies at depth `1 / (1/F - 1/(D - z))` from the main lens. Image distances are clamped just before the image of infinity `D - F`, so that every pixel has a finite depth.

The virtual cameras are pinholes with half the resolution of the plenoptic image. Their field of view covers the sensor at the median depth of the map (`--focal-px` sets it). Without `aperture_radius_mm`, `r_a = d_px pixel_mm D / (2 s)`: the radius at which a micro-lens sees the whole main lens across one micro-image.

Only hexagonal lattices are supported, and the lattice is assumed aligned with the image axes.

## Citation

```bibtex
@article{fachada2025microimage,
  title     = {Micro-Image Domain View Synthesizer for Free Navigation With Focused Plenoptic Cameras},
  author    = {Fachada, Sarah and Bonatto, Daniele and Lafruit, Gauthier and Teratani, Mehrdad},
  journal   = {IEEE Transactions on Multimedia},
  volume    = {27},
  pages     = {7179--7191},
  year      = {2025},
  publisher = {Institute of Electrical and Electronics Engineers (IEEE)},
  doi       = {10.1109/TMM.2025.3590906},
}
```

The project page (`index.html`, `static/`) is built with the [Academic Project Page Template](https://github.com/eliahuhorwitz/Academic-project-page-template).
