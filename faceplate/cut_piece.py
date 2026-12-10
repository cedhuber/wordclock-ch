"""
Cuts one cell (with its light-grid walls) out of the finished faceplate print files,
e.g. for a quick test print. Same geometry as the full faceplate.

  python cut_piece.py print/ print/testpiece/ [row] [col]
"""
import sys
from pathlib import Path

import trimesh

import build_faceplate as fp


def main(src, out, row=4, col=1):
    src, out = Path(src), Path(out)
    out.mkdir(parents=True, exist_ok=True)
    cx, cy = fp.cell_center(row, col)
    hx, hy = fp.PITCH_X / 2 + 0.5, fp.PITCH_Y / 2 + 0.5
    box = fp.to_manifold(trimesh.creation.box(bounds=[[cx - hx, cy - hy, -1], [cx + hx, cy + hy, 50]]))
    ch = fp.read_grid()[row][col]
    scene = trimesh.Scene()
    for f in ["faceplate_ch_body.stl", "faceplate_ch_letters_0-1.2mm.stl", "faceplate_ch_letters_1.2-1.6mm.stl"]:
        part = fp.to_trimesh(fp.to_manifold(trimesh.load(src / f)) ^ box)
        name = f"stueck_{ch}_{f.replace('faceplate_ch_', '')}"
        part.export(out / name)
        scene.add_geometry(part, node_name=f.replace(".stl", ""))
        print(name, [round(v, 1) for v in part.extents], part.is_watertight)
    scene.export(out / f"stueck_{ch}.3mf")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], *[int(a) for a in sys.argv[3:5]])
