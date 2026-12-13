# Flying and photographing Voyage

Run the examples in PowerShell from the directory containing `build.cmd`. A fresh Git checkout does not contain an executable. Install x86-64 MinGW-w64 GCC and `windres`, then run `.\build.cmd` once. Keep `shaders/` and `maps/` with the HUD-free build. The GUI embeds both. No image in `stills/` or `validation/` is needed to run either renderer.

## Use the controls without memorizing shortcuts

Open `voyage-gui.exe`. **Flight** lets you select a destination, scrub through the current leg, pause the tour, enter manual flight or capture a clean PNG. The lower controls change quality, time rate, exposure, galaxy shape and star color. Galaxy and star settings are most visible on the first three legs.

Click **Key map** to see the shortcuts. Click **Flight** to return. You can also press **F1** to switch between the two. Click **Hide** or click the sky for an unobstructed view; right-click to bring back the controls.

In **Manual**, the mouse turns the camera. Right-click or press **F1** to free the pointer and read the controls. Movement keys still work while you read. Right-click again to resume mouse look, or choose **Auto tour** to return to the saved pose. Dragging the timeline instead takes you directly to that point in the automatic tour.

## Three Solar System views

Click **Solar System** or press **6**. Use **Inner** for Ceres, **Giants** for Io and Titan, or **Outer** for Pluto. Each group button starts its first encounter. Click a name to jump directly to that stop. **Page Up / Page Down** also work with the panel hidden. The lower panel shows the object's classification, parent for moons, and approximate radius.

```powershell
.\voyage-gui.exe --body Io --phase 0.34
.\voyage-gui.exe --body Saturn --phase 0.31
.\voyage-gui.exe --body Pluto --phase 1
```

The first view puts Io in front of Jupiter; the second shows Saturn's shadow crossing its rings. The third ends over Pluto's bright ice plains. Pause with **Space** and enter **Manual** to inspect the geometry without advancing surface rotation. Hold **F** while strafing to keep the chosen object in view. Hold **H** to locate the Sun. Flight speed scales with distance from the nearest surface, so increase the wheel setting for long transfers. Return to automatic flight with **M**.

## A first deep space flight in under a minute

```powershell
.\Voyage.exe --window --width 1280 --height 720 --scene 1 --phase 0.64
```

The camera starts just above the limb. Watch the prominence shrink as the star recedes. The gas gradually becomes visible, and the star resolves into one of the lights inside the cloud. The following three frames are from the same path, 2.4 simulated seconds apart.

![Stellar departure at 43.2, 45.6 and 48 seconds](../stills/pullback.jpg)

To fly back:

1. Press **2** for the cloud entrance, then **M** for manual flight.
2. Hold **F** until the camera stops turning. It tracks the host, even if it starts behind you.
3. Keep **F** held and press **Shift+W**. Let go of Shift near the surface. The camera slows as it approaches; it stops just outside the star.
4. Hold **F+S** to retreat or **F+A/D** to move sideways while tracking. Release **F** to look elsewhere with the mouse.
5. Press **M** to return to the saved tour position. If motion stays frozen, press **Space** to resume.

**Space** freezes simulation time, not the manual camera. This makes it possible to inspect a particular prominence from several angles. **[** and **]** change the speed of the simulation; the wheel changes manual thrust instead. Restarting the executable restores all defaults.

## From a cloud to the galaxy and back

```powershell
.\Voyage.exe --scene 2 --phase 0.60
```

Watch the bright cavity shrink into a knot against the spiral arm. The last 30 seconds of this leg climb above the disk. Leg 3 starts at the same position and turns into an approach. To make the return yourself, press **3**, then **M**. Hold **H** for a few seconds before pressing **Shift+W**. Keep all three keys held through the descent. The star is too small to pick out initially, but the camera can track its position. Release Shift as the photosphere fills the frame. In leg 3, **F** tracks the galaxy's nucleus instead; **H** always targets the star on the first three legs.

Leg 2 now takes 78 seconds. To reproduce a frame from the first 43 seconds of the former 48-second path, multiply the old phase by `48/78`. The cloud lighting and outer density have changed, so matching the pose does not guarantee identical pixels.

## Find a composition

Shot numbers start at 1; `--phase` is a fraction of **that leg**, not of the entire loop. A still capture does not include the next leg's dissolve. To reproduce a view, record the scene, phase, seed, morphology, stellar preset, exposure, dimensions, quality and sample count. Record the Git revision as well: a change to a trajectory can change what the same phase means.

- **Granulation:** scene 1, phase `0.51`. Try `--stellar 1` for a cooler star. Inspect detail along the limb, where the camera sees the surface obliquely.
- **Dust silhouettes:** scene 2, phase `0.26`. Compare a fixed view with `--ev -0.75` and `--ev 0.5`. Changing exposure does not move the gas.
- **Outside the nebula:** scene 2, phase `0.75`. Try `0.88` to see the surrounding arm and the galactic bulge.
- **Spiral and dust lanes:** scene 3, phase `0.31`. Press **G** to compare shapes from the same viewpoint. At `0.86` the camera is near the disk.
- **Lensed disk:** scene 4, phase `0.57`. Pause, enter manual mode and hold **F+E** to change inclination. The far side of the disk bends over the shadow.
- **Planetary crescent:** scene 5, phase `0.29`. By `0.86` the planet has passed out of the directed view.

## Save a frame

For an improvised composition press **F12**. Look in `captures/` for a PNG named with the scene and a timestamp. For a repeatable shot, start a new process:

```powershell
.\Voyage.exe --scene 4 --phase 0.57 --seed 31 --quality 2 --samples 24 --width 1920 --height 1080 --capture out/orbit.png
```

The offscreen process exits after saving the image. It creates missing parent directories and replaces an existing file of the same name. `--width` and `--height` select the file dimensions; `--scale` applies only to live rendering. A 24-sample file renders the scene 24 times at one instant, not across 24 animation frames. PNG output is tone-mapped SDR.

## If something looks wrong

- **No window:** `--capture` and `--bench` deliberately run offscreen. For startup errors, run from PowerShell and read the first shader or driver error. Check that the printed renderer names the intended GPU.
- **Slow at 4K:** try `--scale 0.5 --quality 1` for a 1080p internal image, or `--quality 0` to reduce sampling. Render final stills separately at the desired output size.
- **Speckle in thin gas:** pause in automatic mode and allow up to 64 displayed frames for accumulation. Moving the camera or changing quality invalidates the history. For a manual pose, use F12.
- **Comparing changes:** `.\verify.ps1` exercises the installed GPU and writes scratch files in `validation/check/`. Compare hashes only within the same build and driver. See [engine notes](../ENGINE.md) for the benchmark method and [README](../README.md) for all controls.
