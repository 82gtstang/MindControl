# Potion bottles: visible five-dose fill levels

Status: design specification for the next asset-refinement pass. The current nine-bottle Hunyuan3D job remains unchanged. The generated models may be solid with baked-in liquid colors; simply lowering material opacity on that geometry will not produce a convincing hollow bottle.

## Asset contract
For each reviewed Hunyuan3D bottle, retain the approved detailed silhouette, embellishments, cork, UVs and textures wherever applicable. Refine into a hollow clear or lightly tinted glass shell with modeled inner and outer glass surfaces, separate opaque stopper and decorations, and an independently controlled colored liquid volume. Interior liquid must not protrude through the glass or neck. Each design retains its own recognizable shape and hue. No generic replacement bottle.

Use one shared shell per design, not six complete duplicate GLBs. Export six review states (five full doses, four, three, two, one, empty), with a common origin and shell geometry. Produce a liquid volume constrained to the actual inner shape. A horizontal meniscus and calibrated fill-plane heights correspond to cumulative interior volumes of 20%, 40%, 60%, 80%, and 100% of the usable liquid capacity; uneven-shaped bottles need not have equally spaced height marks. Place five decorative etched dose graduations on a visible part of the bottle, following the same calibration. Clear empty shell remains visible with no liquid. Avoid tinting the entire shell in an opaque liquid color.

## Gameplay
Persist integer remaining_doses in the inventory item instance, initially 5; successful consumption changes it to max(remaining_doses - 1, 0). An empty bottle remains an inventory item. Failed or canceled use does not decrement. Refilling or moving an item preserves its own dose state. Display dose count (for example 3/5) in the item detail and keep held and inventory representations consistent.

In Unreal, use shell mesh plus a separately colored liquid mesh or material fill-plane with capped meniscus; update by exact calibrated fill state. If Android translucency or clipping conflicts with sorting/performance, use five small shape-conforming precomputed liquid-only meshes and no liquid mesh at zero while sharing the same glass shell. The shell must remain visually detailed, with realistic highlights; test mobile transparency and depth against backgrounds. Do not confuse material opacity with liquid quantity. Optional brief meniscus settling when changing states; no liquid animation while stowed.

## Review and acceptance
Show front and side previews of all six states, including fully empty and fully filled. Verify marker alignment, true translucent glass, colors, no liquid outside the vessel, and a visible drop after every use. Test use, empty use refusal, refill, inventory save/reload and carrying on Android. Keep original Hunyuan renders and approved models available for comparison; do not replace them before review. No new job is submitted and no running job is interrupted by this design commit.
