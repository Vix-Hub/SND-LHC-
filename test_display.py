import numpy as np
import matplotlib.pyplot as plt

# ============================================================
# SELECT ANGLE SET
# ============================================================
ANGLE_SET = "old"   # "old" or "new"

# ============================================================
# Track positions (UNCHANGED)
# ============================================================
base_tracks = [
    {"id": 0, "X": 106125.0, "Y": 61603.0,  "Z": -13150.0},
    {"id": 1, "X": 105993.0, "Y": 62475.8,  "Z": -13150.0},
    {"id": 2, "X": 105852.0, "Y": 61984.2,  "Z": -13150.0},
    {"id": 3, "X": 105809.0, "Y": 62383.2,  "Z": -13150.0},
    {"id": 4, "X": 106045.0, "Y": 62264.5,  "Z": -13150.0},
    {"id": 5, "X": 105862.0, "Y": 62317.8,  "Z": -13150.0},
]

# ============================================================
# OLD angles
# ============================================================
angles_old = {
    0: {"TX":  0.343157,   "TY": -0.951511},
    1: {"TX":  0.157174,   "TY":  0.279941},
    2: {"TX": -0.0416784,  "TY": -0.410592},
    3: {"TX": -0.100767,   "TY":  0.148116},
    4: {"TX":  0.220232,   "TY": -0.0112287},
    5: {"TX": -0.0279488,  "TY":  0.0568553},
}

# ============================================================
# NEW angles (test)
# ============================================================
angles_new = {
    0: {"TX":  0.349518,   "TY": -0.961732},
    1: {"TX":  0.155404,   "TY":  0.268559},
    2: {"TX": -0.0388825,  "TY": -0.423325},
    3: {"TX": -0.101661,   "TY":  0.135023},
    4: {"TX":  0.220383,   "TY": -0.0222099},
    5: {"TX": -0.0282417,  "TY":  0.0442382},
}

angles = angles_new if ANGLE_SET == "new" else angles_old
ANGLE_LABEL = "No LocalAngles" if ANGLE_SET == "new" else "LocalAngles"

# Merge positions + angles
tracks = []
for trk in base_tracks:
    t = trk.copy()
    t.update(angles[trk["id"]])
    tracks.append(t)

# ============================================================
# True vertex (corrected)
# ============================================================
true_vertex = {
    "X": 105882.0,
    "Y": 62276.9,
    "Z": -13866.6
}

# ============================================================
# Extrapolation & zoom settings
# ============================================================
z = np.linspace(-16000, -9000, 800)

DZ_ZOOM = 300
DX_ZOOM = 300
DY_ZOOM = 300

# ============================================================
# Z–Y FULL PROJECTION
# ============================================================
plt.figure(figsize=(9, 6))

for trk in tracks:
    y = trk["Y"] + trk["TY"] * (z - trk["Z"])
    plt.plot(z, y, label=f'Track {trk["id"]}')
    plt.scatter(trk["Z"], trk["Y"], s=25)

plt.scatter(true_vertex["Z"], true_vertex["Y"],
            s=140, marker="*", label="True vertex")

plt.xlabel("Z  [μm]")
plt.ylabel("Y  [μm]")
plt.title(f"Z–Y projection ({ANGLE_LABEL})")
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.show()

# ============================================================
# Z–Y CLOSE-UP
# ============================================================
plt.figure(figsize=(7, 6))

for trk in tracks:
    y = trk["Y"] + trk["TY"] * (z - trk["Z"])
    plt.plot(z, y)

plt.scatter(true_vertex["Z"], true_vertex["Y"],
            s=160, marker="*", label="True vertex")

plt.xlim(true_vertex["Z"] - DZ_ZOOM, true_vertex["Z"] + DZ_ZOOM)
plt.ylim(true_vertex["Y"] - DY_ZOOM, true_vertex["Y"] + DY_ZOOM)

plt.xlabel("Z  [μm]")
plt.ylabel("Y  [μm]")
plt.title(f"Z–Y close-up near vertex ({ANGLE_LABEL})")
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()

# ============================================================
# Z–X FULL PROJECTION
# ============================================================
plt.figure(figsize=(9, 6))

for trk in tracks:
    x = trk["X"] + trk["TX"] * (z - trk["Z"])
    plt.plot(z, x, label=f'Track {trk["id"]}')
    plt.scatter(trk["Z"], trk["X"], s=25)

plt.scatter(true_vertex["Z"], true_vertex["X"],
            s=140, marker="*", label="True vertex")

plt.xlabel("Z  [μm]")
plt.ylabel("X  [μm]")
plt.title(f"Z–X projection ({ANGLE_LABEL})")
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.show()

# ============================================================
# Z–X CLOSE-UP
# ============================================================
plt.figure(figsize=(7, 6))

for trk in tracks:
    x = trk["X"] + trk["TX"] * (z - trk["Z"])
    plt.plot(z, x)

plt.scatter(true_vertex["Z"], true_vertex["X"],
            s=160, marker="*", label="True vertex")

plt.xlim(true_vertex["Z"] - DZ_ZOOM, true_vertex["Z"] + DZ_ZOOM)
plt.ylim(true_vertex["X"] - DX_ZOOM, true_vertex["X"] + DX_ZOOM)

plt.xlabel("Z  [μm]")
plt.ylabel("X  [μm]")
plt.title(f"Z–X close-up near vertex ({ANGLE_LABEL})")
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()
