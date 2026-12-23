"""Folded aurora curtains, made of vertical emissive rays in block space."""
import numpy as np

NAME = "Aurora curtains"
PRIMITIVE = "luminous_boxes"
NATIVE_BLOCKS = True

# Reference distances on the first, unfolded band. Match the viewer's float
# precision so saving a default slider doesn't change the seeded layout.
_LENGTH = 220.0
_SPACING = float(np.float32(_LENGTH / 380))
_LARGE_WAVE = float(np.float32(_LENGTH / 1.35))
_SMALL_WAVE = float(np.float32(_LENGTH / 5.1))

PARAMETERS = [
    dict(key="curtains", label="Curtains", type="int", default=3, min=1, max=4,
         description="Number of folded bands. More bands add geometry and can overlap in projection."),
    dict(key="ray_height", label="Ray height scale (blocks)", type="float", default=68.0,
         min=25.0, max=120.0, description="Stretches rays upwards from their lower edges without adding boxes."),
    dict(key="brightness", label="Emission scale (per block)", type="float", default=0.075,
         min=0.0, max=0.18, description="Scales emitted RGB per block of sightline; does not change geometry."),
    dict(key="gap_count", label="Large gaps per curtain", group="Gaps", type="int", default=2, min=0, max=5,
         description="Number of seeded intervals that remove whole rays. Zero disables large gaps."),
    dict(key="gap_width", label="Gap width scale", group="Gaps", type="float", default=1., min=0., max=2.,
         enabled_if="gap_count", description="At 1 each gap spans 3.6-6.8% of the unfolded band. Wider gaps remove more rays and can overlap. Zero disables them."),
    dict(key="missing_probability", label="Peak missing probability", group="Gaps", type="float", default=.33, min=0., max=.95,
         description="Chance of omitting individual rays in quiet sections; lower elsewhere. Zero keeps every ray outside large gaps."),
    dict(key="curtain_length", label="Length (blocks)", group="Curtains and folds", type="float", default=_LENGTH, min=60., max=480.,
         description="Unfolded X span of the first band; later bands are shorter. Longer bands fit more rays and folds."),
    dict(key="separation", label="Separation (blocks)", group="Curtains and folds", type="float", default=24., min=0., max=100.,
         description="Z offset between successive bands before folding. Does not change ray count."),
    dict(key="large_amplitude", label="Large amplitude (blocks)", group="Curtains and folds", type="float", default=16., min=0., max=64.,
         description="Main Z wave amplitude. Also scales the broad X bends and their Z ripple. No change in ray count."),
    dict(key="large_wavelength", label="Large wavelength (blocks)", group="Curtains and folds", type="float", default=_LARGE_WAVE, min=32., max=480.,
         description="Broad Z wave period along the first unfolded band. Shorter gives more bends, not more rays."),
    dict(key="small_amplitude", label="Small amplitude (blocks)", group="Curtains and folds", type="float", default=5., min=0., max=24.,
         description="Fine X bends, with 60% of this amplitude in Z. Zero removes them. No change in ray count."),
    dict(key="small_wavelength", label="Small wavelength (blocks)", group="Curtains and folds", type="float", default=_SMALL_WAVE, min=8., max=180.,
         description="Fine wave period along the first unfolded band. Shorter gives more ripples, not more rays."),
    dict(key="ray_spacing", label="Ray spacing (blocks)", group="Rays", type="float", default=_SPACING, min=.125, max=2.,
         description="Nominal spacing before folding and gaps, referenced to the first band. Smaller creates more rays; actual spacing varies along folds."),
    dict(key="ray_thickness", label="Ray thickness (blocks)", group="Rays", type="float", default=1., min=.1, max=5.,
         description="Mean X width. Each ray varies from 65-135% of this; Z depth averages 2.25 times this. Thicker rays add more light, not more boxes."),
    dict(key="height_variation", label="Height variation", group="Rays", type="float", default=1., min=0., max=1.5,
         description="Strength of waves and seeded height jitter. Zero gives every ray the chosen height. No change in count."),
    dict(key="intensity_variation", label="Intensity variation", group="Rays", type="float", default=1., min=0., max=1.,
         description="Strength of quiet sections and random ray brightness. Zero retains the end taper and vertical colors. No change in count."),
]

# Violet fringe, bright mint, then cyan and a faint lavender upper tip.
_HEIGHT = [0.0, 0.12, 0.26, 0.57, 0.84, 1.0]
_PALETTE = [
    (0.32, 0.17, 0.88), (0.36, 1.00, 0.74), (0.16, 1.00, 0.56),
    (0.19, 0.82, 0.95), (0.36, 0.48, 1.00), (0.64, 0.38, 1.00),
]
_GLOW = [0.18, 0.91, 1.00, 0.57, 0.18, 0.0]
_SLICES = 16
_CURVE_COLORS = [(1., 0.78, 0.22), (1., 0.35, 0.62), (1., 0.53, 0.24), (0.77, 0.58, 1.)]


def generate(count, seed, curtains=3, ray_height=68.0, brightness=0.075, **params):
    """Return one box per ray segment; the requested star count is unused."""
    return generate_with_curves(count, seed, curtains, ray_height, brightness, **params)[0]


def generate_with_curves(count, seed, curtains=3, ray_height=68.0, brightness=0.075, *,
                         curtain_length=_LENGTH, separation=24., large_amplitude=16.,
                         large_wavelength=_LARGE_WAVE, small_amplitude=5., small_wavelength=_SMALL_WAVE,
                         ray_spacing=_SPACING, ray_thickness=1., missing_probability=.33,
                         gap_count=2, gap_width=1., height_variation=1., intensity_variation=1.):
    """Return the boxes and one continuous, unmasked base polyline per curtain."""
    rng = np.random.default_rng(seed)
    centers, emission, dimensions = [], [], []
    paths = []
    v = (np.arange(_SLICES) + 0.5) / _SLICES
    rgb = np.column_stack([np.interp(v, _HEIGHT, c) for c in np.array(_PALETTE).T])
    profile = rgb * np.interp(v, _HEIGHT, _GLOW)[:, None]
    length_scale = curtain_length / _LENGTH

    for band in range(curtains):
        base_samples = 380 - 32 * band
        samples = round(base_samples * length_scale * (_SPACING / ray_spacing))
        extra = np.random.default_rng([seed, band, 1])

        # Consume the original number of draws even at different spacings.
        # Otherwise changing density also rerolls the folds and gap locations.
        def per_ray(lo, hi):
            values = rng.uniform(lo, hi, base_samples)
            if samples <= base_samples:
                return values[:samples]
            return np.concatenate((values, extra.uniform(lo, hi, samples - base_samples)))

        u = (np.arange(samples) + per_ray(0.25, 0.75)) / samples
        a = 2 * np.pi * u
        phase = rng.uniform(-0.65, 0.65) + band * 0.85
        broad = a * length_scale * (_LARGE_WAVE / large_wavelength)
        fine = 5.1 * a * length_scale * (_SMALL_WAVE / small_wavelength)
        # Reverse X locally so folds can double back even in the front view.
        x = ((u - 0.5) * (_LENGTH - 14 * band) * length_scale + band * 4
             + (15 / 16) * large_amplitude * np.sin(2.4 * broad + phase)
             + small_amplitude * np.sin(fine - phase))
        z = (29 - separation * band + large_amplitude * np.sin(1.35 * broad + phase)
             + 0.5 * large_amplitude * np.sin(2.8 * broad - phase)
             + 0.6 * small_amplitude * np.sin(fine + phase))
        y = 44 + 4 * band + 5 * np.sin(a + phase) + 2.5 * np.sin(3 * a - phase)
        paths.append(np.column_stack((x, y, z)))
        height_factor = (0.81 + 0.18 * np.sin(2.2 * a + phase)
                         + 0.11 * np.sin(5.4 * a) + per_ray(-0.13, 0.13))
        height = ray_height * (1 + height_variation * (height_factor - 1))
        # Wide quiet sections plus individual missing rays. The end taper
        # fades the finite band instead of giving it two equally bright edges.
        quiet = 0.5 + 0.5 * np.sin(2.2 * a + 1.6 * np.sin(a + phase) + phase)
        keep = per_ray(0., 1.) >= (missing_probability / .33) * (0.07 + 0.26 * quiet**2)
        # Always draw the original pair; additional intervals have a separate
        # stream, so editing gaps only masks rays, never changes the survivors.
        middles = rng.uniform([0.21, 0.61], [0.39, 0.79])
        widths = rng.uniform(0.018, 0.034, 2)
        if gap_count > 2:
            gaps = np.random.default_rng([seed, band, 2])
            middles = np.r_[middles, gaps.uniform([.46, .06, .86], [.54, .14, .94])]
            widths = np.r_[widths, gaps.uniform(.018, .034, 3)]
        if gap_width > 0:
            for middle, width in zip(middles[:gap_count], widths[:gap_count]):
                keep &= np.abs(u - middle) > width * gap_width
        local_gain = (1 - 0.47 * quiet) * per_ray(0.38, 1.0)
        gain = (np.sin(np.pi * u)**0.65 * (0.69 * (1 - intensity_variation) + local_gain * intensity_variation)
                * (1 - 0.12 * band))
        width = ray_thickness * per_ray(0.65, 1.35)
        depth = ray_thickness * per_ray(1.65, 2.85)

        h = height[keep, None]
        xyz = np.empty((len(h), _SLICES, 3))
        xyz[:, :, 0] = x[keep, None]
        xyz[:, :, 1] = y[keep, None] + h * v
        xyz[:, :, 2] = z[keep, None]
        dims = np.empty_like(xyz)
        dims[:, :, 0] = width[keep, None]
        dims[:, :, 1] = h / _SLICES
        dims[:, :, 2] = depth[keep, None]
        centers.append(xyz.reshape(-1, 3))
        emission.append((brightness * gain[keep, None, None] * profile).reshape(-1, 3))
        dimensions.append(dims.reshape(-1, 3))

    boxes = tuple(np.concatenate(bands) for bands in (centers, emission, dimensions))
    path_colors = [_CURVE_COLORS[i % len(_CURVE_COLORS)] for i in range(len(paths))]
    return boxes, paths, path_colors
