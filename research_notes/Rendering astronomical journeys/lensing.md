# Real-time black hole rendering

## What equations, approximations and pitfalls matter for native GLSL orbital views?

### Takeaway
For an RTX 4090, start with precomputed Schwarzschild light paths, a moving camera and a thin animated disk. This preserves strong lensing without per-pixel integration; rotating gas does **not** make the spacetime Kerr. [Bruneton §§3–5](https://ebruneton.github.io/black_hole_shader/paper.pdf) · [DNGR §2](https://arxiv.org/html/1502.03808v2)

### Cited Findings
- **Units and rays.** Use length `Rs = 2GM/c²`, time `Rs/c`, so the horizon is at `r=1`, photon sphere at `1.5`, and innermost stable circular orbit at `3`. In each ray’s plane, `u=1/r`, `e=1/b` (impact parameter `b` in Rs), and primes denote angle derivatives: `u''=1.5u²−u`, `(u')²+u²(1−u)=e²`. The critical value is `e²=4/27`. [Bruneton §§3.1–3.3](https://ebruneton.github.io/black_hole_shader/paper.pdf)
- **Camera.** Transform each past-directed pixel ray through the camera’s local orthonormal frame, including its Lorentz boost. In the local static frame at radius `R`, angle `α` from inward radial gives `b=R sin(α)/√(1−1/R)`. Retain the radial direction: outside the photon sphere, an outward ray escapes even if an inward ray with the same `b` would be captured. [Perlick & Tsupko Eqs. 17–23](https://arxiv.org/html/2105.07101v2) · [Bruneton §§3.2–3.3](https://ebruneton.github.io/black_hole_shader/paper.pdf)
- **Lookup tables.** Bruneton stores deflection and time versus `(e,u)` in `512×512 RG32F`, inverse radius and time versus `(e,φ)` in `64×32 RG32F`. Sample densely near criticality and turning points; never interpolate across the capture boundary. Reflect the path around closest approach for the outgoing branch. Disk-plane crossings recur every `π` in ray angle; at most two hit the emitting annulus **if its inner radius is ≥3**. [Bruneton §§3.3–4, App. A](https://ebruneton.github.io/black_hole_shader/paper.pdf)
- **Animation.** Circular motion has `Ω=dϕ/dt=√(1/(2r³))` in coordinate time. Use each hit’s own `t_emit=t_camera−Δt` with `|dt/dφ|=|e|/[u²(1−u)]`. A simple thermal profile is `T⁴ ∝ r⁻³(1−√(3/r))` for `r≥3`, not a fluid simulation. [Bruneton §§3.3–3.4, App. B](https://ebruneton.github.io/black_hole_shader/paper.pdf)
- **Beaming.** With photon momentum `k` and four-velocity `U`, `g=νobs/νemit=(k·U)obs/(k·U)emit` using the metric at each endpoint. `Iobs(ν)=g³ Iemit(ν/g)`; integrated intensity scales as `g⁴`. For absolute blackbody radiance evaluate at `gT` **without another** `g⁴` boost. Lensing magnifies apparent area, not resolved surface brightness. [Bruneton §3.4](https://ebruneton.github.io/black_hole_shader/paper.pdf) · [Gralla et al. Eqs. 9–12](https://arxiv.org/abs/1906.00873)

### Inferences
- Advect short-lived knots at disk azimuth `ϕ−Ω(r)t_emit`. Keep the first opaque hit or sum transparent hits without absorption; suppress only the background on capture. A black screen-space mask would erase foreground emission. [NASA](https://svs.gsfc.nasa.gov/13326/) · [Gralla et al.](https://arxiv.org/abs/1906.00873)
- Filter extended sky and point stars separately. Estimate footprints from derivatives of the escaped 3D direction, sum stellar flux across the footprint, and supersample pixels straddling different ray outcomes. Test radial rays and coplanar views separately to avoid normalizing zero cross products. [Bruneton §§3.2–3.3](https://ebruneton.github.io/black_hole_shader/paper.pdf) · [DNGR App. A.3](https://arxiv.org/html/1502.03808v2)

### Gaps
- No measured native RTX 4090 timing. Bruneton’s GTX 960 at 1080p delivered 114–160 fps with tables versus 41–45 fps with comparable numerical tracing; profile native resolution, especially star filtering, before setting a frame budget. [Table 1](https://ebruneton.github.io/black_hole_shader/paper.pdf)

## What visual benchmarks should an orbital pass satisfy?

### Takeaway
Validate the capture silhouette against geometry first, then enable emission, motion, and finally bloom. The apparent dark center of an emitting disk need not match the capture silhouette. [Gralla et al. Figs. 2–5](https://arxiv.org/abs/1906.00873)

### Cited Findings
- **Uniform sky, disk off.** Critical radius at infinity `b_c=3√3/2≈2.598 Rs`. A static camera at `R≥1.5` measures angular radius `asin(b_c√(1−1/R)/R)` with `R` in Rs: **45° at `R=3`, 90° at `R=1.5`**. Inside the photon sphere use the supplementary angle; a moving camera requires aberration. [Perlick & Tsupko Eqs. 6–7](https://arxiv.org/html/2105.07101v2) · [DNGR Fig. 12](https://arxiv.org/html/1502.03808v2)
- **Inclination sweep.** NASA’s corrected 360° movie shows the far side bending above the disk, its underside visible below, faster inner knots shearing into lanes, and the approaching side brighter. For a stationary face-on observer the directional brightness contrast vanishes; apparent rotation reverses below the disk. [NASA Goddard, Schnittman](https://svs.gsfc.nasa.gov/13326/)
- **Ring hierarchy.** Distinguish the broader secondary disk image from higher-order photon images. Near criticality each extra half-turn reduces distance to the critical curve by about `e^π≈23` in Schwarzschild. Plane crossings inside the disk cavity emit nothing. Avoid a uniformly bright painted rim. [Gralla et al. Figs. 2, 4](https://arxiv.org/abs/1906.00873) · [Bruneton §3.3.3](https://ebruneton.github.io/black_hole_shader/paper.pdf)

### Inferences
- Orbit past a checkerboard and isolated stars to detect seams, blinking and over-bending; compare sampled escape angles and disk radii against converged numerical rays. Toggle color shift and intensity independently as in DNGR Fig. 15, not its stylized flare image. [DNGR Figs. 12, 15–16](https://arxiv.org/html/1502.03808v2) · [Seiskari’s early GLSL tracer, known artifacts](https://github.com/oseiskar/black-hole#known-artefacts)

### Gaps
- These benchmarks do not validate Kerr frame dragging, a thick turbulent plasma, or a unique disk color. DNGR uses Kerr ray bundles; Bruneton explicitly models a simplified Schwarzschild disk. [DNGR](https://arxiv.org/html/1502.03808v2) · [Bruneton](https://ebruneton.github.io/black_hole_shader/paper.pdf)
