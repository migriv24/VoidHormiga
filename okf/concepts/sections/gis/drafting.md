---
type: Concept
title: The map as a drafting table — selecting, keys, labels that fit, units, pictures
description: "Opened 2026-12-24. The author's five asks for Hormiga Maps: box select by overlap with a tolerance, keys for the tools, labels that turn to fit a tall shape, CAD as the model for a floor plan (moving several keeps their spacing, dimensions shown, sizes typed), and pictures laid on the map as shapes. Hormiga Maps gets the desktop map in a window of its own. What each means, what was decided, and what waits."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-24T00:00:00Z
---

# What the author asked (2026-12-24)

> "For hormiga maps, I wanna give some general map control stuff:
> 1. Click and drag to multi select items (make sure this doesn't conflict with other things)
> 2. Keyboard shortcuts for tool options. Like R for rectangle or something
> 3. Text also being able to be flipped horizontally. I find myself sometimes
>    making very tall and narrow rectangles. I would like for the name of the
>    shape to still be visible ... it can be rotated such that the area of the
>    text itself fits into the shape. If this can be generalized to polygons that
>    would be great. But I also would like the default to be normal horizontal if possible
> 4. Let's consider CAD drawings and such to be big inspirations for Mapa, units
>    between shapes and stuff, maintenance of ratio, etc. This is mostly for floor
>    plans ... I'm mostly wanting this so that I can maintain ratio distance, even
>    if I move multiple objects.
> 5. Image overlays for maps. Images to be place on top of a map, and on a layer
>    and stuff. Very similar to a shape. Able to be stretched and cropped and stuff
>    as well"

Asked how, they chose (2026-12-24):

- **Hormiga Maps gets the desktop map.** On a computer, `voidhormiga-maps` and
  `--app maps` open the full application's map (the canvas, Inspector,
  Overview, Layers, Actions) in a window of its own, as Hormiga Pagina opens
  Pagina and Hormiga Calendar its own window. Everything below is built once,
  in that map, so the Map tab of Void Hormiga has it too. `--phone` still plays
  the phone's map, which keeps its touch model (multi-select was left out of it
  on purpose: [phone](/concepts/sections/gis/phone.md)).
- **Shift-drag stays the box.** A plain drag on the map still pans. What was
  wrong is *what the box catches*: *"only if I've selected the ENTIRE object
  ... it shouldn't be that way. I think the selection area only needs to
  overlap with the shapes on a specific layer. Maybe we can have a 'tolerance'
  value for this? The lower tolerance, the more strict the area overlap needs
  to be. I also feel this should apply to the earth as well."*
- **CAD, first round:** moving several keeps their spacing; dimensions shown;
  sizes and positions typed. Units per canvas (a choice of m, cm, ft, in,
  squares) waits.
- **Pictures:** on Earth and on plans, stretched, cropped and faded, in the
  first version. Rotation, and pinning a scan to Earth by known points, after.

# 1. The box catches what it overlaps

A shift-drag draws the box, as before; a shift-click toggles one thing.

- **A shape is caught by the share of it inside the box.** Its area inside
  the box over its whole area (an open path: its length inside over its
  length); a marker by whether its point is inside. `domain/map_select.hpp`
  clips the outline to the box (Sutherland–Hodgman), so a concave room or an
  L-shaped hall counts by what is really inside, not by its bounding box.
- **The tolerance** is how much of a shape may lie *outside* the box: at 100 %
  touching it is enough, at 0 % all of it must be inside (what the box did
  before). Lower is stricter, as the author put it. Default 100 %: *"the
  selection area only needs to overlap"*. It is a view setting kept in the
  database (`config` key `view.map.select_tolerance`, 0–1, written when the
  slider is let go), set from the grouped-squares button among the tools on
  the canvas. Whether it should be this device's instead is
  [Q214](/developer_questions.md).
- **Only the layer being edited.** When the canvas has layers, the box catches
  shapes and markers on the edited layer only (the one chosen in Layers); a
  canvas with no layers is one layer. Shift-click still reaches anything,
  because it names one thing on purpose.
- Earth and plans alike: the arithmetic is on the screen, where both are flat.

# 2. Keys for the tools

Only while the pointer is over the map and no text field has the keyboard, so
typing a label never switches a tool. Each tool's tooltip says its key.

| key | does |
|---|---|
| V | select and move (the arrow) |
| R | rectangle |
| E | ellipse |
| P | polygon |
| I | a picture (an image overlay): asks for the file |
| G | snap to the grid on or off (a plan) |
| Esc | stop drawing; with nothing drawing, select nothing (as before) |
| Delete | delete what is selected (one batch, one undo; shapes and pictures only, never a contact or an event: those are taken off the map from their menu, [Q215](/developer_questions.md)) |
| Ctrl+A | select everything on the edited layer |
| arrows | move what is selected one grid step on a plan (one pixel's worth on Earth); with Shift, ten |
| Enter, Backspace | the polygon tool's own (finish, undo a corner), unchanged |

`P` for a path was considered; a path is not a tool of its own today (paths
are generated through what is selected), so it has no key.

# 3. Labels that turn to fit

A label stays **horizontal whenever it fits**. When it does not (a tall,
narrow room), it turns to lie along the shape's long side, reading bottom to
top as a CAD drawing writes a vertical dimension. For a polygon "the long side"
is the long side of the smallest rectangle that holds it (any angle), so a
diagonal hallway's label runs down the hallway.

- `label_orient` on the shape: blank = **auto** (the above), `horizontal`
  (never turns), `vertical` (always along the long side), set in the label
  card of the Inspector. Auto is the default for every shape, old ones too: a
  label that fitted before is drawn exactly as before.
- A turned label is centred in the shape; the nine positions (`label_pos`)
  place a horizontal one.
- `domain/label_fit.hpp` decides (pure, tested); the drawing is the shared
  `draw_shape_label`, so the desktop and the phone turn labels alike. The PNG
  export and the website's map do not turn them yet.

# 4. CAD on a floor plan: spacing, dimensions, typed sizes

The author: *"maintain ratio distance, even if I move multiple objects."*

- **Moving several keeps their spacing.** With several selected, a drag on any
  one of them moves them all by the same distance (markers, shapes, polygons,
  pictures), shown as it moves, written on release as one batch (one undo).
  With snap on, the one under the pointer lands on the grid and the rest keep
  their offsets from it, so nothing is pulled out of place by snapping each.
  The arrow keys do the same by one grid step.
- **Dimensions shown.** One selected shape shows its width and height along its
  edges (a polygon or a path: the length of each side, up to 40 sides); two
  selected things show the distance between their centres on a dashed line.
  In the canvas's unit on a plan (`Canvas::unit`, metres unless set), metres or
  kilometres on Earth (`domain/map_measure.hpp`).
- **Sizes and positions typed.** The Inspector's *Size and place* card for one
  shape: X and Y of its centre, width and height, in the canvas's unit (on
  Earth: the centre's latitude and longitude, the size in metres). A number may
  carry its unit (`3.5`, `350 cm`, `12 ft`, `4'6"`); it is converted to the
  canvas's. **Keep proportions** (a checkbox under width and height) scales
  the other side with the one typed; **Shift while dragging a corner handle** keeps
  them too, as in a drawing program. A polygon scales about its centre.
- Waits: a canvas's unit chosen from a list (the field exists; the plan's
  Layers card would offer m, cm, ft, in, squares), a scale bar in it,
  dimensions that stay on the drawing (annotations), constraints between
  shapes (equal spacing, aligned edges), walls with thickness and door gaps.

# 5. Pictures on the map

A picture is **a map shape of kind `image`**: on a layer like any shape,
between two corners (`geo1`, `geo2`), drawn **before every other shape**, so a
scanned plan lies under the rooms drawn on it, and over the tiles or the
plan's floor.

| field | |
|---|---|
| `image` | the picture, a path in the database's assets (imported as any picture is) |
| `crop` | the part of it shown, `u0,v0,u1,v1` in 0–1 of the picture; blank = all of it |
| `opacity` | 0.05–1; blank = 1 |

- **Placed** with the picture tool (`I`, or the picture button among the
  tools): choose a file, and it is laid in the middle of the view at its own
  proportions, filling about half of it. A picture can also be made from the
  CLI: `rune new mapshape plan-scan`, `set plan-scan kind image`, `set
  plan-scan image <assets path>`, its corners and canvas.
- **Stretched** by the eight handles every box shape has (Shift keeps its
  proportions).
- **Cropped**: *Crop* in its Inspector card turns the handles into a crop: a
  handle moved inward hides that part of the picture without moving what stays
  (the shown part and its corners change together; the whole picture shows
  faintly while a crop is dragged); *Show all of it* undoes the crop. A crop
  stops at the picture's edges. Dragging inside the frame still moves it.
- **Faded** with the opacity slider, to trace over it.
- It is selected, moved, deleted, box-selected and given tags like any shape;
  it can carry a label. It gives tags to what is inside it only if it is given
  `bestows`, as any shape.
- Not yet: rotation; pinning a scan to Earth by two or three known points
  (georeferencing, [roadmap](/concepts/sections/gis/roadmap.md)); pictures on
  the phone's map, in the PNG export and on the website's map (they draw the
  shape's outline there, or nothing).

# Where it runs

The full application's map, so the Map tab of Void Hormiga and **Hormiga Maps
on a desktop** (`voidhormiga-maps`, `--app maps`, `desk/deskmaps.cpp`). The
latter fills its window with that map under a menu: **Maps** (the database:
new, open, recent, save, save to folder, a copy, sharing, quit), **Edit** (undo,
redo), **Help** (the keys). Ctrl+S saves, Ctrl+Z / Ctrl+Y undo and redo,
Ctrl+Q quits. It works in a Rancho cache of its own (`hormiga-maps`), takes
turns with the other apps through the `.miga` on focus, as Calendar and Pagina
do, and keeps its own window layout (`maps-imgui.ini`).

# Where the code is

| | |
|---|---|
| `domain/map_select.hpp` | the share of a ring or a line inside a box |
| `domain/label_fit.hpp` | horizontal if it fits, else the long side's angle |
| `domain/map_measure.hpp` | lengths in a unit, typed lengths read back |
| `ui/map_draft.cpp` | the box's catch, the keys, moving several, dimensions, the *Size and place* card |
| `ui/map_image.cpp` | pictures: drawn, placed, cropped, their card |
| `desk/deskmaps.cpp` | Hormiga Maps' desktop window |
| `tests/map_draft_smoke.cpp` | the three domain headers |
