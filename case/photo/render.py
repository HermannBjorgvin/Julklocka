"""Photoreal Cycles render of the IV-3A clock, lit by an HDRI. usage:
blender -b --python render.py -- OUT.png [--preview] [--view hero|low|side]"""
import math, os, sys
import bpy, mathutils

W = os.path.dirname(os.path.abspath(__file__))
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = argv[0] if argv else os.path.join(W, "hero.png")
PREVIEW = "--preview" in argv
VIEW = argv[argv.index("--view") + 1] if "--view" in argv else "hero"
BOARD = "--board" in argv
PLATES = argv[argv.index("--plates") + 1] if "--plates" in argv else "acrylic"   # acrylic | walnut
OBJ = argv[argv.index("--obj") + 1] if "--obj" in argv else "obj"
DESK = argv[argv.index("--desk") + 1] if "--desk" in argv else "wood"           # wood | light
EDGE = argv[argv.index("--edge") + 1] if "--edge" in argv else "laser"          # laser (charred) | raw (sawn)
ENV = argv[argv.index("--env") + 1] if "--env" in argv else "studio"            # studio | room (cosy room + oak table)
HROT = float(argv[argv.index("--hrot") + 1]) if "--hrot" in argv else None
RES = tuple(int(v) for v in argv[argv.index("--res") + 1].split("x")) if "--res" in argv else None
SAMPLES = int(argv[argv.index("--samples") + 1]) if "--samples" in argv else None
BORDER = [float(x) for x in argv[argv.index("--border") + 1].split(",")] if "--border" in argv else None   # x0,x1,y0,y1    # the bare assembled board on the desk, no case or tubes
CX, CY = 0.143, -0.073          # board centre (KiCad frame, m)
FLOOR = -0.0108                 # underside of the bottom screw heads

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene


def principled(name, base=(0.8, 0.8, 0.8), metal=0.0, rough=0.5, trans=0.0, ior=1.45, emit=None, strength=0.0, alpha=1.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*base, 1)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rough
    b.inputs["Transmission Weight"].default_value = trans
    b.inputs["IOR"].default_value = ior
    b.inputs["Alpha"].default_value = alpha
    if emit:
        b.inputs["Emission Color"].default_value = (*emit, 1)
        b.inputs["Emission Strength"].default_value = strength
    return m


MAT = {
    "glass": principled("glass", (1, 1, 1), rough=0.0, trans=1.0, ior=1.47),
    "getter": principled("getter", (0.13, 0.12, 0.11), metal=1.0, rough=0.18),
    "mesh": principled("mesh", (0.36, 0.35, 0.32), metal=0.8, rough=0.55),
    "mica": principled("mica", (0.85, 0.75, 0.55), rough=0.6, trans=0.25),
    "lit": principled("lit", (0.2, 1.0, 0.6), rough=0.4, emit=(0.18, 1.0, 0.62), strength=7.0),
    "unlit": principled("unlit", (0.80, 0.82, 0.76), rough=0.85),          # phosphor: pale white when not lit
    "panel": principled("panel", (0.32, 0.17, 0.09), metal=0.75, rough=0.4),  # dark coppery anode panel
    "lead": principled("lead", (0.85, 0.85, 0.83), metal=1.0, rough=0.25),
    "seal": principled("seal", (0.55, 0.18, 0.1), rough=0.3),
    "acrylic": principled("acrylic", (0.004, 0.004, 0.005), rough=0.035, ior=1.49),
    "nylon": principled("nylon", (0.018, 0.018, 0.02), rough=0.5),
    "mask": principled("mask", (0.006, 0.006, 0.007), rough=0.22),
    "enig": principled("enig", (0.95, 0.75, 0.38), metal=1.0, rough=0.22),
    "silk": principled("silk", (0.85, 0.85, 0.82), rough=0.7),
    "nickel": principled("nickel", (0.6, 0.6, 0.62), metal=1.0, rough=float(os.environ.get("NI_ROUGH", 0.07))),
    "fr4": principled("fr4", (0.50, 0.44, 0.29), rough=0.5),            # glass-fibre core: light, shows at the board edge
    "alu": principled("alu", (0.16, 0.16, 0.17), metal=1.0, rough=0.32),  # cable plug housing, gunmetal aluminium
    "rubber": principled("rubber", (0.02, 0.02, 0.022), rough=0.55),
}

def walnut(name, z0, u0, v0):
    """3 mm walnut ply: the sheet photo on the faces (grain along the plate), light 3-ply core with a dark walnut veneer
    on both faces at the cut edges. Object coordinates are mm (the OBJ import scales the object, not the mesh).
    z0: underside of this plate (mm); u0, v0: where on the 200 mm sheet it was cut."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    N = nt.nodes.new
    face = nt.nodes["Principled BSDF"]
    out = nt.nodes["Material Output"]
    tc, sep = N("ShaderNodeTexCoord"), N("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sep.inputs[0])

    def lin(src, mul, add):
        a = N("ShaderNodeMath"); a.operation = "MULTIPLY_ADD"
        nt.links.new(src, a.inputs[0]); a.inputs[1].default_value = mul; a.inputs[2].default_value = add
        return a.outputs[0]
    S = 195.0                                       # usable width of the sheet photo, mm
    uv = N("ShaderNodeCombineXYZ")
    nt.links.new(lin(sep.outputs["Y"], 1 / S, 96.0 / S + u0), uv.inputs[0])     # across the plate
    nt.links.new(lin(sep.outputs["X"], 1 / S, -84.0 / S + v0), uv.inputs[1])    # along the plate = along the grain
    img = N("ShaderNodeTexImage")
    img.image = bpy.data.images.load(os.path.join(W, "walnut.png"))
    img.interpolation, img.extension = "Cubic", "EXTEND"
    nt.links.new(uv.outputs[0], img.inputs["Vector"])
    nt.links.new(img.outputs["Color"], face.inputs["Base Color"])
    face.inputs["Roughness"].default_value = 0.5
    face.inputs["Coat Weight"].default_value = 0.12
    face.inputs["Coat Roughness"].default_value = 0.35
    bw, bump = N("ShaderNodeRGBToBW"), N("ShaderNodeBump")
    nt.links.new(img.outputs["Color"], bw.inputs[0])
    nt.links.new(bw.outputs[0], bump.inputs["Height"])
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = 0.15, 0.08
    nt.links.new(bump.outputs["Normal"], face.inputs["Normal"])

    # cut edge: plies by height in the sheet (0..1), grain streaks running along the edge
    edge = N("ShaderNodeBsdfPrincipled")
    edge.inputs["Roughness"].default_value = 0.75
    ramp = N("ShaderNodeValToRGB")
    cr = ramp.color_ramp
    cr.interpolation = "CONSTANT"
    if EDGE == "laser":   # laser-cut: the whole edge charred dark brown, the plies and glue lines only just showing
        VEN, GLUE, PLY, END = (0.035, 0.019, 0.011, 1), (0.022, 0.013, 0.008, 1), (0.085, 0.05, 0.027, 1), (0.068, 0.04, 0.022, 1)
        edge.inputs["Roughness"].default_value = 0.6
    else:                 # sawn: light 3-ply core, walnut veneer on both faces
        VEN, GLUE, PLY, END = (0.10, 0.055, 0.03, 1), (0.28, 0.17, 0.08, 1), (0.64, 0.44, 0.23, 1), (0.55, 0.36, 0.18, 1)
    stops = [(0.0, VEN), (0.085, GLUE), (0.1, PLY), (0.4, GLUE), (0.412, END), (0.6, GLUE), (0.612, PLY), (0.9, GLUE),
             (0.915, VEN)]
    cr.elements[0].position, cr.elements[0].color = stops[0][0], stops[0][1]
    cr.elements[1].position, cr.elements[1].color = stops[1][0], stops[1][1]
    for pos, col in stops[2:]:
        e = cr.elements.new(pos)
        e.color = col
    nt.links.new(lin(sep.outputs["Z"], 1 / 3.0, -z0 / 3.0), ramp.inputs["Fac"])
    mp = N("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (0.4, 0.4, 9.0)
    nt.links.new(tc.outputs["Object"], mp.inputs["Vector"])
    nz = N("ShaderNodeTexNoise")
    nz.inputs["Scale"].default_value, nz.inputs["Detail"].default_value = 1.0, 6.0
    nt.links.new(mp.outputs[0], nz.inputs["Vector"])
    rng = N("ShaderNodeMapRange")
    rng.inputs["To Min"].default_value, rng.inputs["To Max"].default_value = 0.82, 1.12
    nt.links.new(nz.outputs["Fac"], rng.inputs["Value"])
    mul = N("ShaderNodeMix"); mul.data_type = "RGBA"; mul.blend_type = "MULTIPLY"
    mul.inputs["Factor"].default_value = 1.0
    nt.links.new(ramp.outputs["Color"], mul.inputs["A"])
    nt.links.new(rng.outputs["Result"], mul.inputs["B"])
    nt.links.new(mul.outputs["Result"], edge.inputs["Base Color"])

    # faces vs edges by the normal
    geo, nsep, ab = N("ShaderNodeNewGeometry"), N("ShaderNodeSeparateXYZ"), N("ShaderNodeMath")
    ab.operation = "ABSOLUTE"
    gt = N("ShaderNodeMath"); gt.operation = "GREATER_THAN"; gt.inputs[1].default_value = 0.5
    nt.links.new(geo.outputs["Normal"], nsep.inputs[0])
    nt.links.new(nsep.outputs["Z"], ab.inputs[0])
    nt.links.new(ab.outputs[0], gt.inputs[0])
    mix = N("ShaderNodeMixShader")
    nt.links.new(gt.outputs[0], mix.inputs["Fac"])
    nt.links.new(edge.outputs[0], mix.inputs[1])
    nt.links.new(face.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs["Surface"])
    return m


def getter_fade(z0, z1):
    """the evaporated getter film thinning out below the mirror: clear glass at z0, full mirror at z1 (object mm),
    with a little unevenness so the edge isn't a ruled line."""
    m = bpy.data.materials.new("getter_fade")
    m.use_nodes = True
    nt = m.node_tree
    N = nt.nodes.new
    g = nt.nodes["Principled BSDF"]
    g.inputs["Base Color"].default_value = (0.13, 0.12, 0.11, 1)
    g.inputs["Metallic"].default_value, g.inputs["Roughness"].default_value = 1.0, 0.18
    tc, sep = N("ShaderNodeTexCoord"), N("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sep.inputs[0])
    nz = N("ShaderNodeTexNoise")
    nz.inputs["Scale"].default_value, nz.inputs["Detail"].default_value = 0.6, 3.0
    nt.links.new(tc.outputs["Object"], nz.inputs["Vector"])
    off = N("ShaderNodeMath"); off.operation = "MULTIPLY_ADD"
    nt.links.new(nz.outputs["Fac"], off.inputs[0]); off.inputs[1].default_value = 1.2; off.inputs[2].default_value = -0.6
    zz = N("ShaderNodeMath"); zz.operation = "ADD"
    nt.links.new(sep.outputs["Z"], zz.inputs[0]); nt.links.new(off.outputs[0], zz.inputs[1])
    rng = N("ShaderNodeMapRange"); rng.interpolation_type = "SMOOTHSTEP"
    rng.inputs["From Min"].default_value, rng.inputs["From Max"].default_value = z0, z1
    nt.links.new(zz.outputs[0], rng.inputs["Value"])
    tr, mix = N("ShaderNodeBsdfTransparent"), N("ShaderNodeMixShader")
    nt.links.new(rng.outputs["Result"], mix.inputs["Fac"])
    nt.links.new(tr.outputs[0], mix.inputs[1])
    nt.links.new(g.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], nt.nodes["Material Output"].inputs["Surface"])
    return m


def screen_grid(pitch=0.3, wire=0.045):
    """the VFD's screen grid: a fine square wire mesh (object mm, the grid lies in XZ), mostly see-through."""
    m = bpy.data.materials.new("grid")
    m.use_nodes = True
    nt = m.node_tree
    N = nt.nodes.new
    g = nt.nodes["Principled BSDF"]
    g.inputs["Base Color"].default_value = (0.2, 0.2, 0.2, 1)
    g.inputs["Metallic"].default_value, g.inputs["Roughness"].default_value = 1.0, 0.4
    tc, sep = N("ShaderNodeTexCoord"), N("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sep.inputs[0])
    wires = []
    for ax in ("X", "Z"):
        d = N("ShaderNodeMath"); d.operation = "DIVIDE"; d.inputs[1].default_value = pitch
        nt.links.new(sep.outputs[ax], d.inputs[0])
        f = N("ShaderNodeMath"); f.operation = "FRACT"
        nt.links.new(d.outputs[0], f.inputs[0])
        lt = N("ShaderNodeMath"); lt.operation = "LESS_THAN"; lt.inputs[1].default_value = wire / pitch
        nt.links.new(f.outputs[0], lt.inputs[0])
        wires.append(lt)
    mx = N("ShaderNodeMath"); mx.operation = "MAXIMUM"
    nt.links.new(wires[0].outputs[0], mx.inputs[0]); nt.links.new(wires[1].outputs[0], mx.inputs[1])
    tr, mix = N("ShaderNodeBsdfTransparent"), N("ShaderNodeMixShader")
    nt.links.new(mx.outputs[0], mix.inputs["Fac"])
    nt.links.new(tr.outputs[0], mix.inputs[1])
    nt.links.new(g.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], nt.nodes["Material Output"].inputs["Surface"])
    return m


def light_through(m):
    """caustics are off, so Cycles' glass would keep the room's light off everything inside the tube: let shadow and
    diffuse rays pass the glass straight through (camera and glossy rays still see real refraction)."""
    nt = m.node_tree
    N = nt.nodes.new
    out = nt.nodes["Material Output"]
    src = out.inputs["Surface"].links[0].from_socket
    lp, mx = N("ShaderNodeLightPath"), N("ShaderNodeMath")
    mx.operation = "MAXIMUM"
    nt.links.new(lp.outputs["Is Shadow Ray"], mx.inputs[0])
    nt.links.new(lp.outputs["Is Diffuse Ray"], mx.inputs[1])
    tr, mix = N("ShaderNodeBsdfTransparent"), N("ShaderNodeMixShader")
    nt.links.new(mx.outputs[0], mix.inputs["Fac"])
    nt.links.new(src, mix.inputs[1])
    nt.links.new(tr.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs["Surface"])


light_through(MAT["glass"])
MAT["grid"] = screen_grid()
MAT["getter_fade"] = getter_fade(24.8, 28.3)   # iv3a: GETTER_Z - GETTER_FADE .. GETTER_Z above the PCB underside

if PLATES == "walnut":
    MAT["plate_top"] = walnut("walnut_top", 7.51, 0.06, 0.05)
    MAT["plate_bot"] = walnut("walnut_bot", -9.0, 0.62, 0.30)
else:
    MAT["plate_top"] = MAT["plate_bot"] = MAT["acrylic"]

# ---- board (KiCad GLB, metres, KiCad frame) -------------------------------------------------------------------------
bpy.ops.import_scene.gltf(filepath=os.path.join(W, "board_full.glb"))


def brushed(m, aniso=0.6, bump=0.08):
    """break up the flat, mirror-uniform look of stamped/plated metal: anisotropic streaks plus a faint grain."""
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    b.inputs["Anisotropic"].default_value = aniso
    nz = nt.nodes.new("ShaderNodeTexNoise")
    nz.inputs["Scale"].default_value = 900.0
    nz.inputs["Detail"].default_value = 6.0
    bp = nt.nodes.new("ShaderNodeBump")
    bp.inputs["Strength"].default_value = bump
    bp.inputs["Distance"].default_value = 0.00002
    nt.links.new(nz.outputs["Fac"], bp.inputs["Height"])
    nt.links.new(bp.outputs["Normal"], b.inputs["Normal"])


brushed(MAT["nickel"], aniso=0.0, bump=0.03)


def near(c, ref, tol=0.02):
    return all(abs(x - y) < tol for x, y in zip(c, ref))


def classify(m):
    """KiCad's GLB gives every part a coloured, fully metallic material: board layers by their exact colours, then
    metal (tin, gold, steel) vs plastic/ceramic by colour."""
    b = m.node_tree.nodes.get("Principled BSDF")
    c = tuple(b.inputs["Base Color"].default_value[:3])
    for ref, key in (((0.7, 0.7, 0.72), "nickel"), ((0.08, 0.2, 0.14), "mask"), ((0.7, 0.61, 0.0), "enig"), ((0.5, 0.5, 0.5), "enig"),
                     ((1.0, 1.0, 1.0), "silk"), ((0.42, 0.45, 0.29), "fr4")):
        if near(c, ref):
            return key
    hi, lo = max(c), min(c)
    sat = (hi - lo) / hi if hi > 0 else 0
    gold = c[0] > 0.6 and c[1] > 0.4 and c[0] - c[2] > 0.3
    b.inputs["Metallic"].default_value = 1.0 if (0.4 < lo < 0.88 and sat < 0.25) or gold else 0.0   # white = plastic
    b.inputs["Roughness"].default_value = 0.3 if b.inputs["Metallic"].default_value else 0.45
    if b.inputs["Metallic"].default_value and not gold:
        brushed(m, aniso=0.4, bump=0.05)
    return None


for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    for slot in o.material_slots:
        if slot.material is not None and slot.material.name in bpy.data.materials:
            key = classify(slot.material)
            if key:
                slot.material = MAT[key]

# ---- case + tubes (OBJ, mm, same frame) -----------------------------------------------------------------------------
PARTS = {"top_plate": "plate_top", "bottom_plate": "plate_bot", "hardware": "nylon", "tubes_glass": "glass",
         "tubes_getter": "getter", "tubes_getter_fade": "getter_fade", "tubes_mesh": "mesh", "tubes_panel": "panel", "tubes_grid": "grid", "tubes_mica": "mica", "tubes_lit": "lit", "tubes_unlit": "unlit",
         "tubes_lead": "lead", "tubes_seal": "seal",
         "usb_metal": "nickel", "usb_housing": "alu", "usb_relief": "rubber"}
if BOARD:
    PARTS = {}
    FLOOR = -0.0014             # the board resting on its shell legs and button pegs
SMOOTH = {"usb_housing", "usb_relief", "tubes_glass", "tubes_getter", "tubes_getter_fade", "tubes_lead", "tubes_seal", "hardware"}
for name, mat in PARTS.items():
    bpy.ops.wm.obj_import(filepath=os.path.join(W, OBJ, name + ".obj"), global_scale=0.001, forward_axis="Y", up_axis="Z")
    o = bpy.context.selected_objects[0]
    o.name = name
    o.data.materials.clear()
    o.data.materials.append(MAT[mat])
    if name in SMOOTH:
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.remove_doubles(threshold=1e-7)
        bpy.ops.object.mode_set(mode="OBJECT")
        bpy.ops.object.shade_smooth()
        o.data.use_auto_smooth = True
        o.data.auto_smooth_angle = math.radians(35)

# ---- braided USB-C cable from the plug's strain relief (STEP X 139, Y -50 + 26, z 3.14 mm) back over the table ---
def braid_material():
    """two sets of strands crossing in a diamond weave around the cable (UV: u = mm along, v = 0..1 around)."""
    m = bpy.data.materials.new("braid")
    m.use_nodes = True
    nt = m.node_tree
    N = nt.nodes.new
    b = nt.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = 0.5
    b.inputs["Sheen Weight"].default_value = 0.7
    b.inputs["Sheen Roughness"].default_value = 0.35
    uvn, sep = N("ShaderNodeUVMap"), N("ShaderNodeSeparateXYZ")
    nt.links.new(uvn.outputs["UV"], sep.inputs[0])

    def op(o, a, b_=None, v=None):
        n = N("ShaderNodeMath"); n.operation = o
        nt.links.new(a, n.inputs[0]) if not isinstance(a, (int, float)) else n.inputs[0].__setattr__("default_value", a)
        if b_ is not None:
            nt.links.new(b_, n.inputs[1])
        elif v is not None:
            n.inputs[1].default_value = v
        return n.outputs[0]
    pitch, around = 1.6, 8.0
    ua = op("DIVIDE", sep.outputs["X"], v=pitch)
    va = op("MULTIPLY", sep.outputs["Y"], v=around)
    a, c = op("ADD", ua, va), op("SUBTRACT", ua, va)
    fa, fc = op("FRACT", a), op("FRACT", c)
    chk = op("MODULO", op("ADD", op("FLOOR", a), op("FLOOR", c)), v=2.0)
    sa, sc_ = op("SINE", op("MULTIPLY", fa, v=math.pi)), op("SINE", op("MULTIPLY", fc, v=math.pi))
    h = op("ADD", sc_, op("MULTIPLY", chk, op("SUBTRACT", sa, sc_)))
    shade = op("MULTIPLY_ADD", h, None, None)
    sh = nt.nodes[-1]; sh.inputs[1].default_value = 0.6; sh.inputs[2].default_value = 0.4
    col = N("ShaderNodeMix"); col.data_type = "RGBA"; col.blend_type = "MULTIPLY"
    col.inputs["Factor"].default_value = 1.0
    col.inputs["A"].default_value = (0.035, 0.035, 0.04, 1)
    nt.links.new(shade, col.inputs["B"])
    nt.links.new(col.outputs["Result"], b.inputs["Base Color"])
    bump = N("ShaderNodeBump")
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = 0.8, 0.0003
    nt.links.new(h, bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], b.inputs["Normal"])
    return m


def catmull(pts, n=24):
    out = []
    P = [pts[0] + (pts[0] - pts[1])] + pts + [pts[-1] + (pts[-1] - pts[-2])]
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for k in range(n):
            t = k / n
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(pts[-1])
    return out


def cable(pts, r=0.0018, ring=20):
    """tube mesh along a smooth path through pts (world m), parallel-transport frames, UV u = mm along, v around."""
    import bmesh
    path = catmull([mathutils.Vector(p) for p in pts])
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    rings, s, prev_n = [], 0.0, None
    for i, p in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        if prev_n is None:
            prev_n = t.cross(mathutils.Vector((0, 0, 1))).normalized()
        nrm = (prev_n - t * prev_n.dot(t)).normalized()
        prev_n = nrm
        bi = t.cross(nrm)
        if i:
            s += (p - path[i - 1]).length * 1000
        rings.append(([bm.verts.new(p + r * (math.cos(2 * math.pi * k / ring) * nrm + math.sin(2 * math.pi * k / ring) * bi))
                       for k in range(ring)], s))
    for (r0, s0), (r1, s1) in zip(rings, rings[1:]):
        for k in range(ring):
            k1 = (k + 1) % ring
            f = bm.faces.new((r0[k], r0[k1], r1[k1], r1[k]))
            for loop, (u, v) in zip(f.loops, ((s0, k / ring), (s0, (k + 1) / ring), (s1, (k + 1) / ring), (s1, k / ring))):
                loop[uv].uv = (u, v)
    me = bpy.data.meshes.new("cable")
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new("cable", me)
    sc.collection.objects.link(o)
    for poly in me.polygons:
        poly.use_smooth = True
    o.data.materials.append(braid_material())
    return o


if not BOARD:
    zc, zt = 0.00314, FLOOR + 0.0018
    x0, y0 = 0.139 - CX, -0.050 + 0.026 - CY       # end of the strain relief, before centring
    # out of the back, a lazy curve round behind the right-hand end, then forward and off the right of the frame
    cable([(x0, y0, zc), (x0, y0 + 0.012, zc - 0.002), (x0 + 0.004, y0 + 0.028, zt + 0.0015), (x0 + 0.025, y0 + 0.05, zt),
           (x0 + 0.07, y0 + 0.056, zt), (x0 + 0.108, y0 + 0.032, zt), (x0 + 0.122, y0 - 0.008, zt), (x0 + 0.135, y0 - 0.05, zt),
           (x0 + 0.175, y0 - 0.088, zt), (x0 + 0.30, y0 - 0.12, zt)])
    for o in bpy.context.scene.objects:   # built already centred; the shift below must skip it
        if o.name == "cable":
            o.location.x += CX
            o.location.y += CY

# centre the clock on the origin
for o in bpy.context.scene.objects:
    if o.parent is None:
        o.location.x -= CX
        o.location.y -= CY

# ---- desk -----------------------------------------------------------------------------------------------------------
bpy.ops.mesh.primitive_plane_add(size=3.0, location=(0, 0, FLOOR))
desk = bpy.context.active_object
wood = bpy.data.materials.new("wood")
wood.use_nodes = True
nt = wood.node_tree
bsdf = nt.nodes["Principled BSDF"]
tc = nt.nodes.new("ShaderNodeTexCoord")
mp = nt.nodes.new("ShaderNodeMapping")
mp.inputs["Scale"].default_value = (5.0, 150.0, 5.0)   # streaks run along X
wave = nt.nodes.new("ShaderNodeTexNoise")
wave.inputs["Scale"].default_value = 1.0
wave.inputs["Detail"].default_value = 9.0
wave.inputs["Roughness"].default_value = 0.62
wave.inputs["Distortion"].default_value = 0.4
ramp = nt.nodes.new("ShaderNodeValToRGB")
ramp.color_ramp.elements[0].color = (0.10, 0.05, 0.025, 1)
ramp.color_ramp.elements[1].color = (0.24, 0.13, 0.065, 1)
nt.links.new(tc.outputs["Object"], mp.inputs["Vector"])
nt.links.new(mp.outputs["Vector"], wave.inputs["Vector"])
nt.links.new(wave.outputs["Fac"], ramp.inputs["Fac"])
nt.links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
bsdf.inputs["Roughness"].default_value = 0.32
bsdf.inputs["Coat Weight"].default_value = 0.3
bsdf.inputs["Coat Roughness"].default_value = 0.12
if DESK == "light":   # pale linen-white desk top, so dark wood plates stand out
    ramp.color_ramp.elements[0].color = (0.56, 0.55, 0.52, 1)
    ramp.color_ramp.elements[1].color = (0.66, 0.65, 0.62, 1)
    mp.inputs["Scale"].default_value = (40.0, 40.0, 40.0)
    bsdf.inputs["Roughness"].default_value = 0.6
    bsdf.inputs["Coat Weight"].default_value = 0.0
desk.data.materials.append(wood)

if ENV == "room":
    # a real table instead of the endless plane: 1.4 x 0.8 m light oak, 30 mm thick, its back edge 0.2 m behind the
    # clock so the room shows beyond it; Poly Haven oak_veneer_01 (CC0, 1.83 m per tile), varnished
    bpy.data.objects.remove(desk)
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.1, -0.2, FLOOR - 0.015))
    desk = bpy.context.active_object
    desk.scale = (1.4, 0.8, 0.03)
    bpy.ops.object.transform_apply(scale=True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.cube_project(cube_size=1.83, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    bev = desk.modifiers.new("bevel", "BEVEL")
    bev.width, bev.segments = 0.002, 3
    oak = bpy.data.materials.new("oak")
    oak.use_nodes = True
    on = oak.node_tree
    ob = on.nodes["Principled BSDF"]

    def tex(name, cs):
        t = on.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(os.path.join(W, "tex", f"oak_veneer_01_{name}_4k.jpg"))
        t.image.colorspace_settings.name = cs
        return t
    on.links.new(tex("diff", "sRGB").outputs["Color"], ob.inputs["Base Color"])
    on.links.new(tex("rough", "Non-Color").outputs["Color"], ob.inputs["Roughness"])
    nm = on.nodes.new("ShaderNodeNormalMap")
    nm.inputs["Strength"].default_value = 0.6
    on.links.new(tex("nor_gl", "Non-Color").outputs["Color"], nm.inputs["Color"])
    on.links.new(nm.outputs["Normal"], ob.inputs["Normal"])
    ob.inputs["Coat Weight"].default_value = 0.3
    ob.inputs["Coat Roughness"].default_value = 0.08
    desk.data.materials.append(oak)
    # a soft, warm fill from the front left, so the front of the clock isn't lit by the room alone
    ld = bpy.data.lights.new("fill", "AREA")
    ld.shape, ld.size, ld.size_y = "RECTANGLE", 0.35, 0.25
    ld.energy, ld.color = float(os.environ.get("FILL_W", 0.8)), (1.0, 0.9, 0.78)
    fl = bpy.data.objects.new("fill", ld)
    sc.collection.objects.link(fl)
    fl.location = (-0.16, -0.38, 0.20)
    fl.rotation_euler = (mathutils.Vector((0, 0, 0.02)) - fl.location).to_track_quat("-Z", "Y").to_euler()

VIEWS_AZ = {"hero": -30, "low": -12, "side": -58, "bhero": -24, "bback": 148, "corner": -42}

# ---- world: HDRI ----------------------------------------------------------------------------------------------------
world = bpy.data.worlds.new("hdri")
sc.world = world
world.use_nodes = True
wn = world.node_tree
env = wn.nodes.new("ShaderNodeTexEnvironment")
env.image = bpy.data.images.load(os.path.join(W, "hdri", "christmas_photo_studio_01_4k.hdr" if ENV == "room" else "christmas_photo_studio_04.hdr"))
wmap = wn.nodes.new("ShaderNodeMapping")
if HROT is None and ENV == "room":
    # turn the room so the fireplace and tree (u ~0.58 in the panorama) sit behind the clock for this camera
    _az = math.radians(VIEWS_AZ.get(VIEW, -30))
    HROT = (0.5 - 0.58) * 360 - math.degrees(math.atan2(math.cos(_az), -math.sin(_az)))
wmap.inputs["Rotation"].default_value = (0, 0, math.radians(HROT if HROT is not None else 140))
wtc = wn.nodes.new("ShaderNodeTexCoord")
wn.links.new(wtc.outputs["Generated"], wmap.inputs["Vector"])
wn.links.new(wmap.outputs["Vector"], env.inputs["Vector"])
wn.links.new(env.outputs["Color"], wn.nodes["Background"].inputs["Color"])
wn.nodes["Background"].inputs["Strength"].default_value = 1.3 if ENV == "room" else 1.7

# ---- camera ---------------------------------------------------------------------------------------------------------
VIEWS = {"hero": (-30, 16, 0.31, 70, 0.016), "low": (-12, 6, 0.30, 70, 0.02), "side": (-58, 22, 0.30, 70, 0.016),
         "bhero": (-24, 34, 0.25, 70, 0.002), "bback": (148, 28, 0.23, 70, 0.002)}
VIEWS["digit"] = (-12, 6, 0.07, 70, 0.018, 16, -0.0195, -0.0133)    # one tube up close (look-dev)
VIEWS["corner"] = (-42, 12, 0.15, 70, 0.004, 16, -0.047, -0.016)   # close-up of the front-left corner: ply edge, standoff
az, el, dist, lens, tz = VIEWS[VIEW][:5]
fstop, tx, ty = (VIEWS[VIEW][5:] + (11.0, 0.0, 0.0)[len(VIEWS[VIEW]) - 5:]) if len(VIEWS[VIEW]) > 5 else (11.0, 0.0, 0.0)
a, e = math.radians(az), math.radians(el)
target = mathutils.Vector((tx, ty, tz))
cam_loc = target + dist * mathutils.Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))
cd = bpy.data.cameras.new("cam")
cd.lens = lens
cd.clip_start = 0.002
cd.dof.use_dof = True
cd.dof.focus_distance = (cam_loc - target).length
cd.dof.aperture_fstop = fstop
cam = bpy.data.objects.new("cam", cd)
sc.collection.objects.link(cam)
cam.location = cam_loc
cam.rotation_euler = (target - cam_loc).to_track_quat("-Z", "Y").to_euler()
sc.camera = cam

# ---- render settings ------------------------------------------------------------------------------------------------
sc.render.engine = "CYCLES"
sc.cycles.device = "CPU"
sc.cycles.samples = SAMPLES or (128 if PREVIEW else 512)
sc.cycles.use_denoising = False   # the Ubuntu build has no OpenImageDenoise
sc.cycles.use_adaptive_sampling = True
sc.cycles.adaptive_threshold = 0.006
sc.cycles.max_bounces = 16
sc.cycles.transmission_bounces = 16
sc.cycles.glossy_bounces = 8
sc.cycles.transparent_max_bounces = 16
sc.cycles.caustics_reflective = False
sc.cycles.caustics_refractive = False
sc.render.resolution_x, sc.render.resolution_y = RES or ((1280, 800) if PREVIEW else (1920, 1200))
sc.render.resolution_percentage = 100
sc.view_settings.view_transform = "AgX"
sc.view_settings.look = "AgX - Medium High Contrast"
sc.render.threads_mode = "FIXED"
sc.render.threads = 16

# a soft glow on the lit digits
sc.use_nodes = True
ct = sc.node_tree
rl, comp = ct.nodes["Render Layers"], ct.nodes["Composite"]
glare = ct.nodes.new("CompositorNodeGlare")
glare.glare_type = "FOG_GLOW"
glare.quality = "HIGH"
glare.threshold = 1.2
glare.size = 7
glare.mix = -0.55
ct.links.new(rl.outputs["Image"], glare.inputs["Image"])
ct.links.new(glare.outputs["Image"], comp.inputs["Image"])

if BORDER:
    sc.render.use_border, sc.render.use_crop_to_border = True, True
    sc.render.border_min_x, sc.render.border_max_x, sc.render.border_min_y, sc.render.border_max_y = BORDER
sc.render.filepath = OUT
bpy.ops.render.render(write_still=True)
print("WROTE", OUT)
