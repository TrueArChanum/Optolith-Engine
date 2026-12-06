
// metzler_editor.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */


/*
TODO

# ⭐ 4. Add 3D Picking (Raycast)
In 3D mode, you want to click walls, floors, ceilings, actors.

### Implement:
- **Raycast from camera**
- Intersect with:
- Wall segments
- Floor/ceiling planes
- Sprites (optional)

### Use cases:
- Select wall → edit texture
- Select sector → edit floor/ceiling height
- Select actor → move/delete

This is how Build Engine editors worked.

---

# ⭐ 5. Add Property Panels (UI)
Once you can select things, you need to edit them.

### Panels to implement:
- **Sector properties**
- floor height
- ceiling height
- brightness
- textures
- **Linedef properties**
- flags
- textures
- special actions
- **Actor properties**
- type
- angle
- spawn flags

This is where your editor becomes powerful.

---

# ⭐ 6. Add Gizmos (3D Handles)
In 3D mode, add:

- **Move gizmo**
- **Rotate gizmo**
- **Scale gizmo**

This makes 3D editing intuitive.

---

# ⭐ 7. Add Texture Browser
For walls, floors, ceilings.

### Features:
- **Texture picker**
- Preview
- Search
- Apply to selected wall/sector

This is essential for level design.

---

# ⭐ 8. Add Undo/Redo
This is mandatory for any real editor.

### Implement:
- **Command stack**
- Each edit = command
- Push to stack
- Undo pops
- Redo re‑applies

---

# ⭐ 9. Add Save/Load of Editor Format
Your editor should save a human‑readable format:

txt file

### Implement:
- **Save map**
- **Load map**

---

# ⭐ 10. Add Export to Game Format
Your editor already rebuilds the world into engine structures.

Now formalize it:

- **Export to engine map format**
- Bake BSP
- Bake subsectors
- Bake collision
- Bake lighting

This is the final step to make the editor production‑ready.

---

# ⭐ BONUS: Advanced Features (Build Engine Style)

### Optional but awesome:
- **Sloped floors/ceilings**
- **Sector portals**
- **Room‑over‑room**
- **Real‑time lighting preview**
- **Prefab library**

---






























### ### RULES! ### ###

# ⭐ Why you need rules
Your engine is **sector‑based**, just like:

- Doom
- Duke Nukem 3D (Build Engine)
- Blood / Shadow Warrior
- GZDoom Builder

These engines **cannot** handle:

- broken polygons
- self‑intersecting sectors
- holes that aren’t closed
- orphaned linedefs
- vertices that don’t belong to any sector
- sectors with zero area
- overlapping sectors that aren’t portals
- walls that disappear because the BSP can’t split them

So yes — you need **guardrails**.

---

# ⭐ The 8 Rules Every Doom‑like Editor Must Enforce

Below are the rules used by Doom Builder, Build Engine tools, and TrenchBroom.
These are the rules that keep your BSP stable and your renderer happy.

---

## ⭐ Rule 1 — **Sectors must be closed polygons**
A sector must be:

- a loop
- with no gaps
- with no T‑junctions
- with no self‑intersections

If the user deletes a linedef that breaks the loop → **editor must refuse**.

**Guardrail:**
When deleting a wall, check:

- Does this linedef have exactly 2 neighbors?
- Does removing it break the polygon?
- If yes → block deletion.

---

## ⭐ Rule 2 — **Vertices must not overlap unless merged**
If the user drags a vertex onto another vertex:

- merge them
- update all linedefs
- re‑triangulate the sector

If you don’t merge → BSP cracks.

---

## ⭐ Rule 3 — **No zero‑length linedefs**
If the user drags a vertex onto itself:

- delete the linedef
- or block the move

Zero‑length edges break triangulation.

---

## ⭐ Rule 4 — **No self‑intersecting sectors**
If the user drags a vertex and the polygon crosses itself:

- highlight the error
- block the move
- or auto‑split into two sectors (advanced)

Self‑intersections break BSP and rendering.

---

## ⭐ Rule 5 — **No overlapping sectors unless portals**
Build Engine allowed “room over room” using portals.
Doom did not.

Your engine (so far) is Doom‑style → **no overlapping sectors**.

Guardrail:

- When creating a new sector, check if its polygon overlaps another sector’s polygon.
- If yes → block or warn.

---

## ⭐ Rule 6 — **Every linedef must belong to exactly one or two sectors**
- 1 sector → one‑sided wall
- 2 sectors → two‑sided wall

If a linedef ends up with 0 sectors → invalid
If a linedef ends up with 3+ sectors → invalid

---

## ⭐ Rule 7 — **Sector must have at least 3 vertices**
A sector with 2 or fewer vertices is invalid.

If deleting a vertex causes this → block deletion.

---

## ⭐ Rule 8 — **No “dangling” geometry**
These must never exist:

- vertices not used by any linedef
- linedefs not used by any sector
- sectors with no linedefs

Your editor should auto‑clean or warn.

---

# ⭐ What Build Engine did (Duke Nukem 3D)

The Build Engine editor (Mapster32) enforced:

- closed loops
- no self‑intersections
- no zero‑length walls
- no overlapping sectors
- no holes unless explicitly created
- no orphan vertices
- no invalid wall references

If you broke a rule, the editor:

- beeped
- refused the action
- or auto‑fixed it

This is why Build maps rarely “break”.

---

# ⭐ What your editor should do next

Here’s the practical implementation order:

### ✔ Step 1 — Add geometry validation
Implement a function:

```c
bool Sector_IsValid(Sector* s);
```

Checks:

- closed loop
- no self‑intersections
- no zero‑length edges
- no duplicate vertices

### ✔ Step 2 — Add deletion guardrails
When deleting a wall:

- simulate deletion
- run Sector_IsValid
- if invalid → block deletion

### ✔ Step 3 — Add vertex merge rules
When dragging a vertex:

- if it overlaps another vertex → merge
- if it causes self‑intersection → block

### ✔ Step 4 — Add auto‑cleanup
After every edit:

- remove orphan vertices
- remove orphan linedefs
- rebuild sector loops

### ✔ Step 5 — Add visual warnings
In 2D mode:

- highlight invalid geometry in red
- show warnings in UI

---


*/


/*
TODO
geometry validation & guardrails
This is the heart of your “Build Engine-grade” stability.


bool Sector_IsValid(const EdSector* s)
{
    if (s->v_count < 3)
        return false;

    // 1) no zero-length edges
    for (int i = 0; i < s->v_count; ++i) {
        int i0 = s->v_start + i;
        int i1 = s->v_start + ((i + 1) % s->v_count);
        EdVertex* a = &g_ed_vertices[i0];
        EdVertex* b = &g_ed_vertices[i1];
        float dx = b->x - a->x;
        float dy = b->y - a->y;
        if (dx*dx + dy*dy < 1e-6f)
            return false;
    }

    // 2) no duplicate vertices
    for (int i = 0; i < s->v_count; ++i) {
        EdVertex* a = &g_ed_vertices[s->v_start + i];
        for (int j = i + 1; j < s->v_count; ++j) {
            EdVertex* b = &g_ed_vertices[s->v_start + j];
            if (fabsf(a->x - b->x) < 1e-5f &&
                fabsf(a->y - b->y) < 1e-5f)
                return false;
        }
    }

    // 3) closed loop is implicit via v_count and wrap; ensure no self-intersections
    if (sector_has_self_intersections(s))
        return false;

    return true;
}

Deletion guardrails
Before deleting a vertex, linedef, or sector:

Simulate the change on a copy of the editor map.

Run Sector_IsValid on all affected sectors.

If any becomes invalid, block the edit and show a warning.

Example for deleting a vertex:

bool EditorOps_CanDeleteVertex(int v_index)
{
// copy sectors that reference this vertex, adjust indices, then validate
}


7.3. Vertex merge rules
When moving a vertex:

If it ends up within epsilon of another vertex, merge them:

Update all EdLinedef references from old index to new index.

Remove the old vertex from g_ed_vertices (or mark as dead and compact later).

Re-validate sectors.

If merge would cause self-intersection or other invalidity, block the move.

7.4. Automatic cleanup
After any edit:

Remove orphan vertices (not referenced by any linedef).

Remove orphan linedefs (zero-length or not referenced by any sector).

Ensure each sector’s vertex loop is consistent with its linedefs (or keep sectors defined purely by vertex loops and derive linedefs from them).

7.5. Visual warnings
In Editor2D_Render:

If a sector is invalid, draw its outline in red and maybe overlay a hatch pattern.

Also show a text warning somewhere: “Invalid geometry in sector X: self-intersection”.

*/


#pragma once

#include "SDL.h"
#include <stdbool.h>
#include "metzler_types.h"

// View mode
typedef enum {
    EDITOR_VIEW_2D,
    EDITOR_VIEW_3D
} EditorViewMode;

// Selection types
typedef enum {
    EDITOR_SEL_NONE,
    EDITOR_SEL_VERTEX,
    EDITOR_SEL_LINEDEF,
    EDITOR_SEL_SIDEDEF,
    EDITOR_SEL_SECTOR,
    EDITOR_SEL_ACTOR
} EditorSelectionType;

typedef struct {
    EditorSelectionType type;
    int index; // index into global arrays (sectors, linedefs, etc.)
} EditorSelection;

// Current editor state (global for now)
extern EditorViewMode   g_editor_view;
extern EditorSelection  g_editor_selection;
extern bool             g_editor_dirty;   // world needs rebuild?

void Editor_Init(void);
void Editor_Shutdown(void);

void Editor_HandleEvent(const SDL_Event* e);
void Editor_Update(float dt);
void Editor_Render(void);
