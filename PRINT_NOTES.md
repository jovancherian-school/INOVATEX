# Curved gripper assembly and print kit

## Current files

- `Gripper.blend`: revised assembly with the gear-driven motion and eight jaw levels.
- `Gripper_PrintPlate_260mm.stl`: 45 plastic parts packed for one 260 x 260 mm build plate, with at least 5 mm edge clearance.
- `Gripper_preview.png`: open-pose assembly view.

The STL is an assembly plate, not a fused print-in-place mechanism. Print the plastic parts together, then assemble them. The motor and metal fasteners are separate hardware.

## Jaw and drive layout

- Four curved gripping levels per jaw, eight individual gripping levers total. Each lever has a smooth outside edge and teeth on its inward gripping edge.
- Two 28-tooth spur gears mesh directly. The left gear includes the raised motor input spindle; turning that gear drives the right jaw through the gear mesh.
- The input end has a 5 mm D-flat post and a 22 x 22 mm flat coupler pad with four M3 holes on a 14 mm square pattern. Use a horn or coupler that matches the specific servo or stepper shaft; the motor is not included.
- In the Blender assembly, frames 1 and 82 show closed jaws and frame 42 shows the open pose.

## Fasteners and fit

- Jaw and coupler holes are 3.4 mm for M3 fasteners. The four jaw levels are 3 mm thick each; the existing 34 mm tie spacers bridge the level stack.
- The current assembly uses M3 x 45 mm bolts, nuts, and washers, plus two 6 mm pivot pins. Verify the specific head, nut, and spacer stack against the hardware you have before final tightening.
- The printed geometry and gear motion have not been tested under load. Check clearances and motor coupling before applying force.

## Build plate

The new plate reaches approximately 254 x 254 x 50 mm, so it needs a build area of at least 260 x 260 mm and 50 mm of Z clearance. The earlier 230 mm plate contains the superseded jaw geometry.
