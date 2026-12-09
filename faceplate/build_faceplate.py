"""
Builds the Swiss German faceplate from johniak's original faceplate STL.

Keeps the original frame, light grid and screw posts (everything above the 2 mm front),
replaces the letters in the 2 mm front with the grid from esp/wordclock/src/SwissTime.h,
and creates the letter inlays (0-1.2 mm and 1.2-1.6 mm) like the original.

Usage:
  pip install trimesh manifold3d shapely matplotlib numpy networkx lxml
  python build_faceplate.py Word_clock_faceplate.stl out_dir
  python build_faceplate.py Word_clock_faceplate.stl out_dir 0.4   (only white PLA: one 0.4 mm letter layer)
"""
import re
import sys
from pathlib import Path

import manifold3d as mf
import numpy as np
import shapely
import trimesh
from matplotlib.font_manager import FontProperties
from matplotlib.textpath import TextPath
from shapely.geometry import Polygon
from shapely.ops import unary_union

HERE = Path(__file__).resolve().parent
HEADER = HERE.parent / "esp" / "wordclock" / "src" / "SwissTime.h"

# Measured from the original faceplate (mm). The plate is modelled face down:
# z = 0 is the visible front, column 0 is at high x, row 0 at high y.
CELL_X0, CELL_Y0 = 12.5, 12.5
CELL_W, CELL_H = 13.05, 13.51
PITCH_X, PITCH_Y = 13.5545, 14.01
COLS, ROWS = 12, 11
FRONT = 2.0          # thickness of the front with the letter holes
INLAY_SPLIT = 1.2    # lower inlay 0-1.2, upper inlay 1.2-1.6 (as in the original)
INLAY_TOP = 1.6

CAP_HEIGHT = 9.0     # height of a capital letter (original: ~10.3, smaller to fit Ä Ö Ü)
FONT = FontProperties(family="DejaVu Sans", weight="normal")
DOT_DIAMETER = 3.0


def read_grid():
    text = HEADER.read_text(encoding="utf-8")
    block = re.search(r"GRID\[\d+\]\s*=\s*\{(.*?)\};", text, re.S).group(1)
    rows = re.findall(r'"([^"]+)"', block)
    assert len(rows) == ROWS and all(len(r) == COLS for r in rows), rows
    return rows


def glyph_polygon(ch):
    if ch == "·":
        return shapely.Point(0, 0).buffer(DOT_DIAMETER / 2, 32)
    ref = TextPath((0, 0), "H", size=100, prop=FONT).get_extents()
    scale = CAP_HEIGHT / ref.height
    path = TextPath((0, 0), ch, size=100, prop=FONT)
    rings = [Polygon(p * scale) for p in path.to_polygons() if len(p) >= 3]
    # even-odd fill: outer contours minus counters
    shape = Polygon()
    for ring in sorted(rings, key=lambda r: -abs(r.area)):
        ring = ring.buffer(0)
        shape = shape.symmetric_difference(ring)
    # centre horizontally on the glyph, vertically on the capital letter box
    minx, _, maxx, _ = shape.bounds
    shape = shapely.affinity.translate(shape, -(minx + maxx) / 2, -CAP_HEIGHT / 2)
    # letters with umlaut dots move down a little so the dots stay inside the cell
    if ch in "ÄÖÜ":
        shape = shapely.affinity.translate(shape, 0, -0.9)
    # mirror, because the plate is printed face down
    return shapely.affinity.scale(shape, xfact=-1, origin=(0, 0))


def cell_center(row, col):
    x = CELL_X0 + CELL_W / 2 + (COLS - 1 - col) * PITCH_X
    y = CELL_Y0 + CELL_H / 2 + (ROWS - 1 - row) * PITCH_Y
    return x, y


def letters_2d(grid):
    shapes = []
    for r, row in enumerate(grid):
        for c, ch in enumerate(row):
            x, y = cell_center(r, c)
            shapes.append(shapely.affinity.translate(glyph_polygon(ch), x, y))
    return unary_union(shapes)


def extrude(geom, z0, z1):
    polys = list(geom.geoms) if hasattr(geom, "geoms") else [geom]
    meshes = []
    for p in polys:
        m = trimesh.creation.extrude_polygon(p, z1 - z0)
        m.apply_translation([0, 0, z0])
        meshes.append(m)
    return trimesh.util.concatenate(meshes)


def to_manifold(mesh):
    return mf.Manifold(mf.Mesh(vert_properties=np.asarray(mesh.vertices, np.float32),
                               tri_verts=np.asarray(mesh.faces, np.uint32)))


def to_trimesh(man):
    m = man.to_mesh()
    return trimesh.Trimesh(vertices=m.vert_properties[:, :3], faces=m.tri_verts)


def main(src, out, white=None):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    grid = read_grid()

    original = trimesh.load(src)
    original.merge_vertices()
    body = max(original.split(only_watertight=False), key=lambda p: len(p.faces))
    (minx, miny, _), (maxx, maxy, _) = body.bounds

    plate = to_manifold(body)
    plate = plate + to_manifold(trimesh.creation.box(bounds=[[minx, miny, 0], [maxx, maxy, FRONT]]))

    text = letters_2d(grid)
    plate = plate - to_manifold(extrude(text, -0.5, FRONT + 0.05))
    plate_mesh = to_trimesh(plate)

    if white is not None:
        # Single-material letters: only a thin white layer at the front, the rest of
        # each letter stays open so more light gets through.
        inlay = extrude(text, 0, white)
        name = f"faceplate_ch_letters_0-{white:g}mm.stl"
        plate_mesh.export(out / "faceplate_ch_body.stl")
        inlay.export(out / name)
        scene = trimesh.Scene()
        scene.add_geometry(plate_mesh, node_name="Rahmen")
        scene.add_geometry(inlay, node_name=f"Buchstaben weiss 0-{white:g}mm")
        scene.export(out / "faceplate_ch.3mf")
        print("plate watertight:", plate_mesh.is_watertight)
        return

    inlay_low = extrude(text, 0, INLAY_SPLIT)
    inlay_high = extrude(text, INLAY_SPLIT, INLAY_TOP)

    plate_mesh.export(out / "faceplate_ch_body.stl")
    inlay_low.export(out / "faceplate_ch_letters_0-1.2mm.stl")
    inlay_high.export(out / "faceplate_ch_letters_1.2-1.6mm.stl")

    scene = trimesh.Scene()
    scene.add_geometry(plate_mesh, node_name="Rahmen")
    scene.add_geometry(inlay_low, node_name="Buchstaben 0-1.2mm")
    scene.add_geometry(inlay_high, node_name="Buchstaben 1.2-1.6mm")
    scene.export(out / "faceplate_ch.3mf")
    print("plate watertight:", plate_mesh.is_watertight, "volume:", round(plate_mesh.volume, 1))


if __name__ == "__main__":
    # optional third argument: thickness in mm of a single white letter layer
    main(sys.argv[1], sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else None)
