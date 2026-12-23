# Voyage

Voyage is a native Windows x64 procedural space flight. Choose an executable:

- **`voyage-gui.exe`** opens with clickable controls. Click **Key map** or press **F1** for help. **Tab** or a right-click hides and restores the panel. The GUI embeds the shaders and planet maps and runs on its own.
- **`Voyage.exe`** starts the same flight without overlays or a help panel. Keep `shaders/` and `maps/` beside it and launch from this directory. Use this build for console output and live shader development.

Both start borderless fullscreen on the primary display and render offline. [Surface maps and attribution](maps/README.md).

## Six hours at light speed

Double-click **`Light-Speed.cmd`**, click **Light 7**, or press **7** for a separate, continuous journey from the Sun past all eight planets and Pluto. At **1c**, six hours of running time equal six hours of travel. The camera dollies backwards with a fixed view toward the Sun, a level horizon and a constant 58° field of view. The departure is almost straight, with small local deviations to pass close to each planet and a gentle height offset during coasts to reveal orbital parallax. There are no automatic target turns or zooms. Thin orbit guides show the planets and the modeled moons, including Jupiter's four Galilean moons and Saturn's Enceladus, Rhea and Titan. Each planetary system keeps its own subtle guide color along the entire orbit; distant segments fade slightly with depth.

Distances and body sizes use kilometers. The camera travels at **299,792.458 km/s** for about **6.476 billion km (43.29 AU)**. Planets are aligned for this departure, with their mean orbital radii retained. Pluto is passed after about **5 hours 28 minutes**; the final half-hour continues outwards beyond it, then holds the view. With this fixed lens and real distances, nearby flybys are brief and planets recede naturally during the long coasts. The clock uses the Sun's reference frame. This is a staged classical visualization with schematic circular orbit guides. Constants and planetary rotation periods follow [JPL astronomical constants](https://ssd.jpl.nasa.gov/astro_par.html) and [planetary physical parameters](https://ssd.jpl.nasa.gov/planets/phys_par.html).

| Encounter | Arrival at 1c |
| --- | --- |
| Sun | 0:00:00 |
| Mercury | 0:03:09 |
| Venus | 0:05:57 |
| Earth | 0:08:15 |
| Mars | 0:12:36 |
| Jupiter | 0:43:13 |
| Saturn | 1:19:38 |
| Uranus | 2:39:38 |
| Neptune | 4:09:50 |
| Pluto | 5:28:18 |
| End of flight | 6:00:00 |

- **Space** pauses; **Tab** hides the panel while retaining a small destination/arrival HUD. **7 / Restart** starts again at 1c.
- Progress saves every 15 seconds and on normal exit. The launcher resumes an unfinished trip from `out/light-flight.state`; **R / Resume** reloads it. A completed trip starts again on the next launch.
- Travel continues in the background and while minimized. The active flight prevents automatic system sleep, and also display sleep while the window is not minimized. Pausing, manual flight, arrival and exit release these requests.
- **Page Up / Page Down**, planet buttons and the timeline jump along the route. **[ / ]** changes the travel rate; **1c** restores real time. **M** pauses the itinerary for free flight and resumes it when returning to the route.

![Sun, all eight planets and Pluto during the light-speed journey](stills/light-speed.jpg)

![Thin guides around Jupiter and Saturn for the modeled moons](stills/orbits.jpg)

[Mercury's orbit before, during and after the close pass](stills/mercury-orbit.jpg).

```powershell
.\voyage-gui.exe --light-speed
.\Voyage.exe --light-speed --restart
.\Voyage.exe --light-speed --phase 0.5
.\Voyage.exe --light-speed --all --samples 8 --width 1280 --height 720 --capture out/light-speed
```

`--restart` and an explicit `--phase` bypass automatic resume. Phase 0.5 starts three hours into the route. `--all` captures the Sun and two rear views just after each planetary flyby without waiting for playback; captures, benchmarks and scripted `--frames` runs do not change the saved trip.

## Short Solar System tour

Click **Solar 6** or press **6** to start the 9 minute 43 second journey. **Page Up / Page Down** step between encounters. The **Inner**, **Giants** and **Outer** buttons jump to the start of each group. The camera settles at Pluto; press **6** to replay or **1–5** to return to deep space.

- **Inner:** Sun → Mercury → Venus → Earth → Moon → Mars → Phobos → Deimos → Ceres.
- **Giants:** Jupiter → Io → Europa → Ganymede → Callisto → Saturn → Enceladus → Rhea → Titan.
- **Outer:** Uranus → Miranda → Neptune → Triton → Charon → Pluto.

This is a curated flight with representative sizes and distances, staged orbital positions and accelerated rotation, not a live ephemeris or an exhaustive satellite catalog. The first selection loads all the maps. In manual flight hold **F** to face the selected body or **H** for the Sun.

![Nine frames from the Solar System flight](stills/solar.jpg)

```powershell
.\voyage-gui.exe --solar
.\Voyage.exe --body Io --phase 0.34
.\Voyage.exe --body Pluto --phase 1 --quality 2 --samples 16 --capture out/pluto.png
```

![Flight controls and keyboard reference](docs/panels.png)

![Six GPU renders](stills/preview.jpg)

Full-size frames: [photosphere](stills/photosphere.png) · [stellar departure](stills/departure.png) · [cavity](stills/cavity.png) · [cloud ascent](stills/ascent.png) · [spiral](stills/spiral.png) · [arm crossing](stills/crossing.png) · [shadow](stills/shadow.png) · [drift](stills/drift.png).

## Start

**New checkout?** Build first with `.\build.cmd` (requirements below). The executable is a local build product. See the [flight and photography guide](docs/FLIGHT_GUIDE.md) for a guided manual approach, sample camera positions, capture settings and troubleshooting.

Use an up-to-date graphics driver supporting **OpenGL 4.5 compatibility**, including compute shaders and floating-point render targets. Tested with an RTX 4090 on Windows. No SDK required to run. A 4K screen has four times the pixel work of 1080p; try `--scale 0.5` at 4K if playback slows during the galaxy or nebula. If the program exits immediately, launch from PowerShell to see driver/shader errors.

```powershell
.\Voyage.exe
.\Voyage.exe --window --width 1280 --height 720 --scene 4 --phase 0.42
.\Voyage.exe --quality 0 --scale 0.75
```

To rebuild, install a recent x86-64 MinGW-w64 GCC with `g++` and `windres` on PATH (tested with WinLibs GCC 15.2 UCRT). Run `.\build.cmd` from PowerShell or Command Prompt for both builds. Run `.\build.cmd voyage-gui.exe` or `.\build.cmd Voyage.exe` for just one. Rebuild the GUI after changing GLSL. The HUD-free version reads shaders on startup, so it needs only a restart for GLSL edits.

If Windows has the previous binary open, build and run a second copy with `.\build.cmd Voyage-Galaxy.exe` and `.\Voyage-Galaxy.exe --scene 2 --phase 0.60`. Use `-Executable .\Voyage-Galaxy.exe` with either PowerShell script. After closing the older program, run `.\build.cmd` before using `Voyage.exe` again so its shader interface matches the current source.

## Flight controls

In the GUI, click a destination to restart it or drag the timeline to jump to a particular view. Seeking leaves manual mode and respects pause. **Manual** releases the flight path and captures the mouse. Right-click to use the panel again. The **Capture** button and **F12** save the scene without controls. **Esc** closes an open key map before it exits the app.

**Black hole: double-click `Black-Hole.cmd`, click Black hole or press 4.** A four-minute cinematic flight repeats indefinitely: diagonal views, extreme close approaches to the lensed ring, low passes over the disk and a gradual pullback. The innermost gas, including its large knots, completes a visible lap in about 1–2 seconds. Rotation slows continuously with radius throughout the disk, with all texture layers sharing the same local flow. Close views retain moving folds and highlight detail so that flow stays readable while zooming. Sparse, faint debris and translucent blue-gray gas clouds with warmer illuminated folds support the sense of scale. Camera motion and zoom join smoothly at the loop boundary while the gas and debris keep moving. Press **Tab** to hide the controls, **Space** to pause, or **1–3 / 5 / 6** to leave. Start directly with `.\voyage-gui.exe --scene 4` or `.\Voyage.exe --scene 4`.

![Wide orbit, ring close-up, reverse diagonal and disk flyby](stills/black-hole.jpg)

**The star, nebula and galaxy share one space.** The camera pulls back from the star, crosses its cloud, rises above the spiral arm and turns back toward the disk. Start at `--scene 1 --phase 0.64` for stellar departure or `--scene 2 --phase 0.60` for galactic ascent. The tour reaches the black hole and stays in its endless flight. Interstellar drift remains available with **5**; it dissolves back to the star. The galaxy-to-hole and drift-to-star transitions use 3.6-second dissolves.

- **1–5:** restart at the star, nebula, galaxy, black hole or interstellar drift.
- **6 / 7:** start the short Solar System tour / six-hour light-speed journey.
- **M:** enter free flight at the current pose; press again to dissolve back to the flight path.
- **Mouse:** look around in free flight. **W/S**, **A/D**, **E/C** move forward/back, left/right, up/down. **Wheel** adjusts speed; **Shift** gives a 5× boost.
- **Hold F** in free flight to smoothly face the host star, galaxy center, black hole or planet. To return from the nebula, hold **F** until centered, then keep holding it with **Shift+W**. Speed scales down near the star and stops short of the surface. Use **F+Shift+S** to back away.
- **Hold H** anywhere on legs 1–3 to track the original star, even from outside the galaxy. Once centered, use **H+Shift+W** to fly home through the same cloud.
- **Space:** pause / resume. Stationary automatic views progressively refine to 64 samples. Free flight can still move around frozen objects.
- **[ / ]:** halve / double simulated time and tour speed. **− / +:** exposure in quarter stops.
- **Q:** cycle High → Extreme → Fast. **G:** change galaxy morphology. **T:** change stellar temperature and activity.
- **F12:** save a supersampled PNG in `captures/` at internal render resolution. **Esc:** exit.

## Settings and offline rendering

All options are optional. The first frame of the tour is a warm stellar encounter. Decimal arguments use a period.

- `--scene 1..5` selects a deep space shot. `--solar` starts at the Sun; `--body NAME` selects any listed stop, case insensitive. `--phase 0..1` selects the point within a leg. In the Solar System, the last third includes the transfer to the next body, except at Pluto.
- `--light-speed` selects the six-hour route. Here `--phase 0..1` spans the entire six hours. `--restart` begins at the Sun instead of resuming a saved trip.
- `--quality 0|1|2`: Fast, High (default), Extreme. Extreme renders two jittered samples per live frame; offline `--samples` sets the exact count instead.
- `--seed 31` selects deterministic noise and star identities. `--ev 0` offsets exposure (−12 to 12). `--rate 1` sets live clock speed.
- `--morph 0|1|2|3`: spiral, elliptical, barred spiral or irregular. `--stellar 0|1|2`: enhanced gold, cool red or hot blue-white. These are artistic spectral presets, not evolutionary models.
- `--width 1920 --height 1080` sets PNG/benchmark size or outer window size with `--window`. Each dimension must be 64–8192. `--scale 0.25..2` changes the live internal resolution multiplier (default 1).
- `--capture path.png` renders offscreen and exits; `--samples 1..4096` accumulates independent subpixel and ray-step offsets at one instant. With `--all`, supply a directory instead; renders phases 0.14, 0.50 and 0.86 for deep space, or 0.08, 0.34 and 0.60 for each of the 24 stops with `--solar --all`. Existing files at those paths are replaced.
- `--bench N` measures N frames per scene without presentation. `--frames N` stops live playback after N presented frames.

```powershell
.\Voyage.exe --scene 4 --phase 0.25 --quality 2 --width 3840 --height 2160 --samples 32 --capture out/shadow.png
.\Voyage.exe --all --samples 4 --width 960 --height 540 --capture out/review
.\stills.ps1
.\verify.ps1
.\Voyage.exe --bench 100 --quality 1
```

`stills.ps1` reproduces the eight 1080p PNGs; pass `-Only 'cavity','ascent'` to render a subset. `verify.ps1` checks distinct nonblank frames, repeatability, seed variation, morphology and identical endpoints at both continuous boundaries on the local GPU. Both scripts require PowerShell with local script execution enabled. No script is necessary for playback.

For the CPU-only camera tests, run `g++ -std=c++20 -O2 -static tests/flight.cpp -o check-flight.exe` followed by `.\check-flight.exe`.

For the full light-speed route, run `g++ -std=c++20 -O2 -static tests/light.cpp -o check-light.exe` followed by `.\check-light.exe`. This samples speed, the fixed camera frame, small course deviations and body clearances across all six simulated hours. Compile and run `tests/orbits.cpp` in the same way for orbit/body alignment and projection near the camera. Compile `tests/light-render.cpp` with the same libraries as the GPU test below to check all ten rendered encounters, real-time planet rotation, Jupiter/Saturn guides and line occlusion. After building both applications, `.\tests\light-session.ps1` verifies minimized travel, pause and saved-trip resume in an isolated output directory.

For GPU checks of inner/outer gas motion, sparse debris, volumetric clouds, repeatability, particle occlusion, filtered LOD and long-session animation at a fixed camera pose, run `g++ -std=c++20 -O2 -static tests/hole.cpp -o check-hole.exe -lopengl32 -lgdi32 -lgdiplus -luser32 -lshlwapi` followed by `.\check-hole.exe`. LOD checks compare several zoom levels with a supersampled reference. Run from this directory so the test can load the shaders.

For panel layout and interaction checks, run `g++ -std=c++20 -O2 -static tests/gui.cpp -o check-gui.exe -lgdiplus -lgdi32 -luser32` followed by `.\check-gui.exe`. After building both executables, run `.\tests\gui-captures.ps1` to render both panels from outside the shader folder and compare a clean GUI capture with the HUD-free version. To render documentation images with the controls intentionally included, add `--preview-ui flight` or `--preview-ui keys` to a single `--capture` using `voyage-gui.exe`.

Read the [renderer notes, validation and performance](ENGINE.md) for the actual implementation. The separate [literature review](reports/Rendering%20astronomical%20journeys.md) describes research and potential future work, **not** a specification of shipped features.
