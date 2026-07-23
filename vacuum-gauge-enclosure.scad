/*
  Vacuum Gauge Controller - Parametric FDM Enclosure v0.2
  Units: millimetres

  Open in OpenSCAD, change `part`, press F6, then File > Export > STL.
  Parts: "base", "lid", "front", "rear", "pcb_insert", "assembly"
*/

$fn = 64;
part = "assembly";

// Enclosure
outer_w = 180;
outer_d = 105;
outer_h = 75;
wall = 2.4;
panel_t = 3.0;
fit = 0.30;

// Main PCB from the supplied STEP/screenshots
pcb_w = 168.5;
pcb_d = 87.5;
pcb_t = 1.6;
pcb_fit = 0.25;
pcb_z = 30;
rail_depth = 4.0;
rail_t = 2.2;
rail_y0 = 7;
rail_len = pcb_d + 2;

// Front-panel display openings
ssd1309_window_w = 57.0;
ssd1309_window_h = 29.5;
ssd1309_x = 51;
ssd1309_z = 50;

ssd1306_window_w = 23.0;
ssd1306_window_h = 13.0;
ssd1306_x = 125;
ssd1306_z = 50;

// Front controls selected for this build.
// Robotistan IC113 nominal snap-in body: approximately 21.2 x 10.0 mm.
// A total 0.4 mm FDM clearance is included in both dimensions.
control_fit = 0.4;
switch_body_w = 21.2;
switch_body_h = 10.0;
switch_cut_w = switch_body_w + control_fit;
switch_cut_h = switch_body_h + control_fit;
switch_1_x = 28;
switch_2_x = 62;
switch_z = 17;

// Robotistan IC191 drawing specifies a rectangular 13 x 11 mm panel opening.
push_body_w = 13.0;
push_body_h = 11.0;
push_cut_w = push_body_w + control_fit;
push_cut_h = push_body_h + control_fit;
push_1_x = 99;
push_2_x = 129;
push_button_z = 17;

led_d = 5.2;               // 5 mm LEDs; use 8.2 for common 8 mm panel holders
led_x = [151, 161, 171];
led_z = 17;

// Rear connectors.
// CA 6 LS is the cable plug. The enclosure part is its mating CA 6 GD
// flange receptacle. Values below are deliberately parameterised.
hirschmann_body_d = 22.0;  // Verify against the purchased CA 6 GD
hirschmann_mount_d = 3.6; // M3 clearance in the connector flange
hirschmann_mount_pitch = 29.0;
hirschmann_x = 48;
hirschmann_z = 38;

// Generic panel-mount RJ45 coupler opening. Measure the selected coupler
// before final printing; snap-in and two-screw flange versions differ.
rj45_cut_w = 22.0;
rj45_cut_h = 16.0;
rj45_x = 125;
rj45_z = 38;

panel_screw_d = 3.2;       // M3 clearance
panel_screw_edge = 7.2;
panel_boss_d = 10.0;
panel_boss_depth = 9.0;
panel_pilot_d = 2.7;       // M3 self-tapping pilot / heat-set insert starter

// Lid fasteners. Short bosses live only at the top of the enclosure so the
// wide PCB and its components can slide underneath them.
lid_boss_x = [6.2, outer_w-6.2];
lid_boss_y = [7, outer_d-7];
lid_boss_d = 8.0;
lid_boss_bottom = outer_h-12;
lid_boss_h = 9.0;

module rounded_rect_2d(w, h, r=2) {
  offset(r=r) offset(delta=-r) square([w, h], center=true);
}

module panel_holes() {
  for (x = [panel_screw_edge, outer_w-panel_screw_edge])
    for (z = [panel_screw_edge, outer_h-panel_screw_edge])
      translate([x, -1, z]) rotate([-90,0,0]) cylinder(d=panel_screw_d, h=panel_t+2);
}

module base() {
  difference() {
    union() {
      // Bottom and side walls; front/rear remain removable.
      cube([outer_w, outer_d, wall]);
      cube([wall, outer_d, outer_h]);
      translate([outer_w-wall, 0, 0]) cube([wall, outer_d, outer_h]);

      // Front and rear panel retaining lips.
      translate([wall, 0, wall]) cube([outer_w-2*wall, wall, outer_h-2*wall]);
      translate([wall, outer_d-wall, wall]) cube([outer_w-2*wall, wall, outer_h-2*wall]);

      // Four front- and four rear-panel screw bosses. They sit at low/high
      // corners, away from the PCB plane, and connect to the side walls.
      for (x = [panel_screw_edge, outer_w-panel_screw_edge])
        for (z = [panel_screw_edge, outer_h-panel_screw_edge]) {
          translate([x, 0, z])
            rotate([-90,0,0])
              cylinder(d=panel_boss_d, h=panel_boss_depth);
          translate([x, outer_d-panel_boss_depth, z])
            rotate([-90,0,0])
              cylinder(d=panel_boss_d, h=panel_boss_depth);
        }

      // PCB lower and upper rails; board slides in from the rear.
      rail_overlap = (outer_w - 2*wall - pcb_w)/2 + pcb_fit;
      translate([wall, rail_y0, pcb_z-rail_t])
        cube([rail_overlap, rail_len, rail_t]);
      translate([outer_w-wall-rail_overlap, rail_y0, pcb_z-rail_t])
        cube([rail_overlap, rail_len, rail_t]);
      translate([wall, rail_y0, pcb_z+pcb_t+2*pcb_fit])
        cube([rail_overlap, rail_len, rail_t]);
      translate([outer_w-wall-rail_overlap, rail_y0, pcb_z+pcb_t+2*pcb_fit])
        cube([rail_overlap, rail_len, rail_t]);

      // Four short lid bosses. Unlike full-height towers, these do not block
      // the PCB insertion path. Their edges overlap the side walls.
      for (x = lid_boss_x)
        for (y = lid_boss_y)
          translate([x,y,lid_boss_bottom])
            cylinder(d=lid_boss_d, h=lid_boss_h);
    }

    // Lid M3 pilot holes.
    for (x = lid_boss_x)
      for (y = lid_boss_y)
        translate([x,y,lid_boss_bottom-1])
          cylinder(d=2.7, h=lid_boss_h+2);

    // M3 pilot holes for removable front and rear panels.
    for (x = [panel_screw_edge, outer_w-panel_screw_edge])
      for (z = [panel_screw_edge, outer_h-panel_screw_edge]) {
        translate([x, -1, z])
          rotate([-90,0,0])
            cylinder(d=panel_pilot_d, h=panel_boss_depth+2);
        translate([x, outer_d-panel_boss_depth-1, z])
          rotate([-90,0,0])
            cylinder(d=panel_pilot_d, h=panel_boss_depth+2);
      }

    // Remove central areas of front/rear retaining lips to accept panels.
    translate([wall+3, -0.1, wall+3])
      cube([outer_w-2*wall-6, wall+0.2, outer_h-2*wall-6]);
    translate([wall+3, outer_d-wall-0.1, wall+3])
      cube([outer_w-2*wall-6, wall+0.2, outer_h-2*wall-6]);
  }
}

module lid() {
  difference() {
    union() {
      cube([outer_w, outer_d, wall]);
      // Alignment lip below the lid.
      translate([wall+fit, wall+fit, -2])
        difference() {
          cube([outer_w-2*(wall+fit), outer_d-2*(wall+fit), 2]);
          translate([2,2,-0.1])
            cube([outer_w-2*(wall+fit)-4, outer_d-2*(wall+fit)-4, 2.2]);
        }
    }
    for (x = lid_boss_x)
      for (y = lid_boss_y)
        translate([x,y,-1]) cylinder(d=3.4, h=wall+2);
  }
}

module front_panel() {
  difference() {
    cube([outer_w, panel_t, outer_h]);

    // Display windows with softly rounded corners.
    translate([ssd1309_x, -1, ssd1309_z])
      rotate([-90,0,0]) linear_extrude(panel_t+2)
        rounded_rect_2d(ssd1309_window_w, ssd1309_window_h, 2);
    translate([ssd1306_x, -1, ssd1306_z])
      rotate([-90,0,0]) linear_extrude(panel_t+2)
        rounded_rect_2d(ssd1306_window_w, ssd1306_window_h, 1.5);

    // Two rectangular ON/OFF rocker-switch openings.
    for (x = [switch_1_x, switch_2_x])
      translate([x, -1, switch_z])
        rotate([-90,0,0]) linear_extrude(panel_t+2)
          rounded_rect_2d(switch_cut_w, switch_cut_h, 1.5);

    // Two rectangular snap-in IC191 push-button openings.
    for (x = [push_1_x, push_2_x])
      translate([x, -1, push_button_z])
        rotate([-90,0,0]) linear_extrude(panel_t+2)
          rounded_rect_2d(push_cut_w, push_cut_h, 0.7);

    // Three status-LED openings.
    for (x = led_x)
      translate([x, -1, led_z])
        rotate([-90,0,0]) cylinder(d=led_d, h=panel_t+2);

    panel_holes();
  }
}

module rear_panel() {
  difference() {
    cube([outer_w, panel_t, outer_h]);
    panel_holes();

    // Hirschmann CA 6 GD flange receptacle: centre opening.
    translate([hirschmann_x, -1, hirschmann_z])
      rotate([-90,0,0]) cylinder(d=hirschmann_body_d, h=panel_t+2);

    // Two flange mounting holes, positioned horizontally.
    for (dx = [-hirschmann_mount_pitch/2, hirschmann_mount_pitch/2])
      translate([hirschmann_x+dx, -1, hirschmann_z])
        rotate([-90,0,0]) cylinder(d=hirschmann_mount_d, h=panel_t+2);

    // Standard-size RJ45 panel coupler opening.
    translate([rj45_x, -1, rj45_z])
      rotate([-90,0,0]) linear_extrude(panel_t+2)
        rounded_rect_2d(rj45_cut_w, rj45_cut_h, 1.0);
  }
}

module reference_pcb(y_position=rail_y0+1) {
  // Visual reference only; never becomes part of an exported enclosure piece.
  color([0.05,0.55,0.15,0.65])
    translate([(outer_w-pcb_w)/2, y_position, pcb_z])
      cube([pcb_w, pcb_d, pcb_t]);
}

module insertion_arrow() {
  // Arrow points from the removable rear panel towards the enclosure front.
  color([0.9,0.15,0.05,0.9]) {
    translate([outer_w/2, outer_d+22, pcb_z+8])
      rotate([90,0,0]) cylinder(d=3, h=42);
    translate([outer_w/2, outer_d-23, pcb_z+8])
      rotate([90,0,0]) cylinder(d1=9, d2=0, h=12);
  }
}

module pcb_insert_view() {
  color("#d6aa00") base();

  // Half-inserted PCB: the part extending beyond outer_d is outside the case.
  reference_pcb(55);
  insertion_arrow();

  color([0.15,0.15,0.15,1])
    translate([outer_w/2, outer_d+28, pcb_z+15])
      rotate([90,0,0]) linear_extrude(0.8)
        text("ARKA / REAR", size=7, halign="center", valign="center");
}

module assembly() {
  color("#343a40") base();
  color("#59636d") translate([0,0,outer_h+8]) lid();
  color("#2d3339") translate([0,-8,0]) front_panel();
  color("#2d3339") translate([0,outer_d+5,0]) rear_panel();

  // Reference PCB only; not exported in individual parts.
  reference_pcb();
}

if (part == "base") base();
else if (part == "lid") lid();
else if (part == "front") front_panel();
else if (part == "rear") rear_panel();
else if (part == "pcb_insert") pcb_insert_view();
else assembly();
