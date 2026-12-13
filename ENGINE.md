# Rendering and validation notes

## Design

The prototype uses C++20, Win32/WGL and GLSL 4.50. This kept the application native on the target machine with no dependency installer, and made the same shader paths available to fullscreen playback, PNG capture and benchmarking. A compute pass builds the reusable random field; fragment shaders solve the actual optical paths. A graphics pipeline also allows hardware rasterization of the resolved stellar population with additive blending. Deep space is procedural. The Solar System additionally uses [bundled planetary maps](maps/README.md).

`flight.h` evaluates smooth camera curves in double precision. The star, nebula and galaxy share cloud coordinates; the other environments use Schwarzschild radii and planetary coordinates. The galaxy uses an exponential approach, decreasing elevation and a bank into its disk. The hole is viewed along a changing inclination and azimuth, above the disk. Three transitions between unrelated coordinate frames render both camera paths and interpolate their radiances over 3.6 seconds. Free flight uses damped translation and local look axes. Holding F rotates the entire basis toward the subject with a bounded angular speed.

## Solar System flight

`system.h` places 24 bodies in one heliocentric coordinate frame in kilometers. Approximate orbital radii set the separation from each parent. Longitudes and pole orientations are staged and centers are fixed: there is no orbit integration, date selection or claim that these alignments occurred. The first 67% of each leg follows a local arc. During the transfer the camera rises above the orbital plane, interpolates distance logarithmically and shifts the target between centers. The next encounter begins at precisely the same pose and shared animation time. The last shot holds at Pluto. Manual speed and maximum displacement follow the nearest body, with conservative elongated bounds for Phobos and Deimos.

The CPU subtracts camera and body centers in double precision before converting to local radii. It submits up to eight resolved bodies, far to near, plus the Sun. `system.frag` intersects ellipsoids by closest approach. Albedo is sampled with footprint-based mip selection in linear light. The shader combines rough regolith, atmospheric shell integration, Earth's moving clouds, ocean glint and city lights, and separate ring-plane intersections on Saturn and Uranus. Rings shadow their planets and vice versa. Solar direction comes from each body's position; exposure compensates for distance artistically. Mutual eclipses between bodies, calibrated irradiance, accurate rotation periods and surface landings are not simulated. Sorting by center distance approximates occlusion; subpixel bodies can disappear.

Three rounds of captures at 0.08, 0.34 and 0.60 exposed partial black map borders and poor moon/planet overlap. The final version feathers coverage into generated ice, turns Pluto's mapped hemisphere toward the camera and separates Io from Jupiter. `tests/flight.cpp` samples all arcs and transfers, and `tests/gui-captures.ps1` compares the Jupiter exit and Io arrival, including a render from the standalone GUI. See [sample frames](stills/solar.jpg).

Loading maps on first visibility produced a hitch during the Triton departure. The renderer now decodes all maps and builds mipmaps once on entering this tour, trading a startup delay for smoother transfers. With `Voyage.exe --solar --bench 60` on the RTX 4090 (driver 610.88, 1920×1080 High, one sample), mean times were 2.82 ms for the Sun, 1.61 ms for Earth, 1.73 ms for Ceres, 1.59 ms for Saturn, 1.63 ms for Titan and 1.60 ms for Pluto. These are offscreen frame times including `glFinish`, excluding initial loading, GUI and presentation.

## Continuous stellar departure

![Departure at 43.2, 45.6 and 48 seconds](stills/pullback.jpg)

The first 40 seconds orbit the photosphere. During the next 20 seconds, the camera moves outward along a curved path, interpolating the **logarithm of distance** from about 1.28 to 38.6 million stellar radii. The view tracks the changing apparent radius, then aligns with the cloud flight. There is no scene dissolve at the boundary: both legs use the same gas, light sources and stellar catalog. In manual flight, speed is proportional to host distance up to a ceiling. Per-frame displacement cannot exceed one fifth of that distance.

The host occupies one ten-millionth of a cloud unit in radius. `renderer.h` subtracts the host position from the camera in CPU double precision, then sends the cloud position and relative offsets separately. The solar shader uses closest approach to calculate intersections, avoiding cancellation near the limb. As the projected radius falls from 3.8 to 1.2 pixels, complementary weights transfer the host from resolved geometry to stellar catalog entry zero. The camera gradually exposes the gas and background between 12 and 2,160 radii; this gain curve and the point-source brightness are cinematic, not photometric calibration.

The first pullback lost the disk below the frame. Making pitch follow the apparent radius corrected the framing. `tests/flight.cpp` checks the path at 60 Hz, matches the two endpoint poses and simulates an approach and retreat with focus at four time steps. `verify.ps1` checks four intermediate images and identical endpoint PNG hashes. A 480-frame accelerated windowed run exercised playback across the boundary.

## From the nebula to the spiral arm

![Inside the cloud, looking back from the arm, and outside the disk](stills/ascent-preview.jpg)

The nebula sits at `(0.247, 0.008, 0.601)` in disk coordinates. One disk unit spans 2,500 cloud units. These are art-directed ratios, not distances from a catalog. All three legs store positions in cloud units; only the disk shader needs `anchor + position / 2500`. Changing morphology preserves that anchor, even when the new galaxy has no arms.

The camera crosses the cloud for 48 seconds, then follows a 30-second exponential arc above the disk. Position, basis and field of view match at both joins. Local detail remains in world space. The distant disk and its stars become visible gradually over a radial range of 4.95–18.95 cloud units; inside this radius the renderer avoids the galaxy pass. This is distance-dependent detail and exposure, not a dissolve between camera views.

The disk and cloud are integrated separately because a disk-sized integration step can skip the entire cloud. The disk march records the foreground radiance and transmission at the middle of the cloud interval. Cloud emission is attenuated by that foreground. Cloud opacity only affects the part of the galaxy behind it. The approximation treats the cloud as a thin layer relative to the disk; it does not resolve arbitrary interleaving of the two media. Each star samples both volumes' transmittance at its own depth.

The first exterior test exposed the spherical traversal boundary as a black ball. Tapering the gas with a warped envelope and concentrating dust around the walls removed that silhouette. A tighter camera test also caught excessive travel near the cloud center; the revised arc clears the center at a greater distance. The CPU checks cover 1,800 successive steps, including a return to the photosphere from the galaxy with H lock. GPU checks compare both endpoint PNGs and verify that changing morphology changes the view during ascent.

## Render pipeline

`renderer.h` loads the GL entry points and composes the scene shader from `common.glsl`, `sky.glsl`, `solar.glsl`, `volume.glsl`, `lens.glsl` and `scene.frag`. The pipeline is:

1. `noise.comp` hashes a seed and 128³ cell coordinates into four RGBA8 channels. Filtered lattice lookups use smooth interpolation. Rotations, non-integer frequency ratios, displacement and varying octave counts reduce recognizable axes and repetition.
2. One fullscreen triangle emits linear RGBA16F radiance plus two RGBA16F attachments for the cloud and disk transmittance at four depths each. The planetary shot reuses the local attachment for solid-object distance. Analytic bounds limit work. Shaders terminate at negligible transmission or capture.
3. `stars.vert` regenerates the same 3D positions from vertex IDs and the seed. For visible points it computes each ray interval, interpolates the four extinction checkpoints plus unit entry transmission and attenuates flux with distance. `stars.frag` approximates a narrow point spread with weak wings. Both path textures are detached from the active framebuffer before sampling. Angular stars at infinity are evaluated separately, including on the outgoing rays of the black-hole solver.
4. `sum.frag` combines jittered samples and transition weights in an RGBA32F buffer. The static paused camera reuses it for progressive convergence. No moving-frame history is reused; this avoids ghosting but leaves fine detail susceptible to shimmer. `post.frag` samples several mip levels for optical spread, applies exposure, a filmic curve, sRGB encoding and sub-code-value dithering. The PNG encoder reads from an offscreen 8-bit target. The internal HDR signal is **not** an HDR10 display output.

## Light transport and structure

**Star.** The photosphere is an analytic intersection with rotating, warping 3D cells. Nearest/second-nearest feature distances form convective lanes; the projected footprint damps detail at a distance. Low-frequency magnetic masks add penumbrae, darker cores and bright faculae. A separate outer shell integrates radial streamers, spicules and four asymmetric bundles of turbulent arches. The opaque surface stops the integral. Three wavelength samples of Planck's law give relative RGB before artistic filtering. Enhanced gold combines continuum-like detail and features normally seen with solar filters. Sizes are normalized to a unit radius for framing; there is no calibrated stellar mass, radius or luminosity sequence.

**Nebula.** Two displaced walls and localized protrusions surround a flyable cavity. A multiscale density function separates darker grains, cooler gas and warm ionization fronts. Four embedded sources affect heating and scattering. High and Extreme probe coarser geometry toward the weighted light direction twice, approximating shadows. The angular factor uses a Henyey–Greenstein shape with `g = 0.4`. This is a single-scattering approximation, not a measured spectrum. For each step with emissivity `j`, absorption `k` and length `ds`, add `T j (1 − exp(−k ds))/k` to the image, then multiply `T` by `exp(−k ds)`. Use `T j ds` at near-zero extinction. The background is attenuated by the final `T`.

**Galaxy.** A perturbed logarithmic phase field drives young blue arms, narrower displaced dust lanes and clumpy hydrogen-emission knots. Older light comes from a broad exponential disk and compact bulge. A vertical warp and distinct scale heights give depth. The same base phase and warp guide a population of 1.85 million generated candidates. The other morphology settings vary the bulge, inner bar, arm structure and stellar positions. They are alternatives to the tuned spiral shot, not simulations of galaxy evolution. Resolved flux and unresolved glow are artistically balanced rather than strictly conserved.

**Black hole.** With `u = Rs/r`, `lens.glsl` integrates `u'' = 1.5u² − u` versus orbital angle using fourth-order Runge–Kutta. It initializes the ray in a static local orthonormal frame, refines the angular increment for rapid radial change and checks each crossing of the equatorial plane. A backward-traced ray may see several images of the disk. The shadow comes from horizon capture, and narrow higher-order features arise from rays winding around the hole. No circular shadow or photon-ring decal is drawn. Escaping rays sample a deflected sky. Disk emission uses orbital shear, a zero-torque-inspired inner taper, approximate travel delay and a frequency shift from gravitational, transverse and line-of-sight terms. Integrated brightness scales with shifted temperature to the fourth power; the RGB tint is graded separately. No Kerr spin, jets, aberration from camera motion, plasma simulation or converged geodesic error bound.

**Drift.** A sparse angular catalog and a finite nearer population move at different apparent rates. A cloud-covered crescent and a small moon provide occlusion, a thin atmospheric limb and a distance cue before they move out of view. Their surfaces are procedural; there is no general planetary system simulation.

## Visual checks

The `validation/` directory retains intermediate frames, not golden images. Each `v1` through `v4` set sampled the five paths at 14%, 50% and 86%. Settings differed between passes, so these comparisons are qualitative.

- The [first nebula](validation/v1/nebula0.png) read as pink fog. The [Webb Carina reference](https://cdn.esawebb.org/archives/images/screen/weic2205a.jpg) has silhouettes, bright fronts and dark material in the foreground. [Pass 2](validation/v2/nebula0.png) cut a larger cavity but overlit the walls. [Pass 3](validation/v3/nebula0.png) added directional visibility probes and denser absorbing clumps. Final adjustments balanced light across the sources. The selected colors are a photographic interpretation, not naked-eye colors.
- Compared with [Hubble M51](https://cdn.esahubble.org/archives/images/screen/heic0506a.jpg), the [first spiral](validation/v1/galaxy0.png) lacked small knots and had too many foreground stars. The second pass sharpened dust and added red complexes. Later passes softened the excess pink and increased the blue stellar contribution. The [third pass inside the disk](validation/v3/galaxy2.png) exposed missing point coordinates in the compatibility context. Explicit point-sprite enablement [restored the population](validation/points.png). The final pass used four depths instead of two and narrowed the brightest point spread.
- The [first close orbit](validation/v1/hole1.png) clipped the lensed upper branch and crossed the thin disk plane. Comparing with the [NASA Goddard inclination visualization](https://svs.gsfc.nasa.gov/13326/) motivated a wider orbit and positive minimum elevation. The new path retains the asymmetry and shows the secondary image more clearly.
- Early stellar views had overlarge spots, grain and evenly shaped loops. The [revised star](validation/v2/star1.png) filters small cells, darkens the limb and varies the arches. The [initial drift](validation/v1/drift2.png) never really reached empty space. Reducing bright-star occupancy and moving past the planet gave a [quieter exit](validation/v2/drift2.png).

Final stills use 24 spatial/ray samples at 1920×1080. They are cleaner than live frames, especially where thin structures approach a pixel in size. The revised code also completed a 120-frame windowed playback test starting at nebula phase 0.91, rate 5, and the GPU checks in `verify.ps1`. These checks do not certify physical accuracy or test every interactive control.

## Performance

The connected galaxy build was tested at 1080p High (`--bench 100`), with another Voyage instance open. Mean / p95 frame times were **18.19 / 39.81 ms** for the star, **32.86 / 42.07 ms** for the extended cloud leg, **34.55 / 45.12 ms** for the disk, **12.35 / 27.36 ms** for the hole and **6.34 / 14.07 ms** for drift. These are not isolated results. Repeat with the other instance closed before drawing performance conclusions from the older runs.

### Previous star-to-cloud build

With the continuous departure, a new High run at 1080p on the same GPU measured **6.40 / 12.90 ms** mean / p95 for the 60-second star leg (including the cloud reveal), **12.57 / 14.09 ms** for the nebula, **15.93 / 21.32 ms** for the galaxy, **3.23 / 4.14 ms** for the hole and **1.69 / 2.29 ms** for drift. The first leg now includes volumetric rendering, so its mean is not directly comparable with the original 40-second orbit.

### Original five-shot baseline

Windows x64, RTX 4090, NVIDIA 610.88, OpenGL 4.6. Native 1920×1080, default seed 31. Each `--bench 100` run warmed up eight frames per environment, then timed 100 evenly spaced views with `glFinish` after each one. The following are **mean / p95 milliseconds** in the order star, nebula, galaxy, hole, drift:

- Fast (0), 1 sample: 4.95 / 10.42; 6.30 / 6.81; 11.14 / 16.23; 3.31 / 4.82; 1.20 / 1.97.
- High (1), 1 sample: 4.81 / 5.70; 13.15 / 16.16; 16.85 / 22.04; 3.41 / 4.86; 1.89 / 2.89.
- Extreme (2), 2 samples: 9.83 / 11.86; 43.67 / 51.78; 51.24 / 68.38; 7.79 / 19.38; 4.10 / 8.84.

High averaged **76.1 fps in the nebula and 59.3 fps in the galaxy**. Extreme averaged **22.9 and 19.5 fps** respectively. These are synchronous CPU-plus-GPU render measurements, not display rates. They include postprocessing but exclude shader startup, PNG encoding, swapping, vsync and double rendering during dissolves. Single-run differences on short passes are noisy. No 4K performance claim.

## Remaining work

The local frames put precision where it matters for these shots but cannot support seamless travel between arbitrary systems. The finite catalogs and periodic noise can become apparent far outside the directed paths. Priorities for a larger engine are a camera-relative double-precision cell hierarchy, streamed catalog levels with conserved luminosity, finer depth-aware stellar extinction, motion-aware temporal reprojection and adaptive resolution. Validate the lens against analytic capture angles and higher-precision trajectories before using it for science. The [research report](reports/Rendering%20astronomical%20journeys.md) and [source notes](research_notes/Rendering%20astronomical%20journeys/) cover alternatives and supporting references.
