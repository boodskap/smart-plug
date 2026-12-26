# Smart Plug

A socket that you switch on and off over LoRa radio, from your home receiver's web page or by a button, and that estimates how much power the load takes. A ready-made relay module in its own closed enclosure does the switching. The printed unit beside it only sends 5 V to that relay and reads a clamp around an insulated wire. You can print and build the unit yourself, but **an electrician has to do the mains side.**

| Closed | Battery pack tipped out |
|---|---|
| ![The closed unit: a red button, a green light and the words 5 V ONLY, NO MAINS INSIDE](docs/images/closed.png) | ![The turning bar set aside and the battery pack tipped out of the case](docs/images/pack_out.png) |

The printed unit is 85 × 101 × 24 mm, and 30 mm at the bar that holds the battery pack in. Its three cables are not drawn here.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!CAUTION]
> **This is an uncertified proof of concept that controls 230 V. Mains voltage can kill.** Nobody has tested it for electrical safety.
>
> - **No mains wire ever goes into the printed case.** Mains stays in bought, rated, closed enclosures.
> - **A licensed electrician does all the mains work,** and checks the whole installation before it is used. **Interns don't work on the mains side.** Neither do students or anyone else without that licence, not even to have a look.
> - **"Off" does not mean safe to touch.** Relay contacts can stick. Pull the load's plug before you work on it.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

## What may be plugged in

At most **2 A (460 W)**. Start with one plain lamp. The relay is rated for 6 A continuously, but only for a short surge of 10 A, and LED lamps and electronic power supplies take a big surge when they start. So our own cautious limit is 50 W of LED lamps together. We have not tested it.

**Never plug in:**

- heaters, irons, geysers, kettles, cookers or anything else that gets hot
- medical equipment, or anything a person's health depends on
- anything that can hurt somebody or do damage when it **starts** unattended: tools, pumps, compressors, machines with a motor
- anything that does harm when it **stops**: fridges, aquarium equipment, alarms, routers you rely on
- a power strip, because then somebody can plug in one of these

Write **"MAX 2 A. NO HEATERS. SWITCHES BY ITSELF"** on the socket. A child or a visitor does not read this page.

## What it does

- **Takes orders from the [LoRa Receiver](https://github.com/boodskap/lora-receiver)'s web page,** without Wi-Fi or internet at the plug. The receiver can pass its readings on to [Boodskap](https://boodskap.io), an IoT platform.
- **Asks for orders once a minute.** An order therefore takes up to about a minute. The button works at once.
- **Estimates power and energy** without any connection to the mains. See [How good the power estimate is](#how-good-the-power-estimate-is).
- **Starts switched off,** after every restart, every power cut and every pulled charger. It stays off until somebody gives a new order.
- **Refuses old orders.** If you ordered "on" while the power was out, the load does not come on by surprise when the power returns.
- **Switches off by itself** when more than about 2.3 A flows for two seconds, after 12 hours or the time you set, and, if it was switched on by radio, when the home receiver has not answered for 15 minutes.
- **Reports a power cut,** because a battery keeps the radio going.
- **Works with a LoRaWAN gateway** instead of the home receiver, but then orders take longer.

## How it fits together

![Cutaway of the control unit and its phone charger on a wall, beside the breaker's box, the relay's enclosure and the socket, all drawn open](docs/images/cutaway.png)

![Exploded view of the control unit with every larger part named, and the relay module and the clamp beside it](docs/images/exploded.png)

The enclosures are drawn open only to show what is in them. Opening them is an electrician's job, and their lids stay closed in use. The pictures are drawn from the 3D model. Small details on the bought parts are simplified, and the bought enclosures are only outlines. The turning bar is left out of the first picture. The antenna, the wires inside the unit, the spring contacts and the screws are not drawn.

### What happens when something fails

| What happens | What the design does |
|---|---|
| Power cut, or the charger is pulled | The relay's coil only gets 5 V from the charger, never from the battery. It lets go |
| The chip restarts or is being programmed | A resistor holds the transistor off |
| The program hangs | The part that drives the coil also feeds a watchdog. If it stops, the chip restarts after two minutes, with the load off |
| The receiver or the radio fails | Off after 15 minutes if it was switched on by radio, and at the latest after `max_run_min` |
| Too much current | Off, and `alarm` is reported until somebody switches it on again or presses the button |
| The clamp's lead or its circuit breaks, or the D0 pin was not cut | Off, because it could not see an overload any more. `alarm` and `sensor_fault` are reported |
| Somebody presses the button while an order is on its way | The button wins |
| **The relay's contacts stick** | **It can't switch off.** It reports `sensor_fault` if it still feels current, but it does not notice loads under about 9 W. That is what the breaker and the plug are for |
| **The clamp is not closed around the wire** | **It is not noticed.** It looks like a socket with nothing plugged in |
| The transistor fails and stays on | Not noticed until current flows. Only the charger, the breaker or the plug can switch off |

The unit switches off at 2.3 A only to spare the relay. **The breaker is what protects the wires,** and it has to work without any help from the unit.

## Parts and cost

About **₹7,400** before delivery and without the electrician, if you have a spare phone charger and cable. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

### The control unit, about ₹2,450

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Push button PBS-110, normally open, 7 mm thread ([FlyRobo](https://www.flyrobo.in/pbs-110-push-button-switch-press-through-green)) | 29 |
| Transistor BC337 ([DNA Tech](https://www.dnatechindia.com/bc-337-npn-transistor.html)) | 5 |
| Diode 1N4007, and a resettable fuse with 200 mA hold current | 15 (est.) |
| Resistors: four of 1 kΩ, one each of 10, 100 and 120 kΩ and 1 MΩ. Capacitors: 100 nF ceramic, 10 µF. A green 3 mm LED | 30 (est.) |
| Perforated board, 28 × 34 mm, and two 2-way 3.5 mm screw terminals | 50 (est.) |
| Screws: 5 M2.5 × 8 mm pan head, 4 M2.5 × 8 mm countersunk, 1 M3 × 16 mm pan head. For the wall: 2 of 4 mm behind the pack and 2 countersunk of 3.5 mm beside the electronics, with plugs | 50 (est.) |
| About 87 g of PETG filament | 100 (est.) |
| Two-core round cable with an outer sheath, 2 × 0.5 mm², 300/500 V, up to 2 m, about 6 mm thick, for the relay | 60 (est.) |
| Wire, heat-shrink tube, foam and mounting tape, small cable ties, epoxy | 100 (est.) |
| USB phone charger with a BIS mark, 5 V and at least 1 A, and a USB-C cable with a straight plug | have one, or 250 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

### The mains side, about ₹4,950, chosen and fitted by the electrician

| Part | About ₹ |
|---|---|
| Relay module **Phoenix Contact PLC-RSC- 5DC/21**, article [1119897](https://www.phoenixcontact.com/en-us/products/relay-module-plc-rsc-5dc21-1119897), with a 5 V DC coil ([Indmall](https://www.indmall.in/?p=174612) lists it without a price) | 1,800 (est., sold for about US$18 abroad) |
| Current clamp **SCT-013-005**, 5 A / 1 V, with its load resistor inside ([Probots](https://probots.co.in/sct-013-005-non-invasive-ac-current-sensor-5a-voltage-output.html)) | 489 |
| Closed polycarbonate enclosure with a DIN rail and a lid that needs a tool, with room for the relay and the clamp. **The relay is listed as 80 mm high and 94 mm deep, so an ordinary shallow breaker box is not deep enough** | 1,200 (est.) |
| Two-pole breaker, 4 A, C curve, for example Chint NB1-63H ([Moglix](https://www.moglix.com/chint-nb1-63h-4a-10ka-c-curve-double-pole-mcb-179832/mp/msnq94pddpgek0)) | 859 |
| Small breaker box with its own door | 200 (est.) |
| Socket outlet, 6 A, shuttered, ISI mark, with its surface box | 150 (est.) |
| Cable glands, terminals, ferrules, and mains cable of the right size | 250 (est.) |

The circuit must already be behind a **30 mA earth-leakage switch** (RCCB). If it isn't, add one first.

**Why this relay?** The coil is on the side that people touch, and 230 V is on the other. According to its listings, this module has reinforced insulation between the two. For the cheap blue relay boards we could not find such a statement, so **do not replace it with one of them.** A different module has to have a 5 V DC coil under 100 mA and state "safe isolation" or "reinforced insulation". We took the figures from shops and search results, so check the current data sheet before you buy.

**Buy the right clamp.** The SCT-013-**000** has no resistor inside, and its open lead can reach a dangerous voltage. Do not use it here.

## Printing

> [!TIP]
> Measure the spring contacts, the boards, the cell and all three cables before you print. If yours differ, change `contact_l`, `contact_w`, `coil_d`, `clamp_d` and `usb_d` in [`case.part.txt`](hardware/source/case.part.txt), and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

PETG or ASA, 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. PLA is not a good choice, because the charger gets warm and the pack's latch bends often.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl` | 1 | 6 | 50 % |
| `lid.stl` | 1 | 4 | 30 % |
| `cable_bar.stl` | 1 | 4 | 100 % |
| `pack_shell.stl` | 1 | 4 | 30 % |
| `pack_cover.stl` | 1 | 4 | 60 % |
| `pack_lock.stl`, the turning bar | 1 | 4 | 60 % |

[`smart_plug_plate.3mf`](hardware/smart_plug_plate.3mf) holds all six together, set to PETG, and [`smart_plug.step`](hardware/smart_plug.step) is for changing them in a CAD program. The pack is the same as in our other indoor sensors. **Do not print anything for the mains side.** Printing the parts is a good job for interns.

**Use only this set, from 25 December 2026, 17:50 UTC (23:20 in India) or later.** In older sets the pack's cover could not be screwed on properly, and the case was weaker. The new lid has its button on the right and the turning bar left of the middle, as in the pictures above. Parts from an old and a new set do not fit together.

### Will it hold?

We simulated the printed parts in PETG at 40 °C, with a target of 2. The number says how many times the load a part would carry before it gives way.

| Load | Weakest part | Times |
|---|---|---|
| 5 kg pull at the lid | case | 4.1 |
| 2 kg pull at the pack, bar closed | bar / case at the bar | 4.2 / 2.6 |
| 2 kg pull at the pack, bar open | case at the latch / case at the tabs | 3.2 / 2.3 |

These are estimates for one part each, not tests of a printed one. A poor print could break at about the load in the table. The pull on the lid and its screws, a hard pull on a cable, drops, wear and hotter places were not simulated.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

### Our side, 5 V

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Phone charger's cable | XIAO's own USB-C socket |
| 1 kΩ | Between the XIAO's 5V and GND. It drains an idle charger, so that a power cut is noticed quickly |
| XIAO 5V | 200 mA resettable fuse, and from there to the relay lead's A1 wire |
| Relay lead's A2 wire | BC337 collector |
| BC337 emitter | GND |
| D6 | 1 kΩ, and from there to the BC337's base |
| 10 kΩ | Between base and GND. **It keeps the relay off while the chip starts. Never leave it out** |
| 1N4007 | Between the A1 and A2 wires, stripe on the A1 (+) side |
| 1 kΩ and the LED, in a row | Between the A1 and A2 wires, the LED's long leg toward A1 |
| Button | D7 and GND |
| 120 kΩ, and 100 kΩ | From 3V3 to a middle point, and from that point to GND |
| 10 µF capacitor | From the middle point (+) to GND (−) |
| Clamp's lead, plug cut off | One core to the middle point, the other through 1 kΩ to D0, either way round |
| 100 nF capacitor, and 1 MΩ | Each between D0 and GND. The 1 MΩ makes a broken clamp lead show up as a fault |

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you plug the two boards together.** The radio board has a 10 kΩ resistor from D0 to 3V3 and a small button from D0 to GND, and they would spoil the clamp's signal.
>
> 1. D0 is the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it can't enter the radio board. If the pin strip isn't soldered yet, pull that one pin out of it instead.
> 2. Solder the wire for D0 to the XIAO itself.
> 3. Plug the boards together, with no battery, no USB and nothing else on D0. A meter **must not show about 10 kΩ between D0 and 3V3.** If it does, the pin still touches.

The radio board uses D1 to D5 and D8 to D10, so leave those free. The BAT pads are under the XIAO: solder that lead before the radio board covers them. The usual BC337 has its legs in the order collector, base, emitter, seen with the flat side toward you and the legs down. Check your maker's sheet. Some clamps have a jack with three contacts: find the two that show a resistance on a meter.

### The mains side, for the electrician

| From | To |
|---|---|
| Supply L and N, behind a 30 mA RCCB | Two-pole breaker, 4 A, in its own box |
| Breaker L out | Relay terminal 11 |
| Relay terminal 14 | Socket L. Terminal 12 stays free |
| Breaker N out | Socket N |
| Earth | Straight to the socket, never switched |
| Clamp | Closed around the **insulated** L wire between terminal 14 and the socket, and around no other wire |
| Relay lead | A1 (+) and A2 (−) |

- **Keep both 5 V leads apart from every mains wire,** with their own glands. The relay lead keeps its outer sheath right up to its terminals. The clamp's lead is thin and not made to touch mains wires: give it its own insulating sleeve and tie it down. A loose mains wire must not be able to reach either of them.
- **Clamp insulated wire only.** Never strip a wire for it.
- Fix the closed enclosures to the wall by themselves. The printed unit goes beside them, not on them or in them.
- **The phone charger gets a socket of its own,** not the one that is switched.
- After a short circuit at the load, have the relay checked or replaced. Its contacts may have welded.
- Local rules come first. Do the insulation, earth, polarity and RCCB tests that they require.

## Circuit board

The pictures of the board are [at the top of this page](#smart-plug).

This board replaces the driver board and the wires on our 5 V side. The radio boards are the same bought ones, and the program does not change. **There is no mains voltage on it, and none may ever be brought to it.** The mains side stays as described above.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/smart_plug_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

In [`hardware/pcb`](hardware/pcb): the KiCad 9 project, and in [`fabrication`](hardware/pcb/fabrication) the files to order it, the [schematic](hardware/pcb/fabrication/smart_plug_schematic.pdf), an [assembly drawing](hardware/pcb/fabrication/smart_plug_assembly_drawing.pdf) and the parts list.

The parts list has everything on the board. You also need the matching plugs with wires (JST PH 2-pin, JST XH 3-pin and 4-pin) and three M2 × 5 mm screws.

**Before you order,** measure your radio kit. The height of the LoRa board's sockets (8.5 mm), the thickness of both boards (1.2 mm) and the length of the pin tips are our estimates.

**To order:** upload `smart_plug_gerbers.zip`. Two layers, 1.6 mm thick, lead-free finish. The board maker can also fit the small parts, with the parts list and the placement file.

**To solder it:**

1. The small flat parts first, if the maker has not fitted them. The stripe of the diode D1 points to the board's edge, as printed.
2. A short stiff wire on each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, + to +, and its USB socket at the end marked USB. See that the wires touch nothing else, solder the pins and then the wires, and cut them short. **Here the D0 pin stays whole,** because this board does not join it to the radio board.
3. The radio board, face down on two rows of 7 pins, with its button at the end marked BUTTON. The wrong way round puts the supply on the wrong pins. Then the plugs and the screw terminal. Cut everything under the board to 2 mm or less, and fit the antenna.
4. With nothing connected, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB first, without the battery, and load the program. Check the battery lead's polarity with a meter. Unplug USB, and only then plug the battery in.

| On the board | What goes there |
|---|---|
| BATTERY, 2-pin JST PH | Lead from the spring contacts in the case, + to + |
| RELAY, screw terminal | Relay lead: A1+ and A2− |
| CLAMP, 3-pin JST XH | The clamp's two cores on the outer pins, either way round. The middle pin stays empty |
| LID, 4-pin JST XH | B and G: the button. L+ and L−: the light, with its long leg on L+. Its resistor is on the board |

The plugs differ, so none fits in the wrong place. Leads bought ready-made often have + and − swapped, so go by the marks and not by the colours. A transistor protects the electronics if the battery is plugged in the wrong way round.

**In the case:** it sits on the three round posts with three M2 × 5 mm screws. No longer ones, because the floor is thin. Put the two wall screws beside it in first. The driver board and the foam tape are not needed.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio, and keep both leads off the relay enclosure while you program:** a computer's USB port also gives the 5 V that let the relay switch.

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/smart_plug`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, **so anybody nearby could switch your load.** On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

## Putting it together

![Inside of the unit, wired by hand: the cable bar at the upper left, the driver board below it, the USB plug and the radio in the middle, and the battery pack at the bottom](docs/images/inside.png)

These steps are for the hand-wired unit. With the [circuit board](#circuit-board), leave out step 1 and follow its section in step 6. Finish all soldering before the battery goes in.

1. Cut the XIAO's D0 pin and do the meter check, as described under [Wiring](#our-side-5-v). Then build the driver board: transistor, fuse, diode, resistors, capacitors and the two terminals, and wire it to the XIAO.
2. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
3. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. If you change the cell's plug, do one wire at a time, keep the bare ends apart, and do not solder onto the cell itself.
4. **Check with a meter that plus meets plus, and that the magnets attract, before you glue the pack's contacts.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover, and charge the pack through its own USB-C socket until its light shows that it is full.
5. Fit the button and the light into the lid. A drop of glue holds the light.
6. Screw the case to the wall now, with all four screws: two are behind the pack, and two countersunk ones are at the left and right ends of the electronics. Fix the driver board with foam tape on the post and the rail under it, and the radio on the floor, the radio's USB socket toward the slot marked USB. Keep the antenna flat along the outer wall, away from the battery.
7. Put the two leads through the holes marked RELAY and CLAMP. Screw the printed bar down on them, so that they cannot be pulled out. Put each on its own terminal, and check that you have not swapped them.
8. Plug the charger's cable into the XIAO, lay it into the USB slot, and put a tight cable tie round it just inside the wall.
9. Screw the lid on. Screw the turning bar onto it with the M3 × 16 screw, just tight enough that it still turns by hand but does not turn by itself.
10. Turn the bar aside. Put the pack's two tabs into the slots, and press the other end down until it clicks. **Then turn the bar over the pack.**

Use all four wall screws. Keep it indoors, dry, and away from small children: the pack, the cables and small screws are within their reach otherwise.

### Table test, with no mains anywhere

Connect the clamp, closed around nothing. Connect the relay module's A1 and A2 on the table. **Nothing is connected to 11, 12 and 14 except a meter that beeps.** Without a relay module, an LED with a 1 kΩ resistor can stand in for its coil.

1. Plug in the charger. The green light and the relay's own light stay off, and the meter is silent between 11 and 14. The receiver must **not** show `sensor_fault`. If it does, check the D0 pin and the clamp's lead.
2. Press the button. Both lights come on, and the meter beeps. Press again: all off.
3. Switch on, and pull the charger. The relay lets go at once. Plug it in again: it must **stay off**.
4. Switch on, and press the XIAO's reset: off, and it stays off.
5. Switch on, and unscrew one core of the clamp. After a few seconds it switches off, and the receiver shows `alarm` and `sensor_fault`. Put the core back. The first press of the button clears the alarm, and the second one switches on.

Only when all five are right, hand it to the electrician. After the installation, the electrician repeats steps 2 and 3 with a lamp in the socket, and checks that the receiver shows its power.

## Settings and readings

The plug has its own card on the [LoRa Receiver](https://github.com/boodskap/lora-receiver)'s web page.

| Setting | First value | Meaning |
|---|---|---|
| `switch_on` | 0 | 1 switches on, 0 switches off. It always shows what the unit does, so it goes back to 0 by itself |
| `max_run_min` | 720 | Switches off after this many minutes |
| `period_s` | 60 | Time between its reports, and so the longest wait for an order |
| `mains_volts` | 230 | The voltage that the power estimate assumes |
| `clamp_1_percent` | 100 | Correction of the power estimate, see below |

| Reading | Meaning |
|---|---|
| `switched_on` | what the unit tells the relay. It is not proof of what the socket does |
| `alarm` | it switched off because of too much current, or because it could not measure any more |
| `sensor_fault` | current flows although it is off, or the measuring circuit is broken |
| `power`, `energy` | estimated power, and energy since the start. A power cut that also empties the battery can lose up to an hour of energy |
| `mains_on` | whether the charger has power |
| `battery_mv`, `battery_low`, `charging` | its battery |

**The page says the setting was refused?** The plug has no power, or was waiting for old orders to end after a power cut or a press of the button. Wait two minutes and order again.

**Anybody who can open the receiver's page can switch the load.** Keep its password to yourself.

### How good the power estimate is

The clamp feels only the current. The unit assumes 230 V, and that all of the current does work. A plain lamp comes out about right, perhaps within 10% by our estimate. Electronics and LED lamps can show much more than they really use. To correct it, compare with a plug-in power meter and set `clamp_1_percent` to 100 × real power ÷ shown power. Under about 9 W counts as nothing. **Do not bill anybody by it.**

## Using a LoRaWAN gateway

> [!NOTE]
> The plug only hears the gateway just after it has sent something, and free networks allow little sending. So an order, **also the order to switch off, takes many minutes**, and the 15 minute limit without an answer does not work here. Set a short `max_run_min`. This part has not been tried with a real gateway.

1. Over USB, with both leads off the relay enclosure, type `show` in the Arduino IDE's Serial Monitor (line ending "New Line") to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4 (IN865 in India). Then type the following and close the Serial Monitor:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. Send `{"switch_on": 1}` or `{"switch_on": 0}` as a downlink on port 1. `{"link": "receiver"}` goes back to the home receiver.

After a power cut, an order that was already waiting is refused here too.

## Battery

The charger does the work, and the battery only waits. Without the charger the socket is always off, and the battery only keeps the reports going, for **some weeks** by a rough estimate. That is not measured.

The XIAO recharges the pack with about 100 mA. Charging the pack through its own USB-C socket, on any phone charger, is faster. Take it out for that: turn the bar aside, press the button at the pack's end toward the pack, and lift that end. To put it back, tabs in first, then press the other end down until it clicks, and turn the bar over it.

> [!WARNING]
> - Charge the pack where you can see it, on a hard surface, at room temperature, and never beside a gas cylinder. Its charger board gets warm, so keep the slots open.
> - The pack stays on a charger all the time. Look at it every few months. If it bulges or its cover no longer sits flat, stop using it.
> - Do not use a swollen, dented or unprotected cell.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## More cautions

- **Look before you order.** From the web page you can't see who is at the load. Tell the people in the house that it can switch by itself.
- **The phone charger is part of the safety.** It is what separates the unit you touch from the mains. Use one with a BIS mark, not the cheapest one.
- **Do not open the unit or plug a computer into it** while its leads go to the relay enclosure. If a lead in there were ever damaged, the electronics could become live.
- **Never go into the enclosures yourself,** also when the breaker is off. The wires that come to the breaker stay live.
- **Uploading a new program** has to finish within two minutes, because of the watchdog. Pressing reset twice avoids that.
- **Privacy.** Messages to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. Somebody nearby could read when the load runs. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the smart plug controller and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 260 x 235 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further. **It must not be sold or installed for others as it is.**

- **Test first:** everything electrical, in a proper laboratory: insulation between coil and mains with this wiring, heating at full load, thousands of switchings with real LED lamps and power supplies, contact welding, power dips, and radio interference. Then the clamp's accuracy, the radio's range and the battery.
- **One board:** put a radio module with its own certificate straight onto the circuit board instead of the two bought boards.
- **One closed unit:** a certified power supply, the relay and the radio in one flame-retardant housing with its own plug and shuttered socket, with the distances and materials that the standards ask for. This is a new electrical design, not a smaller version of this one.
- **Measure properly:** an isolated energy-metering chip that reads voltage, current and power factor.
- **See the contacts:** an isolated sensor on the switched side, a second relay in series that can still switch off when one sticks, a relay made for lamp surges, and a temperature sensor at the socket.
- **Switch faster:** let the radio listen all the time, so that an order takes a second. There is enough power for it while the charger is in.
- **Look into:** IS 1293 for plugs and sockets, which need the ISI mark in India, IS/IEC 60669-2-1 for electronic switches, WPC equipment type approval for the radio, BIS registration for the cell (IS 16046 Part 2) and the power supply, UN 38.3 for shipping the cells, and the rules for electronic waste. Ask BIS which of the first two applies to a smart plug: we could not settle that. Rules change, so ask for the current list.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/smart_plug`](firmware/smart_plug) | The program. `switch_logic.h` decides when the load may be on, and `plug_power.h` works out the current and power. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
