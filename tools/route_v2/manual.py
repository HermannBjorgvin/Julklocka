"""hand-placed escapes the maze router can't be trusted with (board-relative mm -> Konnect calls)"""
import json
B = "/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb"; X, Y = 84, 50
def tr(n, w, p, q, L="B.Cu"):
    return ["route_trace", {"board": B, "net_name": n, "layer": L, "width": w, "x1": round(X + p[0], 4), "y1": round(Y + p[1], 4),
                            "x2": round(X + q[0], 4), "y2": round(Y + q[1], 4)}]
def via(n, p):
    return ["add_via", {"board": B, "net_name": n, "x": round(X + p[0], 4), "y": round(Y + p[1], 4), "pad_size": 0.6, "drill": 0.3}]
calls = [
    # TPS61170: SW (pin 4) straight into L1's pad, which leaves CTRL (pin 5) a way out to a via between C8 and L1
    tr("/BOOST_SW", 0.3, (39.09, 10.15), (41.2, 10.15)),
    tr("/HV_EN", 0.2, (39.09, 10.8), (39.75, 10.8)), tr("/HV_EN", 0.2, (39.75, 10.8), (40.25, 11.3)), via("/HV_EN", (40.25, 11.85)),
    tr("/HV_EN", 0.2, (40.25, 11.3), (40.25, 11.85)),
]

# MAX6921 (U6): every signal pin gets a short stub to a via in the free space under the IC body, two staggered rows per side
U6X = {1: 138.78, 2: 139.43, 3: 140.07, 4: 140.72, 5: 141.38, 6: 142.03, 13: 146.57, 14: 147.22, 15: 147.22, 16: 146.57, 17: 145.93,
       18: 145.28, 20: 143.97, 22: 142.68, 23: 142.03, 24: 141.38, 25: 140.72, 26: 140.07, 27: 139.43, 28: 138.78}
U6N = {1: "/SEG_E", 2: "/SEG_D", 3: "/SEG_C", 4: "/SEG_B", 5: "/SEG_A", 6: "/VFD_DIN", 13: "/GRID3", 14: "/GRID8", 15: "/GRID7",
       16: "/GRID6", 17: "/GRID5", 18: "/GRID4", 20: "/VFD_BLANK", 22: "/VFD_CLK", 23: "/VFD_LOAD", 24: "/GRID2", 25: "/GRID1",
       26: "/SEG_DP", 27: "/SEG_G", 28: "/SEG_F"}
ROW = {1: 68.05, 3: 68.05, 5: 68.05, 13: 68.05, 2: 69.0, 4: 69.0, 6: 69.0, 14: 69.0,
       15: 70.95, 17: 70.95, 23: 70.95, 25: 70.95, 27: 70.95, 16: 70.0, 18: 70.0, 20: 70.0, 22: 70.0, 24: 70.0, 26: 70.0, 28: 70.0}
for k, x in U6X.items():
    py = 66.64 if k <= 14 else 72.36
    calls += [tr(U6N[k], 0.2, (x - X, py - Y), (x - X, ROW[k] - Y)), via(U6N[k], (x - X, ROW[k] - Y))]
calls += [tr("/GND", 0.3, (143.32 - X, 72.36 - Y), (143.32 - X, 70.95 - Y)), via("/GND", (143.32 - X, 70.95 - Y))]  # U6 ground pin
print(json.dumps(calls))
