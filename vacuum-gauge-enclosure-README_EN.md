# Vacuum Gauge Controller - Parametric OpenSCAD Enclosure

This is a parametric FDM enclosure for the 168.5 x 87.5 mm main PCB and two OLED displays.

The design contains four printable parts:

- `base`: one-piece U-shaped body combining the bottom and both side walls, with PCB slide rails
- `lid`: M3 screw-fastened top cover
- `front`: removable panel with display, two switch, two push-button, and three LED openings
- `rear`: removable panel with Hirschmann and RJ45 openings

The `assembly` option shows all enclosure parts together with a translucent reference PCB.

## Required software

Download and install OpenSCAD from:

https://openscad.org/downloads.html

## Opening the design

1. Open OpenSCAD.
2. Select `File > Open`.
3. Open `vacuum-gauge-enclosure.scad`.
4. Press F5 for a fast preview.
5. Press F6 for the final geometry render.

On macOS, use `fn + F5` and `fn + F6` if the function keys are assigned to system controls.

## Selecting a part

At the beginning of the file:

```scad
part = "assembly";
```

Change this value to export individual parts:

```scad
part = "base";
part = "lid";
part = "front";
part = "rear";
part = "pcb_insert";
```

`pcb_insert` is a visual aid only. It shows the PCB halfway into the enclosure and includes a red insertion arrow; do not export this view as a printable STL.

## Exporting STL files

1. Select the desired part through the `part` variable.
2. Press F6 and wait for rendering to finish.
3. Select `File > Export > Export as STL`.
4. Save every part as a separate file.

Suggested file names:

```text
vacuum-gauge-base.stl
vacuum-gauge-lid.stl
vacuum-gauge-front.stl
vacuum-gauge-rear.stl
```

## Main dimensions

| Property | Dimension |
|---|---:|
| External width | 180 mm |
| External depth | 105 mm |
| External height | 75 mm |
| Wall thickness | 2.4 mm |
| Front/rear panel thickness | 3 mm |
| General fit clearance | 0.30 mm |

## Main PCB and slide rails

| Property | Dimension |
|---|---:|
| PCB width | 168.5 mm |
| PCB depth | 87.5 mm |
| Assumed PCB thickness | 1.6 mm |
| PCB elevation | 30 mm above the bottom |
| Rail thickness | 2.2 mm |
| PCB fit allowance | 0.25 mm |

The PCB slides into the side rails after removing the rear panel. Lower rails support the PCB, while upper rails restrict vertical movement.

Select `part = "pcb_insert";` and press F5 to inspect the insertion direction. The green object is the PCB and the red arrow points from the rear towards the enclosure front. When fully inserted, the PCB front edge sits near `rail_y0`.

The lid does not use full-height cylindrical screw towers. Its four bosses occupy only the uppermost 12 mm region of the enclosure. There is approximately 31.4 mm of vertical clearance between the PCB top surface and the beginning of these short bosses. Verify that the tallest physical PCB component fits below this clearance before production printing.

## Front-panel openings

| Component | Opening |
|---|---:|
| SSD1309 visible window | 57 x 29.5 mm |
| SSD1306 visible window | 23 x 13 mm |
| Two Robotistan IC113 rockers | 21.6 x 10.4 mm each |
| Two Robotistan IC191 push buttons | 13.4 x 11.4 mm rectangular each |
| Three 5 mm LEDs | 5.2 mm diameter each |
| Panel screw holes | 3.2 mm diameter |

The openings add 0.4 mm total FDM clearance to the approximately 21.2 x 10 mm IC113 body and the 13 x 11 mm IC191 mounting opening shown in the product drawings. Printer tolerances vary, so print a small test coupon before printing the complete front panel.

## Rear panel

The rear panel contains two connector openings:

| Component | Opening |
|---|---:|
| Hirschmann CA 6 GD panel receptacle | 22 mm centre opening |
| CA 6 GD flange screws | 3.6 mm diameter, 29 mm centre spacing |
| Generic panel-mount RJ45 coupler | 22 x 16 mm |

The CA 6 LS is the male cable plug; the enclosure-mounted mating part is the female CA 6 GD flange receptacle. Panel cut-outs are not universal among RJ45 couplers, so 22 x 16 mm is an initial value.

Because the rear panel is a separate part, it can be redesigned and reprinted without printing the complete enclosure again.

## Mechanical assembly

- The bottom, left wall, and right wall print together as the single `base` part; they require no screws or adhesive between them.
- Four vertical M3 screws fasten the lid to the short upper corner bosses.
- Four horizontal M3 screws fasten the front panel to its corner bosses.
- Four horizontal M3 screws fasten the rear panel to its corner bosses.
- Body pilot holes are 2.7 mm and panel clearance holes are 3.2 mm.

M3 thread-forming screws for plastic may be used for an initial prototype. If the enclosure will be opened repeatedly, resize the bosses to the selected manufacturer's M3 heat-set insert dimensions. Do not force an ordinary M3 machine screw into the printed 2.7 mm pilot hole.

## Changing parameters

Main enclosure dimensions are located at the beginning of the source file:

```scad
outer_w = 180;
outer_d = 105;
outer_h = 75;
wall = 2.4;
panel_t = 3.0;
fit = 0.30;
```

Display and control positions use `x` and `z` coordinates:

```scad
ssd1309_x = 51;
ssd1309_z = 50;
```

- `x`: horizontal position on the front panel
- `z`: vertical position on the front panel

## Suggested print settings

Initial settings:

```text
Material: PETG
Nozzle: 0.4 mm
Layer height: 0.20 mm
Walls: at least 3
Top/bottom layers: at least 4
Infill: 20-30%
```

Orient the parts with their largest flat surfaces on the build plate whenever possible. Front and rear panels can be printed flat.

## Prototype procedure

Do not print the complete enclosure first:

1. Print the front panel at a fast draft quality.
2. Check all display and control openings.
3. Print a 15-20 mm test section of the PCB rail.
4. Check whether the PCB fit is too tight or loose.
5. Adjust `pcb_fit` if required.
6. Print the complete body after verifying the test parts.

## Safety note

A standard ON/OFF rocker is not an emergency-stop device. If emergency stopping is required, use a suitable separate latching circuit that interrupts hazardous energy in hardware.

## Current limitations

- Robotistan IC113 switches and Robotistan IC191 push buttons are selected.
- Verify the switch and push-button openings with a test print and the physical products.
- The exact panel-mount RJ45 product has not yet been selected.
- Verify the Hirschmann and RJ45 cut-outs against the physical parts with calipers.
- Only visible display windows are modeled; rear display brackets and mounting holes must be added in a later revision.
- This is an initial prototype that must be checked against the physical components before production printing.
