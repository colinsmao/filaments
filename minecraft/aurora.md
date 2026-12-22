# A 3D aurora above flat terrain

**Primary goal.** Make the aurora convincing as the viewer moves. Prioritize
the oblique view from the ground, looking above the horizon. The folds, rays
and gaps should also look natural end-on and from below.

All design ideas are untested. The rendering method is open. Minecraft blocks
and a hidden image are independent, optional ideas.

## Research worth keeping

- [UAF](https://www.gi.alaska.edu/alaska-science-forum/auroral-arcs-and-bands)
  describes thin curtains with nearly parallel, field-aligned rays. At high
  latitudes the rays are almost vertical. Their apparent convergence overhead
  comes from perspective.
- [Lawlor and Genetti](https://www.cs.uaf.edu/~olawlor/papers/2010/aurora/lawlor_aurora_2010.pdf)
  model emission as a 2D electron flux map times a height profile. For flat
  terrain this suggests `E(x,y,z) = F(x,z) × H(y)` as a starting point.
- [Michigan](https://clasp.engin.umich.edu/aurora/art-and-science/) places
  common green emission around 100 km and red around 200 km. Blue or violet
  can fringe the bottom. The sketches’ mint-to-cyan-to-violet gradient was
  an artistic choice.

## Open design questions

- How far can a winding XZ footprint and a vertical falloff go? Varying strand
  length and density could give the curtains a distinct lower edge and a soft
  upper fringe. Ribbon meshes and a volume sampled along view rays are two
  ways to render this structure.
- Will parallel sheets look like walls end-on? Winding noise contours across
  a squarer footprint could vary the fold directions while keeping individual
  rays nearly vertical. Extending curtains beyond the main view could avoid
  abrupt edges.

## Optional ideas

**Minecraft blocks.** One sketch assumed three curtains over 226 × 72 blocks,
144 blocks of height (Y 128–271) and a viewpoint 192 blocks away. Adjacent
[stained glass](https://minecraft.wiki/w/Stained_glass) blocks of the same
colour hide shared faces, so extra thickness may add little contrast.
[Froglights and sea lanterns](https://www.minecraft.net/en-us/article/block-month--froglight)
emit level 15 light and could provide sparse highlights.

**Hidden pattern.** From one lookout, overlapping folds could suggest a goat
head with sweeping curled horns and a wispy beard. A projected mask could
guide subtle changes in strand density and length. Let the pattern fade or
disappear if it detracts from the aurora.
