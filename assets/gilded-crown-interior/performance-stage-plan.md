# Gilded Crown performance stage

Status: design and placement proposal; not yet modeled, rigged, imported, or tested.

## Art direction
An intimate medieval tavern performance nook, not a modern nightclub or generic primitive. A raised worn oak platform about 3.0 m wide by 2.0 m deep and 0.30 m high, with two shallow front steps, individually readable plank seams, carved crown motifs, patinated brass fittings, burgundy velvet curtains and two warm iron lanterns. Curtains and lanterns must remain clear of performer movement. Commission an original reference for the platform and render detailed 3D assets through the project's Hunyuan3D workflow, then refine materials and collision and add to the model review gallery. Preserve the approved barmaid appearances and dresses.

## Room arrangement
The existing interior review layout (12 x 16 m room guide) has poker in the center, bartender counter on the right, fireplace along the far wall and a staircase on the left. A potential stage site is the side-wall area toward the entrance, away from the bar and stairs; final side and position require inspection of the actual assembled level and the dice table. Keep the poker chairs, dice table, doorways and all serving routes clear. Reposition a side table only if necessary, keeping a clear aisle of at least 1.2 m where possible. Give steps usable collision and a walkable navmesh link. Never block the fireplace or stair access.

## Barmaid behavior
- Preserve ordinary walk, clean and drink-delivery schedules; stage performance is an optional idle-period activity, not a replacement for service.
- Pick one or two performers only when another worker can continue serving; bartender remains behind the counter.
- Finish the current delivery, put down the tray or drinks, walk along a navigable route to the steps, climb onto the stage and face the audience.
- Use original, tasteful medieval folk-dance animation loops with natural foot planting, hand and arm motions and varied solo/pair choreography. Avoid stiff, sliding, repetitive or exaggerated motions. Existing skirt/dress and boots must not clip or deform during turns or steps.
- End naturally, walk down the steps and resume normal service. Never teleport; if route blocked, wait and retry later. Audience members may face stage or clap while seated; preserve player and NPC control.
- Warm localized light, subtle optional applause and original tavern ambience; leave music implementation to a separate original soundtrack task.

## Acceptance
Review the stage from front and side and beside the barmaid for scale. Test on Android: walk onto and off the steps, verify no collision or navmesh failures, check both dancers' feet and clothes at close range, interrupt performance for a drink request, and verify poker and dice remain playable. Stage artwork and character motion must be reviewed before marking ready. Do not stop or restart the existing potion jobs for this work.
