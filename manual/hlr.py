"""Hidden-line line drawings of build123d shapes for the JULKLOCKA booklet.

Camera: orthographic. `view` is the direction from the model towards the eye; `up` is roughly up on the page.
Every drawing is returned in page millimetres (y down) together with the 2D transform, so 3D points can be
projected onto the page for arrows, labels and overlays (proj3).
"""
import math
from OCP.HLRBRep import HLRBRep_Algo, HLRBRep_HLRToShape, HLRBRep_PolyAlgo, HLRBRep_PolyHLRToShape
from OCP.HLRAlgo import HLRAlgo_Projector
from OCP.gp import gp_Ax2, gp_Pnt, gp_Dir
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.TopoDS import TopoDS_Shape
from build123d import Compound, Edge, Shape, Vector

INK = "#111"


def _norm(v):
    l = math.sqrt(sum(c * c for c in v))
    return tuple(c / l for c in v)


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _dot(a, b):
    return sum(x * y for x, y in zip(a, b))


class Camera:
    def __init__(self, view, up=(0, 0, 1)):
        self.z = _norm(view)
        x = _cross(up, self.z)
        self.x = _norm(x)
        self.y = _cross(self.z, self.x)

    def ax2(self):
        return gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(*self.z), gp_Dir(*self.x))

    def p2(self, p):
        p = tuple(p)
        return (_dot(p, self.x), _dot(p, self.y))

    def depth(self, p):
        return _dot(tuple(p), self.z)


def azel(az, el):
    """camera direction from azimuth (deg, 0 = from the front, + = from the right) and elevation (deg)."""
    a, e = math.radians(az), math.radians(el)
    return (math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))


def _edges_2d(shape, tol=0.05):
    out = []
    if shape is None or shape.IsNull():
        return out
    for e in Compound(shape).edges():
        try:
            L = e.length
        except Exception:
            continue
        if L < 1e-4:
            continue
        if e.geom_type.name == "LINE":
            n = 1
        else:
            n = max(2, min(400, int(L / tol / 6) + 2))
        pts = [e.position_at(i / n) for i in range(n + 1)]
        out.append([(p.X, p.Y) for p in pts])
    return out


def hlr(shapes, cam, poly=False, hidden=False, smooth=False):
    """visible edges as 2D polylines (camera coords, y up). Returns dict sharp/outline/smooth/hidden."""
    if isinstance(shapes, (list, tuple)):
        shape = Compound([s for s in shapes if s is not None])
    else:
        shape = shapes
    proj = HLRAlgo_Projector(cam.ax2())
    if poly:
        BRepMesh_IncrementalMesh(shape.wrapped, 0.05, False, 0.3, True)
        algo = HLRBRep_PolyAlgo()
        algo.Load(shape.wrapped)
        algo.Projector(proj)
        algo.Update()
        h = HLRBRep_PolyHLRToShape()
        h.Update(algo)
    else:
        algo = HLRBRep_Algo()
        algo.Add(shape.wrapped)
        algo.Projector(proj)
        algo.Update()
        algo.Hide()
        h = HLRBRep_HLRToShape(algo)
    res = {"sharp": _edges_2d(h.VCompound()), "outline": _edges_2d(h.OutLineVCompound())}
    if smooth:
        res["smooth"] = _edges_2d(h.Rg1LineVCompound())
    if hidden:
        res["hidden"] = _edges_2d(h.HCompound()) + _edges_2d(h.OutLineHCompound())
    return res


class Drawing:
    """a set of HLR line layers placed on the page: page = (x0 + s*u, y0 - s*v)."""

    def __init__(self, cam, layers, box=None, scale=None, anchor=None, at=None):
        self.cam, self.layers = cam, layers
        pts = [p for k in layers for pl in layers[k] for p in pl]
        self.umin = min(p[0] for p in pts); self.umax = max(p[0] for p in pts)
        self.vmin = min(p[1] for p in pts); self.vmax = max(p[1] for p in pts)
        if box:  # fit into (x, y, w, h), centred
            x, y, w, h = box
            s = scale or min(w / (self.umax - self.umin), h / (self.vmax - self.vmin))
            self.s = s
            self.x0 = x + (w - s * (self.umax - self.umin)) / 2 - s * self.umin
            self.y0 = y + (h - s * (self.vmax - self.vmin)) / 2 + s * self.vmax
        else:  # place 3D point `anchor` at page point `at`
            self.s = scale
            u, v = cam.p2(anchor)
            self.x0, self.y0 = at[0] - scale * u, at[1] + scale * v

    def P(self, p3):
        u, v = self.cam.p2(p3)
        return (self.x0 + self.s * u, self.y0 - self.s * v)

    def path(self, pl):
        return "M" + " L".join(f"{self.x0 + self.s * u:.2f},{self.y0 - self.s * v:.2f}" for u, v in pl)

    def svg(self, w_outline=0.42, w_sharp=0.28, w_smooth=0.14, color=INK, hidden=False):
        o = []
        st = {"outline": w_outline, "sharp": w_sharp, "smooth": w_smooth, "hidden": 0.18}
        for k in ("smooth", "hidden", "sharp", "outline"):
            if k not in self.layers or (k == "hidden" and not hidden):
                continue
            d = " ".join(self.path(pl) for pl in self.layers[k])
            extra = ' stroke-dasharray="0.8 0.6"' if k == "hidden" else ""
            c = "#999" if k == "smooth" else color
            o.append(f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{st[k]}" stroke-linecap="round" stroke-linejoin="round"{extra}/>')
        return "".join(o)

    def poly3(self, pts3, fill="none", stroke=INK, sw=0.3, extra=""):
        d = "M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in (self.P(p) for p in pts3)) + " Z"
        return f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round" {extra}/>'
