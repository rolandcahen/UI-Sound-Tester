#!/usr/bin/env python3
"""
Fabrique la HRTF par défaut embarquée dans le plug-in à partir du fichier SOFA
complet du Neumann KU100 de la TH Köln (HRIR_FULL2DEG, grille de Gauss-Legendre
2°, 16 020 directions, 48 kHz, 128 échantillons).

On garde une direction sur deux en azimut et en élévation (grille ~4°, 4 050
directions) pour que le plug-in reste léger ; l'interpolation entre directions
voisines est faite en temps réel par le plug-in.

    python3 Tools/make_default_hrtf.py HRIR_FULL2DEG.sofa Resources/KU100_THK_4deg.hrir

Dépendances : numpy, h5py (pip install numpy h5py)

Format du fichier produit (petit-boutiste) :
    "BNHR"              4 octets
    version             int32 (1)
    fréquence           float64
    M (directions)      int32
    N (échantillons)    int32
    directions          M x 3 float32 (vecteurs unitaires : x avant, y gauche, z haut)
    réponses            M x 2 x N float32 (oreille gauche puis droite)

Source des données : Benjamin Bernschütz, TH Köln, « A Spherical Far Field HRIR/HRTF
Compilation of the Neumann KU 100 » (2013) — licence CC BY-SA 3.0.
"""
import struct
import sys

import h5py
import numpy as np


def main(src, dst, step_az=2, step_el=2):
    with h5py.File(src, "r") as s:
        pos = np.array(s["SourcePosition"][:], dtype=np.float64)
        ir = np.array(s["Data.IR"][:], dtype=np.float64)
        sr = float(np.array(s["Data.SamplingRate"][:]).ravel()[0])
        ptype = s["SourcePosition"].attrs.get("Type", b"spherical")
    assert ptype in (b"spherical", "spherical"), "positions sphériques attendues"

    az_vals = np.unique(np.round(pos[:, 0], 4))
    el_vals = np.unique(np.round(pos[:, 1], 4))
    keep_az = set(az_vals[::step_az])
    i0 = int(np.argmin(np.abs(el_vals)))   # on part de l'élévation la plus proche de l'horizon
    keep_el = set(el_vals[i0::step_el]) | set(el_vals[i0::-step_el])

    sel = np.array([(round(p[0], 4) in keep_az) and (round(p[1], 4) in keep_el) for p in pos])
    pos_k, ir_k = pos[sel], ir[sel]
    M, R, N = ir_k.shape
    assert R == 2

    az = np.radians(pos_k[:, 0])
    el = np.radians(pos_k[:, 1])
    dirs = np.stack([np.cos(el) * np.cos(az), np.cos(el) * np.sin(az), np.sin(el)], axis=1)

    with open(dst, "wb") as f:
        f.write(b"BNHR")
        f.write(struct.pack("<idii", 1, sr, M, N))
        f.write(dirs.astype("<f4").tobytes())
        f.write(ir_k.astype("<f4").tobytes())
    print(f"{len(pos)} -> {M} directions, {N} échantillons, {sr:.0f} Hz -> {dst}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
