"""
Small test print: one letter cell of the faceplate (default: the I of EIS, row 4, column 1)
(only the 2 mm front around the letter), to try out settings against light bleeding at the letter edges.

  python build_testpiece.py Word_clock_faceplate.stl out_dir [white_mm] [overlap_mm]

white_mm:   thickness of the single white letter layer (default 0.4)
overlap_mm: the letter inlay is made this much bigger than the hole in the body,
            so the two materials overlap instead of only touching (default 0)
"""
import sys
from pathlib import Path

import trimesh

import build_faceplate as fp

ROW, COL = 4, 1


def main(src, out, white=0.4, overlap=0.0):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    grid = fp.read_grid()
    assert grid[ROW][COL] == "I"

    original = trimesh.load(src)
    original.merge_vertices()
    body = max(original.split(only_watertight=False), key=lambda p: len(p.faces))
    (minx, miny, _), (maxx, maxy, maxz) = body.bounds

    plate = fp.to_manifold(body)
    plate = plate + fp.to_manifold(trimesh.creation.box(bounds=[[minx, miny, 0], [maxx, maxy, fp.FRONT]]))
    text = fp.letters_2d(grid)
    plate = plate - fp.to_manifold(fp.extrude(text, -0.5, fp.FRONT + 0.05))

    # cut out only the 2 mm front around the letter, 4 mm margin
    cx, cy = fp.cell_center(ROW, COL)
    lx0, ly0, lx1, ly1 = fp.shapely.affinity.translate(fp.glyph_polygon("I"), cx, cy).bounds
    m = 4.0
    box = trimesh.creation.box(bounds=[[lx0 - m, ly0 - m, -1], [lx1 + m, ly1 + m, fp.FRONT]])
    piece = fp.to_trimesh(plate ^ fp.to_manifold(box))

    letter = fp.glyph_polygon("I")
    letter = fp.shapely.affinity.translate(letter, cx, cy)
    if overlap > 0:
        letter = letter.buffer(overlap, join_style=2)
    inlay = fp.extrude(letter, 0, white)

    name = f"testpiece_I_weiss{white:g}mm_overlap{overlap:g}mm"
    scene = trimesh.Scene()
    scene.add_geometry(piece, node_name="Rahmen")
    scene.add_geometry(inlay, node_name=f"Buchstabe weiss 0-{white:g}mm")
    scene.export(out / f"{name}.3mf")
    piece.export(out / f"{name}_rahmen.stl")
    inlay.export(out / f"{name}_buchstabe.stl")
    print(name, "watertight:", piece.is_watertight, "size:", [round(v, 1) for v in piece.extents])


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2],
         float(sys.argv[3]) if len(sys.argv) > 3 else 0.4,
         float(sys.argv[4]) if len(sys.argv) > 4 else 0.0)
