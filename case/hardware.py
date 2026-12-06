"""Bought parts for the case renders (build123d, mm, KiCad STEP frame): the kit's slotted nylon pan-head screws and a
USB-C cable plug for the photo renders."""
from build123d import Box, Cylinder, Cone, Pos, Rot, Align, Axis, fillet


def screw_head(X, Y, z, up=True, slot_deg=0.0):
    """M3 nylon pan head, slotted: 5.5 mm across, 1.8 high, rounded top edge, slot 0.7 wide and 1 deep. Its
    underside at z, the head up (or down, for the screws under the bottom plate)."""
    h = Cylinder(2.75, 1.8, align=(Align.CENTER, Align.CENTER, Align.MIN))
    h = fillet(h.edges().group_by(Axis.Z)[-1], 0.7)
    h = h - Pos(0, 0, 1.8) * Rot(0, 0, slot_deg) * Box(6.0, 0.7, 2.0)
    if not up:
        h = Rot(180, 0, 0) * h
    return Pos(X, Y, z) * h


def _stadium_y(w, h, y0, y1):
    """bar with a stadium cross-section (w x h in XZ) from y0 to y1."""
    ln, yc = y1 - y0, (y0 + y1) / 2
    s = Pos(0, yc, 0) * Box(w - h, ln, h)
    for sx in (-1, 1):
        s += Pos(sx * (w - h) / 2, yc, 0) * Rot(90, 0, 0) * Cylinder(h / 2, ln)
    return s


PLUG_LEN = 1.0 + 16.0 + 9.0   # receptacle face -> end of the strain relief, where the cable starts
CABLE_R = 1.8


def usb_plug(X, y_edge, zc):
    """USB-C cable plug in the receptacle whose mouth is at y = y_edge (board back edge, plug pointing +Y), centre
    height zc: metal shell 8.25 x 2.4 (6.6 inside the socket), aluminium housing 11.5 x 6 x 16 a millimetre off the
    socket, rubber strain relief tapering to the cable. Returns {material: shape}."""
    shell = _stadium_y(8.25, 2.4, y_edge - 6.6, y_edge + 1.0)
    housing = Box(11.5, 16.0, 6.0)
    housing = fillet(housing.edges().filter_by(Axis.Y), 2.4)
    try:
        housing = fillet(housing.edges().group_by(Axis.Y)[0] + housing.edges().group_by(Axis.Y)[-1], 0.5)
    except Exception:
        pass
    housing = Pos(0, y_edge + 1.0 + 8.0, 0) * housing
    relief = Pos(0, y_edge + 17.0 + 4.5, 0) * Rot(-90, 0, 0) * Cone(2.7, CABLE_R + 0.05, 9.0)
    return {k: Pos(X, 0, zc) * v for k, v in (("usb_metal", shell), ("usb_housing", housing), ("usb_relief", relief))}
