# -*- coding: utf-8 -*-

import sqlite3
import sys
import numpy as np
import pyqtgraph.opengl as gl

from PyQt5.QtWidgets import QApplication, QToolTip
from PyQt5.QtCore import Qt
from PyQt5.QtGui import QVector4D


DB_NAME = "examine.db"
TABLE_NAME = "scannedrange"

MAX_POINTS = 30_000_000
POINT_SIZE = 2.0

XY_WIDTH = 300.0
K_HEIGHT = 180.0
SLICE_SPACING = 3.0

# New: scale XYRatio separately inside each |X| slice
PER_SLICE_XY_SCALING = True
MIN_SLICE_RATIO_SPAN = 1e-18

MOVE_STEP = 20.0
FAST_MOVE_MULTIPLIER = 5.0
ROTATE_SPEED = 0.25

EXCLUDE_ABOVE_MAX_K_PERCENT = 1.00
K_HIGHLIGHT_THRESHOLD = 1000

SHOW_REFERENCE_CUBE = True
CUBE_ALPHA = 0.06
EDGE_ALPHA = 0.55
EDGE_WIDTH = 2

PICK_RADIUS_PIXELS = 12


class MovableGLViewWidget(gl.GLViewWidget):
    def __init__(self):
        super().__init__()

        self.base_distance = 500
        self.base_elevation = 25
        self.base_azimuth = 45
        self.last_mouse_pos = None

        self.points = None
        self.metadata = None

        self.setCameraPosition(
            distance=self.base_distance,
            elevation=self.base_elevation,
            azimuth=self.base_azimuth
        )

    def set_point_data(self, points, metadata):
        self.points = points
        self.metadata = metadata

    def move_forward_backward(self, amount):
        center = self.opts["center"]
        camera_pos = self.cameraPosition()

        forward = center - camera_pos
        length = forward.length()

        if length == 0:
            return

        forward = forward / length
        self.opts["center"] = center + forward * amount
        self.update()

    def rotate_camera_in_place(self, dx, dy):
        old_camera_pos = self.cameraPosition()

        self.opts["azimuth"] -= dx * ROTATE_SPEED
        self.opts["elevation"] += dy * ROTATE_SPEED
        self.opts["elevation"] = max(-89, min(89, self.opts["elevation"]))

        self.update()

        new_camera_pos = self.cameraPosition()
        correction = old_camera_pos - new_camera_pos
        self.opts["center"] = self.opts["center"] + correction

        self.update()

    def mousePressEvent(self, event):
        self.last_mouse_pos = event.pos()
        self.setFocus()

        if event.button() == Qt.RightButton:
            self.pick_point(event)

    def mouseMoveEvent(self, event):
        if self.last_mouse_pos is None:
            self.last_mouse_pos = event.pos()
            return

        dx = event.pos().x() - self.last_mouse_pos.x()
        dy = event.pos().y() - self.last_mouse_pos.y()

        if event.buttons() & Qt.LeftButton:
            self.rotate_camera_in_place(dx, dy)

        self.last_mouse_pos = event.pos()

    def mouseReleaseEvent(self, event):
        self.last_mouse_pos = None

    def project_points_to_screen(self):
        if self.points is None or len(self.points) == 0:
            return None

        region = (0, 0, self.width(), self.height())
        viewport = self.getViewport()

        projection = self.projectionMatrix(region, viewport)
        view = self.viewMatrix()
        mvp = projection * view

        width = self.width()
        height = self.height()

        screen_points = []

        for p in self.points:
            v = QVector4D(float(p[0]), float(p[1]), float(p[2]), 1.0)
            clip = mvp * v

            if clip.w() == 0:
                screen_points.append((np.nan, np.nan, False))
                continue

            ndc_x = clip.x() / clip.w()
            ndc_y = clip.y() / clip.w()
            ndc_z = clip.z() / clip.w()

            visible = (
                -1 <= ndc_x <= 1 and
                -1 <= ndc_y <= 1 and
                -1 <= ndc_z <= 1
            )

            sx = (ndc_x + 1.0) * 0.5 * width
            sy = (1.0 - ndc_y) * 0.5 * height

            screen_points.append((sx, sy, visible))

        return screen_points

    def pick_point(self, event):
        if self.points is None or self.metadata is None:
            return

        screen_points = self.project_points_to_screen()

        if screen_points is None:
            return

        mouse_x = event.pos().x()
        mouse_y = event.pos().y()

        best_index = None
        best_dist = float("inf")

        for i, (sx, sy, visible) in enumerate(screen_points):
            if not visible:
                continue

            dx = sx - mouse_x
            dy = sy - mouse_y
            dist = (dx * dx + dy * dy) ** 0.5

            if dist < best_dist:
                best_dist = dist
                best_index = i

        if best_index is None or best_dist > PICK_RADIUS_PIXELS:
            print("No point selected.")
            return

        info = self.metadata[best_index]

        text = (
            f"X: {info['X']}\n"
            f"Y: {info['Y']}\n"
            f"Z: {info['Z']}\n"
            f"K: {info['K']}\n"
            f"XYRatio: {info['XYRatio']}\n"
            f"Mirrored K: {info['MirroredK']}\n"
            f"|K|: {info['AbsK']}\n"
            f"|Z|: {info['AbsZ']}\n"
            f"|X| Slice: {info['AbsX']}\n"
            f"Branch: {info['Branch']}\n"
            f"PlotX: {info['PlotX']}\n"
            f"PlotY: {info['PlotY']}\n"
            f"PlotZ: {info['PlotZ']}"
        )

        print("\nSelected Point")
        print("--------------")
        print(text)

        QToolTip.showText(event.globalPos(), text, self)

    def keyPressEvent(self, event):
        step = MOVE_STEP

        if event.modifiers() & Qt.ShiftModifier:
            step *= FAST_MOVE_MULTIPLIER

        key = event.key()

        if key == Qt.Key_Up:
            self.move_forward_backward(step)

        elif key == Qt.Key_Down:
            self.move_forward_backward(-step)

        elif key == Qt.Key_W:
            self.opts["distance"] *= 0.9
            self.update()

        elif key == Qt.Key_S:
            self.opts["distance"] *= 1.1
            self.update()

        elif key == Qt.Key_R:
            self.opts["center"].setX(0.0)
            self.opts["center"].setY(0.0)
            self.opts["center"].setZ(0.0)

            self.setCameraPosition(
                distance=self.base_distance,
                elevation=self.base_elevation,
                azimuth=self.base_azimuth
            )

            self.update()


def safe_int(v):
    return int(str(v).strip())


def safe_float(v):
    return float(str(v).strip())


def load_rows():
    conn = sqlite3.connect(DB_NAME)
    cur = conn.cursor()

    cur.execute(f"""
        SELECT XYRatio, K, X, Y, Z
        FROM {TABLE_NAME}
        WHERE XYRatio IS NOT NULL
          AND K IS NOT NULL
          AND X IS NOT NULL
          AND Y IS NOT NULL
          AND Z IS NOT NULL
        ORDER BY ABS(X) ASC, Y ASC
        LIMIT ?
    """, (MAX_POINTS,))

    rows = []

    for xyratio, k, x, y, z in cur.fetchall():
        try:
            rows.append((
                safe_float(xyratio),
                safe_int(k),
                safe_int(x),
                safe_int(y),
                safe_int(z),
            ))
        except Exception:
            pass

    conn.close()
    print(f"Loaded rows: {len(rows):,}")
    return rows


def build_3d_points(rows):
    valid = []

    for xyratio, k, x, y, z in rows:
        abs_x = abs(x)

        if x > 0 and y < 0:
            mirrored_k = k
            branch = "(+,-,-)"

        elif x < 0 and y > 0:
            mirrored_k = -k
            branch = "(-,+,+)"

        else:
            continue

        valid.append((
            xyratio,
            mirrored_k,
            abs_x,
            x,
            y,
            z,
            k,
            abs(k),
            abs(z),
            branch
        ))

    if not valid:
        raise ValueError("No sign-aligned points found.")

    abs_ks_all = np.array([v[7] for v in valid], dtype=np.float64)
    max_abs_k = abs_ks_all.max()
    exclusion_cutoff = max_abs_k * EXCLUDE_ABOVE_MAX_K_PERCENT

    print(f"Maximum |K|: {max_abs_k}")
    print(f"Keeping only |K| <= {exclusion_cutoff}")
    print(f"Red highlight original K < {K_HIGHLIGHT_THRESHOLD}")

    valid = [v for v in valid if v[7] <= exclusion_cutoff]

    if not valid:
        raise ValueError("No points remain after K exclusion filter.")

    unique_abs_x = sorted(set(v[2] for v in valid))
    abs_x_to_slice = {abs_x: i for i, abs_x in enumerate(unique_abs_x)}

    ks = np.array([v[1] for v in valid], dtype=np.float64)
    abs_zs = np.array([v[8] for v in valid], dtype=np.float64)

    k_limit = np.percentile(np.abs(ks), 99) or 1.0

    zmin = abs_zs.min()
    zmax = abs_zs.max()
    zspan = zmax - zmin or 1.0

    # New: per-|X| XYRatio scaling info
    slice_ratio_stats = {}

    if PER_SLICE_XY_SCALING:
        print("Computing per-slice XYRatio scaling...")

        for abs_x in unique_abs_x:
            vals = [v[0] for v in valid if v[2] == abs_x]

            rmin = min(vals)
            rmax = max(vals)
            center = (rmin + rmax) * 0.5
            span = rmax - rmin

            if abs(span) < MIN_SLICE_RATIO_SPAN:
                span = MIN_SLICE_RATIO_SPAN

            slice_ratio_stats[abs_x] = (center, span)
    else:
        ratios = np.array([v[0] for v in valid], dtype=np.float64)
        ratio_min = ratios.min()
        ratio_max = ratios.max()
        ratio_span = ratio_max - ratio_min or 1.0
        ratio_center = (ratio_min + ratio_max) * 0.5

    positions = []
    colors = []
    metadata = []
    highlighted_count = 0

    for (
        xyratio,
        mirrored_k,
        abs_x,
        x,
        y,
        z,
        original_k,
        abs_k,
        abs_z,
        branch
    ) in valid:

        if PER_SLICE_XY_SCALING:
            ratio_center, ratio_span = slice_ratio_stats[abs_x]
            px = ((xyratio - ratio_center) / ratio_span) * XY_WIDTH
        else:
            px = ((xyratio - ratio_center) / ratio_span) * XY_WIDTH

        py = abs_x_to_slice[abs_x] * SLICE_SPACING

        clipped_k = np.clip(mirrored_k, -k_limit, k_limit)
        pz = (clipped_k / k_limit) * K_HEIGHT

        positions.append([px, py, pz])

        if original_k < K_HIGHLIGHT_THRESHOLD:
            highlighted_count += 1
            colors.append([1.0, 0.0, 0.0, 1.0])
        else:
            t = (abs_z - zmin) / zspan
            colors.append([t, 0.25, 1.0 - t, 0.75])

        metadata.append({
            "X": x,
            "Y": y,
            "Z": z,
            "K": original_k,
            "XYRatio": xyratio,
            "MirroredK": mirrored_k,
            "AbsK": abs_k,
            "AbsZ": abs_z,
            "AbsX": abs_x,
            "Branch": branch,
            "PlotX": px,
            "PlotY": py,
            "PlotZ": pz
        })

    print(f"Rendered points after K filter: {len(positions):,}")
    print(f"Unique |X| slices: {len(unique_abs_x):,}")
    print(f"Red highlighted K < {K_HIGHLIGHT_THRESHOLD}: {highlighted_count:,}")

    return (
        np.array(positions, dtype=np.float32),
        np.array(colors, dtype=np.float32),
        metadata
    )


def add_plane(view, corners, color):
    verts = np.array(corners, dtype=np.float32)

    faces = np.array([
        [0, 1, 2],
        [0, 2, 3]
    ], dtype=np.int32)

    mesh = gl.GLMeshItem(
        vertexes=verts,
        faces=faces,
        faceColors=np.array([color, color], dtype=np.float32),
        smooth=False,
        drawEdges=False,
        drawFaces=True
    )

    mesh.setGLOptions("translucent")
    view.addItem(mesh)


def add_line(view, p1, p2, color):
    pts = np.array([p1, p2], dtype=np.float32)

    line = gl.GLLinePlotItem(
        pos=pts,
        color=color,
        width=EDGE_WIDTH,
        antialias=True
    )

    view.addItem(line)


def add_reference_cube(view, points):
    xmin, ymin, zmin = points.min(axis=0)
    xmax, ymax, zmax = points.max(axis=0)

    pad_x = (xmax - xmin) * 0.03 or 1.0
    pad_y = (ymax - ymin) * 0.03 or 1.0
    pad_z = (zmax - zmin) * 0.03 or 1.0

    xmin -= pad_x
    xmax += pad_x
    ymin -= pad_y
    ymax += pad_y
    zmin -= pad_z
    zmax += pad_z

    c000 = [xmin, ymin, zmin]
    c100 = [xmax, ymin, zmin]
    c110 = [xmax, ymax, zmin]
    c010 = [xmin, ymax, zmin]

    c001 = [xmin, ymin, zmax]
    c101 = [xmax, ymin, zmax]
    c111 = [xmax, ymax, zmax]
    c011 = [xmin, ymax, zmax]

    add_plane(view, [c000, c100, c110, c010], [0.1, 0.1, 1.0, CUBE_ALPHA])
    add_plane(view, [c001, c101, c111, c011], [1.0, 0.1, 0.1, CUBE_ALPHA])
    add_plane(view, [c000, c100, c101, c001], [0.1, 1.0, 0.1, CUBE_ALPHA])
    add_plane(view, [c010, c110, c111, c011], [1.0, 1.0, 0.1, CUBE_ALPHA])
    add_plane(view, [c000, c010, c011, c001], [1.0, 0.1, 1.0, CUBE_ALPHA])
    add_plane(view, [c100, c110, c111, c101], [0.1, 1.0, 1.0, CUBE_ALPHA])

    edge_color = (1.0, 1.0, 1.0, EDGE_ALPHA)

    edges = [
        (c000, c100), (c100, c110), (c110, c010), (c010, c000),
        (c001, c101), (c101, c111), (c111, c011), (c011, c001),
        (c000, c001), (c100, c101), (c110, c111), (c010, c011),
    ]

    for p1, p2 in edges:
        add_line(view, p1, p2, edge_color)


def show_viewer(points, colors, metadata):
    app = QApplication.instance()

    if app is None:
        app = QApplication(sys.argv)

    view = MovableGLViewWidget()
    view.set_point_data(points, metadata)

    view.setWindowTitle(
        "3D Lattice: Per-Slice XYRatio Scaling × |X|-Slice Depth × Mirrored K"
    )

    view.resize(1600, 1000)
    view.setFocusPolicy(Qt.StrongFocus)

    if SHOW_REFERENCE_CUBE:
        add_reference_cube(view, points)

    scatter = gl.GLScatterPlotItem(
        pos=points,
        color=colors,
        size=POINT_SIZE,
        pxMode=True
    )

    view.addItem(scatter)
    view.show()
    view.setFocus()

    app.exec_()


def main():
    rows = load_rows()
    points, colors, metadata = build_3d_points(rows)
    show_viewer(points, colors, metadata)


if __name__ == "__main__":
    main()