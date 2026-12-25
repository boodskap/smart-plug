"""Smart plug board, 5 V side only, for the shared indoor case with a 56 mm bay. x and y are the case's own."""
from boardkit import Board, run
b = Board("smart_plug", "Smart plug control board (5 V only)",
          outline=[(-32, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (-18.2, 41.7), (-18.2, 51.0), (-5.8, 51.0), (-5.8, 41.7),
                   (32.4, 41.7), (32.4, 70.7), (-5.0, 70.7), (-5.0, 79.8), (-32, 79.8)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2)],
          texts=[("A1+", -30.5, 74.6, {"rot": 90})],
          notes=["Pins as in smart_plug.ino: D0 current clamp, D6 relay coil (HIGH = on), D7 button.", "The relay's 5 V comes from the USB charger only, never from the battery."])
b.core(xiao=(4.5, 57.0), wio=(23.1, 57.0), rot=0, d0="CLAMP_AD", d6="COIL_ON", d7="BUTTON")
b.battery(plug=(-29.2, 48.0), fet=(19.6, 64.2), res=(24.4, 64.2))
b.radio_caps(c10u=(19.6, 60.4), c100n=(24.4, 60.4))
B = "Relay coil, 5 V from the charger only"
b.res("R2", "1k", {1: "+5V", 2: "GND"}, (24.4, 56.6), 0, block=B)
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_1206_3216Metric", "0.2A", {1: "+5V", 2: "COIL+"}, (-27.4, 60.6), 0, "Resettable fuse, 0.2 A hold, 6 V or more, 1206", "Resettable fuse, 0.2 A hold, 1206", B)
b.add("D1", "Diode:1N4007", "Diode_SMD:D_SMA", "1N4007", {1: "COIL+", 2: "COIL-"}, (-27.4, 57.0), 0, "S1M or M7", "Diode 1 A, SMA (1N4007 type), takes the coil's kick", B)
b.add("Q2", "Transistor_BJT:BC817", "Package_TO_SOT_SMD:SOT-23", "BC817", {1: "COIL_B", 2: "GND", 3: "COIL-"}, (-22.6, 53.0), 0, "BC817-40", "NPN transistor 0.5 A, SOT-23, pins 1 B, 2 E, 3 C", B)
b.res("R3", "1k", {1: "COIL_ON", 2: "COIL_B"}, (-13.4, 53.2), 0, block=B)
b.res("R4", "10k", {1: "COIL_B", 2: "GND"}, (-18.0, 53.2), 90, block=B)
b.add("J2", "Connector:Screw_Terminal_01x02", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-2-3.5-H_1x02_P3.50mm_Horizontal", "RELAY", {1: "COIL-", 2: "COIL+"}, (-23.6, 74.3), 180,
      "Phoenix Contact PT 1,5/2-3,5-H", "Screw terminal, 2 poles, 3.5 mm", B, {1: "A2-"})
B = "Button and light on the lid"
b.jst("J4", "XH", 4, "LID", {1: "BUTTON", 2: "GND", 3: "LED+", 4: "COIL-"}, (-29.0, 66.6), 0, {1: "B", 2: "G", 3: "L+", 4: "L-"}, B)
b.res("R5", "1k", {1: "COIL+", 2: "LED+"}, (-28.8, 53.2), 0, block=B)
B = "Current clamp SCT-013-005, load resistor inside"
b.jst("J3", "XH", 3, "CLAMP", {1: "CLAMP_IN", 2: None, 3: "MIDDLE"}, (-14.6, 74.4), 0, {1: "C", 3: "C"}, B)
b.res("R6", "120k", {1: "+3V3", 2: "MIDDLE"}, (-8.4, 66.6), 0, block=B)
b.res("R7", "100k", {1: "MIDDLE", 2: "GND"}, (-13.6, 66.6), 180, block=B)
b.cap("C3", "10uF", {1: "MIDDLE", 2: "GND"}, (-13.6, 63.4), 180, "0805", "X5R 10 V", B)
b.res("R8", "1k", {1: "CLAMP_IN", 2: "CLAMP_AD"}, (-8.4, 63.4), 0, block=B)
b.cap("C4", "100nF", {1: "CLAMP_AD", 2: "GND"}, (-8.4, 60.2), 180, block=B)
b.res("R9", "1M", {1: "CLAMP_AD", 2: "GND"}, (-8.4, 57.0), 180, block=B)
run(b)
