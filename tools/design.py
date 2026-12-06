"""Single source of truth for the IV-3A clock schematic: parts, fields and nets.
gen_calls() turns it into Konnect MCP calls (placement, fields, net labels)."""
import json

SCH = "/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_sch"
R0603 = "Resistor_SMD:R_0603_1608Metric"
C0603 = "Capacitor_SMD:C_0603_1608Metric"
C0805 = "Capacitor_SMD:C_0805_2012Metric"
C1206 = "Capacitor_SMD:C_1206_3216Metric"
C1210 = "Capacitor_SMD:C_1210_3225Metric"
R0805 = "Resistor_SMD:R_0805_2012Metric"

def R(v, mpn, fp=R0603, mfr="UNI-ROYAL"): return ("Device:R", v, fp, mpn, mfr)
def C(v, mpn, fp=C0603, mfr="Samsung"): return ("Device:C", v, fp, mpn, mfr)

# ref: (lib_id, value, footprint, MPN, manufacturer)
PARTS = {
 # USB-C input
 "J1": ("Connector:USB_C_Receptacle_USB2.0_16P", "USB-C", "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12", "TYPE-C-31-M-12", "Korean Hroparts"),
 "R1": R("5.1k", "0603WAF5101T5E"), "R2": R("5.1k", "0603WAF5101T5E"),
 "D10": ("Device:D_TVS", "SMF5.0A", "Diode_SMD:D_SOD-123F", "SMF5.0A", "Littelfuse"),  # unidirectional 5 V clamp after F1, so a bad charger blows the fuse, not the diode
 "C23": C("100nF", "CL10B104KB8NNNC"),  # USBLC6 VBUS pin
 "F1": ("Device:Polyfuse", "1.1A", "Fuse:Fuse_1206_3216Metric", "1206L110THYR", "Littelfuse"),
 "U1": ("Power_Protection:USBLC6-2SC6", "USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", "STMicroelectronics"),
 # 3.3 V
 "U2": ("Regulator_Linear:AP2112K-3.3", "AP2112K-3.3", "Package_TO_SOT_SMD:SOT-23-5", "AP2112K-3.3TRG1", "Diodes Incorporated"),
 "C1": C("10uF", "CL21A106KAYNNNE", C0805), "C2": C("10uF", "CL21A106KAYNNNE", C0805),
 # ESP32-C3
 "U3": ("RF_Module:ESP32-C3-WROOM-02", "ESP32-C3-WROOM-02-N4", "RF_Module:ESP32-C3-WROOM-02", "ESP32-C3-WROOM-02-N4", "Espressif"),
 "C3": C("10uF", "CL21A106KAYNNNE", C0805), "C4": C("100nF", "CL10B104KB8NNNC"),
 "R3": R("10k", "0603WAF1002T5E"), "C5": C("1uF", "CL10A105KB8NNNC"),
 "SW1": ("Switch:SW_Push", "BOOT", "Button_Switch_SMD:SW_SPST_PTS810", "PTS810SJM250SMTRLFS", "C&K"),
 "SW2": ("Switch:SW_Push", "RESET", "Button_Switch_SMD:SW_SPST_PTS810", "PTS810SJM250SMTRLFS", "C&K"),
 "R4": R("10k", "0603WAF1002T5E"), "R5": R("10k", "0603WAF1002T5E"), "R6": R("10k", "0603WAF1002T5E"),
 "SW3": ("iv3-clock:SW_Push_MP", "SET", "Button_Switch_SMD:SW_Push_1P1T-MP_NO_Horizontal_Alps_SKRTLAE010", "SKRTLAE010", "Alps Alpine"),
 "SW4": ("iv3-clock:SW_Push_MP", "UP", "Button_Switch_SMD:SW_Push_1P1T-MP_NO_Horizontal_Alps_SKRTLAE010", "SKRTLAE010", "Alps Alpine"),
 "SW5": ("iv3-clock:SW_Push_MP", "DOWN", "Button_Switch_SMD:SW_Push_1P1T-MP_NO_Horizontal_Alps_SKRTLAE010", "SKRTLAE010", "Alps Alpine"),
 "R7": R("10k", "0603WAF1002T5E"), "R8": R("10k", "0603WAF1002T5E"),
 # RTC
 "U4": ("iv3-clock:RX8130CE", "RX8130CE", "iv3-clock:Epson_RX8130CE_3.2x2.5mm", "RX8130CE B6", "Epson"),  # stocked RTC (RV-3028-C7 had none); Epson code X1B0003110001xx
 "C6": C("100nF", "CL10B104KB8NNNC"), "C7": C("100nF", "CL10B104KB8NNNC"),
 "R9": R("1k", "0603WAF1001T5E"),  # VBAT series resistor (Epson: 1k max for a primary cell)
 # R10 (from +5V, ahead of D13) + C29 set the VDD ramp (Epson table 11): power-on tR1 0.1-10 ms/V at +VDET11 or the
 # power-on reset may not run, and every replug after a switch to the cell needs tR2 >= 1 ms/V. tau 8.2 ms: fastest
 # 1.7 ms/V nominal, 1.25 ms/V at the corner (5.5 V, R -1 %, C -20 %), 7.8 ms/V at +VDET11 with 4.4 V in. From +3V3 no
 # single RC meets both at the corners (VDD would settle only ~0.3 V above +VDET11). VDD 4.6-5.45 V (max 5.5: USB-C caps
 # VBUS at 5.5 V), above VIO = 3.3 V, which Epson allows (10.5: VDD/VIO free).
 "R10": R("8.2k", "0603WAF8201T5E"),
 "C28": C("1uF", "CL10A105KB8NNNC"),  # RX8130 VOUT smoothing (datasheet: 1.0 uF)
 # RX8130 VDD through a Schottky with its own hold-up cap (our addition to Epson's EX4 hookup: separate VIO/VDD, primary
 # cell): VDD must fall slower than 1 ms/V at power-off (tF) or the RTC may lose the time; behind D13 it decays only at
 # the RTC's ~1.5 uA (~1.5 V/s).
 "D13": ("Device:D_Schottky", "BAT54WS", "Diode_SMD:D_SOD-323", "BAT54WS-7-F", "Diodes Incorporated"),
 "C29": C("1uF", "CL10A105KB8NNNC"),
 "R11": R("4.7k", "0603WAF4701T5E"), "R12": R("4.7k", "0603WAF4701T5E"),
 # CR2032 retaining clip (+); the cell's negative face sits on the round ENIG pad (pad 2) under the clip
 "BT1": ("Device:Battery_Cell", "CR2032", "iv3-clock:BatteryClip_MYOUNG_MY-2032-16_CR2032", "MY-2032-16", "MYOUNG"),
 # tube supply, up to 70 V: TPS61170 boost to HV_MID (~Vout/3) plus a two-stage charge pump (tripler) on the switch
 # node, so the switch only ever sees ~24 V plus ringing (40 V max) while the tubes get the 50-70 V pulsed drive the
 # IV-3A datasheet asks for. R14 sets a 70.3 V ceiling; the firmware lowers it with PWM on CTRL (HV_EN, GPIO8: the
 # reference is 1.229 V x duty), default 60 V. 60 V at 1/8 duty looks like ~22 V static (Noritake: L ~ V^2.5 x duty).
 "U5": ("iv3-clock:TPS61170", "TPS61170", "Package_SON:WSON-6-1EP_2x2mm_P0.65mm_EP1x1.6mm", "TPS61170DRVR", "Texas Instruments"),
 "C8": C("4.7uF 25V", "CL21A475KAQNNNE", C0805),
 "L1": ("Device:L", "10uH", "Inductor_SMD:L_Bourns-SRN4018", "SRN4018-100M", "Bourns"),
 "D1": ("Diode:PMEG6010CEH", "PMEG6010CEH", "Diode_SMD:D_SOD-123F", "PMEG6010CEH,115", "Nexperia"),  # 60 V, 1 A
 # C35 sits on D1's cathode with its GND 1.5 mm from U5 pin 3: the switch loop U5.4-D1-C35-U5.3 is ~4.4 x 2.4 mm
 # (~5-7 nH). C9 is the HV_MID bulk; 1 uF (not more) so the soft start never runs out of current at the end of the ramp
 "C35": C("100nF 100V", "CL10B104KC8NNNC"),
 "C9": C("1uF 100V", "CL31B105KCHNNNE", C1206),
 # pump stage 1: C25 from SW, D11 HV_MID -> HV_PUMP -> HV_X2 (~2 x HV_MID, C26). Stage 2: C34 from SW, D14
 # HV_X2 -> HV_PUMP2 -> +HV (~3 x HV_MID). Each BAV99 diode sees ~24 V reverse (70-100 V by maker)
 "C25": C("1uF 100V", "CL31B105KCHNNNE", C1206),
 "D11": ("Diode:BAS40-04", "BAV99", "Package_TO_SOT_SMD:SOT-23", "BAV99,215", "Nexperia"),  # same pinout as BAS40-04: 1 = A1, 3 = K1/A2, 2 = K2
 "C26": C("100nF 100V", "CL10B104KC8NNNC"),
 "C34": C("100nF 100V", "CL10B104KC8NNNC"),
 "D14": ("Diode:BAS40-04", "BAV99", "Package_TO_SOT_SMD:SOT-23", "BAV99,215", "Nexperia"),
 "R14": R("562k", "ERJ-8ENF5623V", "Resistor_SMD:R_1206_3216Metric", "Panasonic"), "R15": R("10k", "0603WAF1002T5E"),  # 1.229 V x (1 + 562k/10k) = 70.3 V at 100 % duty
 # compensation 22k/47n (zero 154 Hz, crossover ~15-30 kHz). Was 47k/22n, tuned in ngspice with an error amp that had
 # only 10 pF on COMP; the datasheet's 500 kHz crossover with 5 pF means ~100 pF effective, which with 47k puts a pole
 # at ~34 kHz, on top of the pump's. Hand estimate: 47k/22n +75 to -11 deg, 22k/47n +83 to +30 deg margin
 "R16": R("22k", "0603WAF2202T5E"), "C10": C("47nF", "CL10B473KB8NNNC"),
 # over-voltage clamps (TPS61170 has no OVP): D15 + D16 (39 + 43 V, 2 %) from +HV, and D12 (30 V) from HV_MID, into
 # R40 and FB. If R14 opens, +HV stops at 82-85 V (HV5812 VPP: 80 V, abs max 90 V); if a pump stage fails, HV_MID
 # stops at 29-33.4 V. In clamp R15 and R40 both carry 1.229 V / 10k = 123 uA. Idle they draw nothing
 "D12": ("Device:D_Zener", "30V", "Diode_SMD:D_SOD-123F", "BZT52H-C30,115", "Nexperia"),
 "D15": ("Device:D_Zener", "39V", "Diode_SMD:D_SOD-123F", "BZT52B39 RHG", "Taiwan Semiconductor"),  # Nexperia BZT52H-B39 had no stock
 "D16": ("Device:D_Zener", "43V", "Diode_SMD:D_SOD-123F", "BZT52H-B43,115", "Nexperia"),
 "R40": R("1k", "0603WAF1001T5E"),  # 1k (not 10k): keeps the clamp drop small, see above
 # VFD driver: HV5812 (20 outputs, 80 V) with 5 V logic. Its inputs need 3.5 V for a high, so the ESP32's four
 # 3.3 V lines go through 74AHCT1G125 buffers on +5 V (TTL thresholds, 2.0 V high). VPP comes up after VDD (boost
 # soft start) and BLANKING is held high through R17 + U8 until the firmware takes over.
 "U6": ("iv3-clock:HV5812", "HV5812", "Package_SO:SOIC-28W_7.5x17.9mm_P1.27mm", "HV5812WG-G", "Microchip Technology"),
 "C11": C("100nF 100V", "CL10B104KC8NNNC"), "C12": C("100nF", "CL10B104KB8NNNC"),  # C11 on VPP, C12 on VDD (+5 V)
 "C22": C("470nF 100V", "CL31B474KCHWPNE", C1206),  # +HV bulk. 470 nF: 1 uF lags the soft start (1.44 A burst), 100 nF parts limit-cycle
 "R17": R("4.7k", "0603WAF4701T5E"),  # BLANK pull-up on the 3.3 V side: outputs stay off while the ESP32 resets
 "U8": ("74xGxx:74AHCT1G125", "74AHCT1G125", "Package_TO_SOT_SMD:SOT-23-5", "SN74AHCT1G125DBVR", "Texas Instruments"),  # BLANKING
 "U9": ("74xGxx:74AHCT1G125", "74AHCT1G125", "Package_TO_SOT_SMD:SOT-23-5", "SN74AHCT1G125DBVR", "Texas Instruments"),  # CLOCK
 "U10": ("74xGxx:74AHCT1G125", "74AHCT1G125", "Package_TO_SOT_SMD:SOT-23-5", "SN74AHCT1G125DBVR", "Texas Instruments"),  # DATA IN
 "U11": ("74xGxx:74AHCT1G125", "74AHCT1G125", "Package_TO_SOT_SMD:SOT-23-5", "SN74AHCT1G125DBVR", "Texas Instruments"),  # STROBE
 "C30": C("100nF", "CL10B104KB8NNNC"), "C31": C("100nF", "CL10B104KB8NNNC"),
 "C32": C("100nF", "CL10B104KB8NNNC"), "C33": C("100nF", "CL10B104KB8NNNC"),
 # filaments (per-tube resistors below)
 "Q1": ("Transistor_FET:AO3400A", "AO3400A", "Package_TO_SOT_SMD:SOT-23", "AO3400A", "Alpha & Omega"),
 "R26": R("100R", "0603WAF1000T5E"), "R27": R("100k", "0603WAF1003T5E"),
}
# Tubes N1..N8 left to right as seen from the front. Each filament has its own pair of resistors: FILR[i] from +5 V to lead 7,
# FILB[i] from lead 8 to the common switched return. Measured filaments: 36-43 ohm hot (20-24 mA at 0.85 V), so
# 5 V / (0 + ~40 + 200) = ~21 mA, 0.76-0.88 V per tube whatever the number of tubes fitted; lead 8 sits ~4.15 V above
# ground, which is the grid cut-off bias (off grids are pulled to ~0 V). FILR is a 0R link so all the drop is below the
# filament: that maximises the bias on a 5 V-only board (Futaba: ~2 V cut-off at 28 V anodes, scales to ~4 V at 58 V).
# FILB dissipates up to ~0.1 W, so it is a 0.5 W anti-surge 0805.
NT = 8
FILR = [18, 19, 20, 21, 22, 23, 24, 25]
FILB = [31, 32, 33, 34, 35, 36, 37, 38]
for i in range(NT):
    PARTS[f"N{i+1}"] = ("iv3-clock:IV-3A", "IV-3A", "iv3-clock:IV-3A_MillMax5359_Ring10mm", "- (tube soldered directly, no socket)", "-")  # tube leads solder straight into the 11 plated holes (0.7 mm; the footprint name is left over from the Mill-Max socket version); hole 12 (short lead, index wire, no connection) is a bare NPTH; tube not supplied by PCBWay
    PARTS[f"R{FILR[i]}"] = R("0R", "0805W8F0000T5E", R0805)
    PARTS[f"R{FILB[i]}"] = R("200R", "ERJ-P06F2000V", R0805, "Panasonic")
# RGB LEDs: one top-emitting SK6812-EC20 (2.0 x 2.0 mm) inside each tube ring, shining up into the tube base. The
# chain starts at the right-hand tube, next to the ESP32 (D2 under N8 ... D9 under N1), fed from IO20 through a 5 V
# buffer (U7).
# Pins (datasheet): 1 VDD, 2 DOUT, 3 GND, 4 DIN.
LED_TUBES = [8, 7, 6, 5, 4, 3, 2, 1]  # tube above LED D{2+k}
for k in range(NT):
    PARTS[f"D{2+k}"] = ("iv3-clock:SK6812-EC20", "SK6812-EC20", "iv3-clock:LED_SK6812-EC20_2.0x2.0mm", "SK6812-EC20-001", "OPSCO Optoelectronics")
    PARTS[f"C{14+k}"] = C("100nF", "CL05B104KO5NNNC", "Capacitor_SMD:C_0402_1005Metric")  # 0402 so it fits inside the tube ring with the LED
PARTS["U7"] = ("74xGxx:74AHCT1G125", "74AHCT1G125", "Package_TO_SOT_SMD:SOT-23-5", "SN74AHCT1G125DBVR", "Texas Instruments")
PARTS["C13"] = C("100nF", "CL10B104KB8NNNC")
PARTS["R30"] = R("33R", "0603WAF330JT5E")
PARTS["R39"] = R("4.7k", "0603WAF4701T5E")  # holds the LED data line low while the ESP32 resets (4.7k: its internal pull-up on IO20 is untoleranced)
PARTS["C24"] = C("10uF", "CL21A106KAYNNNE", C0805)  # bulk for the LED chain
for i in range(4):
    PARTS[f"H{i+1}"] = ("Mechanical:MountingHole", "M3", "MountingHole:MountingHole_3.2mm_M3", "", "")
for i in range(3):  # top side, for the pick-and-place camera; not in BOM / pick and place
    PARTS[f"FID{i+1}"] = ("Mechanical:Fiducial", "Fiducial", "Fiducial:Fiducial_1mm_Mask2mm", "", "")
for i in range(6):
    PARTS[f"#FLG0{i+1}"] = ("power:PWR_FLAG", "PWR_FLAG", "", "", "")
DNP = {f"N{i}" for i in range(1, 9)}  # N1-N8: no sockets; the tubes are hand-soldered into the board by Hermann, not by PCBWay

SEG = {"SEG_A": "2", "SEG_B": "1", "SEG_C": "10", "SEG_D": "6", "SEG_E": "5", "SEG_F": "4", "SEG_G": "3", "SEG_DP": "11"}
NETS = {
 "VBUS": [("J1","A4"),("J1","A9"),("J1","B4"),("J1","B9"),("F1","1"),("#FLG01","1")],
 "+5V": [("F1","2"),("R10","1"),("U1","5"),("U2","1"),("U2","3"),("C1","1"),("U5","6"),("C8","1"),("L1","1"),("#FLG02","1")]
        + [(f"R{FILR[i]}","1") for i in range(NT)] + [("U7","5"),("C13","1"),("C23","1"),("C24","1"),("D10","1")]
        + [(f"D{2+k}","1") for k in range(NT)] + [(f"C{14+k}","1") for k in range(NT)]
        + [("U6","28"),("C12","1")] + [(f"U{8+k}","5") for k in range(4)] + [(f"C{30+k}","1") for k in range(4)],
 "GND": [("J1","A1"),("J1","A12"),("J1","B1"),("J1","B12"),("J1","SH"),("R1","2"),("R2","2"),("U1","2"),("U2","2"),("C1","2"),("C2","2"),
         ("U3","9"),("U3","19"),("C3","2"),("C4","2"),("C5","2"),("SW1","2"),("SW2","2"),("SW3","2"),("SW4","2"),("SW5","2"),
         ("U4","7"),("C6","2"),("C7","2"),("C28","2"),("C29","2"),("BT1","2"),("U5","3"),("U5","7"),("C8","2"),("C9","2"),("C35","2"),("C26","2"),("R15","2"),("C10","2"),("R39","1"),
         ("U6","14"),("C11","2"),("C12","2"),("Q1","2"),("R27","2"),("#FLG03","1"),
         ("D10","2"),("C23","2"),("C22","2"),("C24","2"),("SW3","MP"),("SW4","MP"),("SW5","MP"),
         ("U7","1"),("U7","3"),("C13","2")] + [(f"D{2+k}","3") for k in range(NT)] + [(f"C{14+k}","2") for k in range(NT)]
        + [(f"U{8+k}",p) for k in range(4) for p in ("1","3")] + [(f"C{30+k}","2") for k in range(4)],
 "CC1": [("J1","A5"),("R1","1")], "CC2": [("J1","B5"),("R2","1")],
 "USB_DP": [("J1","A6"),("J1","B6"),("U1","1"),("U1","6"),("U3","14")],
 "USB_DN": [("J1","A7"),("J1","B7"),("U1","3"),("U1","4"),("U3","13")],
 "+3V3": [("U2","5"),("C2","1"),("U3","1"),("C3","1"),("C4","1"),("R3","1"),("R4","1"),("R5","1"),("R6","1"),("R7","1"),("R8","1"),
          ("U4","1"),("C6","1"),("R11","1"),("R12","1"),("R17","1")],  # driven by U2 VOUT, no flag needed
 "ESP_EN": [("U3","2"),("R3","2"),("C5","1"),("SW2","1")],
 "BOOT": [("U3","8"),("R4","2"),("SW1","1")],
 "HV_EN": [("U3","7"),("R5","2"),("U5","5")],  # IO8 strap: R5 keeps it high at reset
 "BTN_DOWN": [("U3","16"),("R6","2"),("SW5","1")],  # IO2 strap: R6 keeps it high unless DOWN is held at reset
 "BTN_SET": [("U3","18"),("R7","2"),("SW3","1")],
 "BTN_UP": [("U3","17"),("R8","2"),("SW4","1")],
 "I2C_SDA": [("U3","10"),("R11","2"),("U4","3")],
 "I2C_SCL": [("U3","15"),("R12","2"),("U4","2")],
  "LED_DATA_3V3": [("U3","11"),("U7","2"),("R39","2")],
 "LED_DATA_5V": [("U7","4"),("R30","1")],
 "LED_DIN": [("R30","2"),("D2","4")],
 "VBAT": [("BT1","1"),("R9","1")],
 "RTC_VBACKUP": [("R9","2"),("U4","10"),("C7","1"),("#FLG04","1")],  # fed from the coin cell
 "RTC_VOUT": [("U4","9"),("C28","1")],
 "RTC_VDD_A": [("R10","2"),("D13","2")],
 "RTC_VDD": [("U4","8"),("D13","1"),("C29","1"),("#FLG06","1")],
 # ESP32 (3.3 V) -> 74AHCT1G125 (A = 2, Y = 4) -> HV5812 (5 V). With the module on the top side its IO4-IO7 column
 # faces the driver, so the four VFD lines use IO4-IO7; I2C moved to IO3/IO10 on the far column, next to the RTC.
 "VFD_DIN": [("U3","3"),("U10","2")],   # IO4..IO7 top to bottom = buffer column U10, U11, U9, U8 top to bottom
 "VFD_LOAD": [("U3","4"),("U11","2")],
 "VFD_CLK": [("U3","5"),("U9","2")],
 "VFD_BLANK": [("U3","6"),("R17","2"),("U8","2")],
 "VFD_BLANK_5V": [("U8","4"),("U6","13")],
 "VFD_CLK_5V": [("U9","4"),("U6","15")],
 "VFD_DIN_5V": [("U10","4"),("U6","27")],
 "VFD_STROBE_5V": [("U11","4"),("U6","16")],
 "FIL_EN": [("U3","12"),("R26","1"),("R27","1")],
 "FIL_GATE": [("R26","2"),("Q1","1")],
 "BOOST_SW": [("L1","2"),("U5","4"),("D1","2"),("C25","1"),("C34","1")],
 "HV_MID": [("D1","1"),("C9","1"),("C35","1"),("D11","1"),("D12","1")],
 "HV_PUMP": [("C25","2"),("D11","3")],
 "HV_X2": [("D11","2"),("D14","1"),("C26","1")],
 "HV_PUMP2": [("C34","2"),("D14","3")],
 "HV_ZC": [("D15","2"),("D16","1")],
 "+HV": [("D14","2"),("D15","1"),("R14","1"),("U6","1"),("C11","1"),("C22","1"),("#FLG05","1")],
 "BOOST_FB": [("R14","2"),("R15","1"),("U5","1"),("R40","2")],
 "HV_CLAMP": [("D12","2"),("D16","2"),("R40","1")],
 "BOOST_COMP": [("U5","2"),("R16","1")],
 "BOOST_COMP_RC": [("R16","2"),("C10","1")],
 "FIL_LOW": [(f"R{FILB[i]}","2") for i in range(NT)] + [("Q1","3")],
}
# HV5812 HVOUTk pin numbers (SOW-28): HVOUT1-10 = pins 26-17, HVOUT11-20 = pins 12-3
OUTPIN = {k: str(27 - k) if k <= 10 else str(23 - k) for k in range(1, 21)}
# U6 lies along the tube row with pin 1 (VPP) at the left, next to the boost: the row facing the tubes is pins 1-14
# (HVOUT20..11 left to right), the row behind is pins 28-15 (HVOUT1..10 left to right). Grids N1..N8 take HVOUT19..12
# (front row, in tube order); segments a..g, dp take HVOUT2..9 (rear row). HVOUT1, 10, 11 and 20 are unused.
SEG_OUT = [2, 3, 4, 5, 6, 7, 8, 9]
GRID_OUT = [19, 18, 17, 16, 15, 14, 13, 12]  # N1..N8
for k, (net, tpin) in enumerate(SEG.items()):
    NETS[net] = [("U6", OUTPIN[SEG_OUT[k]])] + [(f"N{i+1}", tpin) for i in range(NT)]
for i in range(NT):
    NETS[f"GRID{i+1}"] = [("U6", OUTPIN[GRID_OUT[i]]), (f"N{i+1}", "9")]
    NETS[f"FIL{i+1}"] = [(f"R{FILR[i]}", "2"), (f"N{i+1}", "7")]
    NETS[f"FILB{i+1}"] = [(f"N{i+1}", "8"), (f"R{FILB[i]}", "1")]
for k in range(NT - 1):
    NETS[f"LED_CHAIN{k+1}"] = [(f"D{2+k}","2"), (f"D{3+k}","4")]
NOCONNECT = [("J1","A8"),("J1","B8"),(f"D{1+NT}","2"),("U2","4"),("U4","4"),("U4","5"),("U4","6"),("U6","2")] + [("U6", OUTPIN[k]) for k in range(1, 21) if k not in GRID_OUT + SEG_OUT]

# schematic placement (mm, A3 sheet), grouped by function
POS = {}
def row(refs, x0, y, dx=12.7):
    for i, r in enumerate(refs): POS[r] = (x0 + i * dx, y)
POS["J1"] = (40, 70); row(["R1","R2","F1","U1"], 30, 120, 15.24); POS["U1"] = (85, 120)
POS["U2"] = (40, 160); row(["C1","C2"], 30, 185)
POS["U3"] = (150, 75); row(["C3","C4","R3","C5","R4","R5","R6","R7","R8"], 110, 130)
row(["SW1","SW2","SW3","SW4","SW5"], 110, 155, 15.24)
POS["U4"] = (150, 200); row(["C6","C7","R9","C28","R11","R12","BT1"], 110, 235)
POS["U5"] = (60, 230); row(["C8","L1","D1","C9","R14","R15","R16","C10"], 30, 265)
POS["U6"] = (265, 95); row(["C11","C12","R17"], 235, 150)
for k in range(4): POS[f"U{8+k}"] = (200.66, 40.64 + 30.48 * k); POS[f"C{30+k}"] = (223.52, 40.64 + 30.48 * k)
for i in range(NT):
    POS[f"N{i+1}"] = (340 + (i % 2) * 45, 50 + (i // 2) * 45)
    POS[f"R{FILR[i]}"] = (250 + i * 10.16, 190) if i < 6 else (250 + (i - 6) * 10.16, 205)
row(["Q1","R26","R27"], 250, 240, 15.24)
for i in range(NT):
    POS[f"R{FILB[i]}"] = (250 + i * 10.16, 215) if i < 6 else (250 + (i - 4) * 10.16, 205)
POS["C25"] = (30 + 8 * 12.7, 265); POS["D11"] = (30 + 9 * 12.7, 265); POS["C26"] = (30 + 10 * 12.7, 265)
POS["D12"] = (30 + 11 * 12.7, 265); POS["R40"] = (30 + 12 * 12.7, 265); POS["D10"] = (30, 95); POS["C23"] = (100, 120)
POS["C35"] = (68.58, 298.45); POS["C34"] = (132.08, 298.45); POS["D14"] = (144.78, 298.45); POS["D15"] = (170.18, 298.45); POS["D16"] = (190.5, 298.45)
POS["C22"] = (285, 150); POS["R39"] = (186, 200); POS["C24"] = (230, 200)
row(["H1","H2","H3"], 330, 260); row(["FID1","FID2","FID3"], 330, 245); POS["H4"] = (368.3, 267.97)
POS["D13"] = (124.46, 215.9); POS["R10"] = (140.97, 215.9); POS["C29"] = (152.4, 215.9); POS["U7"] = (210, 200); POS["C13"] = (205, 225); POS["R30"] = (220, 225)
row([f"D{2+k}" for k in range(NT)], 205.74, 255.27, 25.4)
row([f"C{14+k}" for k in range(NT)], 205.74, 280.67, 25.4)
row([f"#FLG0{i+1}" for i in range(6)], 380, 225)

def gen_calls():
    comps = []
    for ref, (lib, val, fp, mpn, mfr) in PARTS.items():
        x, y = POS[ref]
        comps.append({"lib_id": lib, "reference": ref, "value": val, "x": x, "y": y})
    calls = [["load_toolset", {"name": ["sch_batch", "sch_components", "sch_wiring"]}],
             ["set_schematic_page", {"schematic": SCH, "size": "A2"}],
             ["batch_place_components", {"schematic": SCH, "components": comps}]]
    upd = []
    for ref, (lib, val, fp, mpn, mfr) in PARTS.items():
        if ref.startswith("#"): continue
        e = {"reference": ref, "footprint": fp}
        if mpn: e["fields"] = {"MPN": mpn, "Manufacturer": mfr}
        upd.append(e)
    calls.append(["batch_edit_schematic_components", {"schematic": SCH, "edits": upd}])
    for net, pins in NETS.items():
        calls.append(["batch_connect_to_net", {"schematic": SCH, "net_name": net,
                      "pins": [{"reference": r, "pin_number": p} for r, p in pins]}])
    return calls

if __name__ == "__main__":
    # sanity: every pin used once
    seen = {}
    for n, ps in NETS.items():
        for p in ps:
            assert p not in seen, (p, n, seen.get(p)); seen[p] = n
    print(json.dumps(gen_calls()))
