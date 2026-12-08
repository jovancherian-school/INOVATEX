# TechForge / InnovateX Robot Project Context

This file is the handoff context for continuing the robot project in a new chat. Read it before asking questions or proposing code. Do not invent missing competition rules; clearly label assumptions and ask for confirmation when a design depends on them.

## Project objective

Help design, wire, program, test, and improve a competition robot for the InnovateX TechForge robotic competition. The main work is:

- Autonomous navigation and cargo collection
- Circuit diagrams and wiring tables
- Motor, sensor, battery, and controller selection
- Remote-controlled ball collection and goal placement
- Flag handling during the final phase
- Competition strategy, testing, troubleshooting, and technical presentation

The student is a Senior competitor. The Senior event is one match containing the Junior tasks plus the Senior autonomous requirement. It is not two separate matches.

## Arena and layout

- Arena size: **200 × 113.7 cm**.
- There are mirrored Blue and Turquoise home sides.
- Each side has a designated starting area.
- The arena includes a central/shared cargo area, a Cargo Depot, Ground Goal, Tower Goal, and flags.
- Flags open at approximately **2:00** according to the provided Junior material.
- The supplied arena map shows the home side with START at the lower-right, the Cargo Depot at the upper-left, cargo positions near the left side of the route, Ground Goal near the center, Tower Goal at lower-left, and the flag near the bottom-center.
- The map visually shows two rows of cargo positions. The student clarified that there are **10 cargo pieces total**, arranged as **two rows of five**. Five belong to the student’s team and five belong to the opponent.
- Cargo order is randomized. Both teams’ pieces may be in either row, and both pieces in the same column may belong to the same team. An opponent piece may physically block a team piece behind it.
- The Cargo Depot is the place where collected valid cargo must be delivered.

## Senior match timing

The current working understanding of the Senior match is:

| Time | Phase | Control |
|---|---|---|
| 0:00–1:00 | Autonomous collection and delivery of the team’s cargo | Fully autonomous |
| 1:00–2:00 | Ball collection and placement in goals | Remote-controlled |
| 2:00–2:30 | Flag collection/raid, or continue ball scoring if allowed | Remote-controlled |

The exact official Senior timing has not yet been issued/confirmed by the student. Treat the above as a working assumption, not a final rule. The student believes the match is 2:30 total, with the first 60 seconds autonomous, the next 60 seconds remote-controlled, and the last 30 seconds for flags.

The earlier material also stated that the autonomous phase requires the robot to deliver and return fully to START before 1:00, with a one-time **+5 autonomous return bonus**. Confirm the exact wording and scoring when the official Senior rules are available.

## Junior tasks included in the Senior match

The Junior material describes:

- Cargo collection and delivery
- Balls placed in Ground and Tower Goals
- Flag Raid during the final 30 seconds

The Junior schedule supplied was:

| Time | Task | Control |
|---|---|---|
| 0:00–0:30 | Cargo collection and delivery | Remote |
| 0:30–2:00 | Ball collection and goal placement | Remote |
| 2:00–2:30 | Continue balls or choose Flag Raid | Remote |

For the Senior project, use the Senior timing above: the cargo phase is autonomous and lasts 60 seconds. Do not describe Junior and Senior as separate matches.

## Scoring

| Scoring task | Points |
|---|---:|
| Each valid cargo cube | 10 |
| Each Ground Goal ball | 10 |
| Each Tower Goal ball | 20 |
| Own flag on own home side at finish | 10 |
| Opponent’s flag on own home side at finish | 20 |
| Both flags on own home side | 30 total |

The Tower Goal is therefore worth twice as much per ball as the Ground Goal, but reliability and time must be considered.

## Technical judging and match information

Base technical judging is 130 points:

| Category | Points |
|---|---:|
| Programming & Control | 30 |
| Robot & Engineering | 50 |
| Presentation & Understanding | 50 |

Senior teams may receive an optional **+20 technical points** for a working AI/IoT feature with a clear purpose and testing evidence. Examples supplied by the organizers:

- AI: a trained camera model informs object or obstacle decisions.
- IoT: live sensor, battery, or mission data on a useful dashboard.

The AI/IoT bonus applies to technical judging only, not normal match scoring. Three matches per team were mentioned, and match standings determine qualification.

## Robot limits

| Requirement | Limit |
|---|---:|
| Onboard controllers | 2 maximum |
| Installed motors, including servos | 5 maximum |
| Starting dimensions | 25 × 25 × 35 cm |
| Expanded dimensions | 40 × 40 × 50 cm maximum |
| Total mass including battery and attachments | 1.5 kg maximum |

Students design, build, program, and operate the robot.

## Autonomous route understanding

The autonomous route uses a **white line**. Other arena graphics/lines are not the primary navigation reference; the robot should follow the relevant white route.

The student described the route as having:

1. A horizontal white start indication.
2. A vertical/straight section.
3. An inward stepped curve with two sharp turns rather than a smooth ordinary curve.
4. A long horizontal section.
5. Side cargo positions/strips that the robot detects from the route, currently believed to be on the right side during the relevant approach.
6. A long horizontal line/marker associated with the Cargo Depot and delivery.

The robot should use white-line sensors for route following and side detection, then use measurements/counting to position itself at cargo locations. The student described multiple sensors: front and rear line sensing plus left/right side sensing, with two sensors on each side to estimate depth/side position. The initial plan focuses on right-side detection; left-side detection may not be needed for the first iteration.

The intended autonomous behavior is approximately:

1. Start in START.
2. Follow the main white line.
3. Detect a side cargo point/strip.
4. Move forward to inspect the cargo.
5. Use a colour sensor to determine whether the accessible piece is the team’s colour.
6. Collect only the team’s valid cargo.
7. Return to the main white line.
8. Continue while counting relevant horizontal/side markers or using calibrated encoder distances.
9. Detect the long deposit marker/branch.
10. Enter the Cargo Depot and release the collected cargo.
11. Return fully to START before the autonomous time ends.

The student’s current row strategy is to clear one row first and then return to the first cargo position for the second row. For the second row, line detection may not be available; the robot would use fixed calibrated distances: return to the first cargo point, travel a known side distance, then travel fixed distances between columns/positions.

This row/branch geometry is not yet fully confirmed from the map. Do not write final navigation code until the physical line and cargo arrangement are measured or clearly annotated.

## Cargo handling problem

Only five of the ten cargo pieces are valid for the student’s team. They can appear in any order. Difficult cases include:

- A team piece behind an opponent piece in the same column.
- Both pieces in a column belonging to the same team.
- A piece in the row closer to the student or in the row farther away.
- A piece becoming inaccessible without moving around or lifting the piece in front.

The student initially considered clearing one row and then using raw distance measurements to reach the second row. A long overhead arm was also considered for seeing and grabbing a rear piece from above, but this may be too complex, heavy, and slow within the five-motor and size limits.

Before designing a mechanism that moves an opponent’s cargo, confirm whether the rules permit temporarily moving, pushing, lifting, or touching an opponent’s piece. Do not assume that an obstructing piece can be skipped or moved.

## Current drivetrain decision

The robot does **not** need four powered drive motors or a steering servo.

Preferred drivetrain:

- Two powered rear drive wheels: one left and one right.
- Two passive front supports, preferably swivel casters or omni wheels.
- Differential drive: turn by changing the two rear motor speeds.
- Rotate in place by driving one rear motor forward and the other backward.

Examples:

```text
left = +50%, right = +50%  -> straight
left = +30%, right = +50%  -> gradual turn
left = 0%,   right = +50%  -> tight turn
left = -50%, right = +50%  -> zero-radius pivot
```

For line following, use a correction value:

```text
left_speed  = base_speed - correction
right_speed = base_speed + correction
```

The two front supports must swivel or roll in a way that does not fight pivot turns. Do not use two fixed front wheels unless testing proves the chassis can turn without excessive scrubbing. Place the battery low and near the centre. Keep the arm close to the centre of the chassis to reduce tipping.

## Current five-actuator concept

The student’s current idea is:

| Actuator | Intended function |
|---|---|
| 1 | Left rear drive motor |
| 2 | Right rear drive motor |
| 3 | Separate left/right arm positioning motor or servo, not attached to the main axle |
| 4 | Arm up/down lift motor or servo |
| 5 | Stepper-driven rope gripper/winch |

There is no separate chassis steering servo in the preferred differential-drive design. The left/right arm actuator is separate from the drivetrain.

The arm is needed not only for cargo but also because the Tower Goal is approximately 20 cm high according to the student’s estimate. The exact Tower Goal height and opening dimensions still need confirmation.

## Gripper concept

The proposed gripper uses arms connected to ropes. A stepper motor turns a spool and pulls the ropes together to close the gripper. A spring or elastic return could open it when the rope is released.

Potential arrangement:

```text
stepper motor -> guarded spool -> two ropes -> two gripper arms
```

Required safety/reliability features:

- Mechanical stop so the gripper cannot over-close.
- Limit switch or position sensor for open/closed homing.
- Guard around the spool to prevent rope tangling.
- Controlled current/torque or a compliant spring so cargo is not crushed.
- A way to re-home after a missed step.

Microstepping can reduce vibration and improve smoothness, but it does not guarantee more torque. A stepper can lose position if the gripper jams, so limit switches and homing are important. A geared servo may ultimately be simpler and lighter for the gripper; compare both after measuring required force and range.

## Tower Goal mechanism

The robot needs a lift or elevated arm to place balls in the approximately 20 cm Tower Goal. A complex multi-joint arm is not required if a compact one-axis lift, pivot arm, or bucket can raise the ball and release it by gravity.

Preferred low-actuator concept:

- One lift actuator raises a bucket or end effector.
- A passive ramp, fixed stop, latch, or gravity tip releases the ball at the top.
- Avoid a separate wrist motor if possible.

The same end effector might need to handle both cargo cubes and balls. This must be tested; a rope two-finger gripper may hold cubes but may not reliably retain round balls. A compliant scoop/bucket could be a better shared attachment if it can legally and reliably collect the team’s cargo without taking opponent pieces.

## Controller decision

Arduino versus ESP32 has not been finalized. ESP32 is currently the leading candidate because it offers more processing capability, PWM/peripheral options, wireless capability, and room for multiple sensors. The final selection depends on:

- Competition controller restrictions
- Motor-driver compatibility
- Number and type of sensors
- Stepper-driver requirements
- Wireless rules for remote control
- Battery voltage and regulator requirements

Do not assume wireless control is permitted until the competition rules confirm it.

## Safety and competition conduct

The student reported an additional rule that dashing/contact with the other robot is allowed but causes a five-second time penalty for the attacker and a five-second gain for the other team. The exact official wording and safety limits are not yet available.

Treat this as provisional. Design the robot to tolerate legal incidental contact with:

- Protected wheels and sensors
- A robust front bumper
- Low, reinforced structure
- An emergency stop
- Collision/obstacle detection where useful

Do not design a mechanism specifically to damage another robot. Even if contact is allowed, deliberate destructive contact may create safety, disqualification, reliability, or sportsmanship problems. Prioritize completing the scoring tasks and surviving contact.

## Important unresolved questions

Ask for these before finalizing circuit diagrams, mechanism dimensions, or autonomous code:

1. What is the exact official Senior timing and scoring wording?
2. What are the exact dimensions and mass of each cargo piece?
3. Are the ten cargo pieces cubes, and what surfaces/colours must the colour sensor read?
4. What is the exact physical layout and spacing of the two rows and five columns?
5. Are cargo pieces directly beside the white line, or are there short white branch lines to them?
6. How does the robot enter the farther row: straight forward, sideways, by turning, or via a separate path?
7. May the robot touch, push, lift, or move an opponent’s cargo if it blocks the team’s cargo?
8. Must cargo be collected one piece at a time, or may multiple pieces be carried?
9. What exactly counts as valid delivery into the Cargo Depot?
10. Must the robot return to the exact START location or only cross a start boundary fully?
11. What are the Tower Goal height, opening size, and ball dimensions?
12. Can a ball be pushed into the Tower Goal from the front, or must it be lifted above/into the opening?
13. What are the ball dimensions, and are balls physically different from cargo pieces?
14. What are the flag dimensions and legal flag-handling rules?
15. What are the allowed battery types, voltage limits, wireless-control rules, and controller restrictions?
16. What motors, servos, stepper, motor drivers, sensors, batteries, wheels, and chassis parts are already available?
17. Does the robot need to stop and wait for a whistle at any Senior transition, or is that only a Junior rule?

## Recommended next step

Do not start with final code. First collect:

1. Exact component model numbers and photos.
2. Cargo, ball, goal, and robot measurements.
3. A marked-up arena drawing showing the actual white line, cargo rows, branch points, and Cargo Depot route.
4. A small drivetrain test using two rear motors and passive front supports.
5. A five-actuator prototype plan with the rope gripper and Tower Goal lift.

Then produce, in order:

1. Mechanical layout and motor budget.
2. Power tree and circuit diagram.
3. Sensor placement table.
4. Autonomous state machine.
5. Line-following and pivot-turn code.
6. Cargo colour-detection and gripper code.
7. Deposit and return logic.
8. Remote ball/flag control code.
9. Testing checklist and competition backup plan.

## Latest update: Round Two remote control

Round Two is the remote-controlled ball phase, currently understood as **1:00–2:00** in the Senior match. The planned controller is an ESP32 using Wi-Fi instead of an IR remote. This is a design preference, not yet confirmed as legal by the competition; verify the event’s wireless-control rules before relying on it.

The preferred architecture is:

```text
Driver phone/tablet
        ↓ Wi-Fi
ESP32 access point and web server
        ↓
Motor drivers, servos, stepper driver, and sensors
```

The ESP32 should create its own local Wi-Fi network using SoftAP mode. The driver joins that network and opens a browser at approximately:

```text
http://192.168.4.1
```

No separate mobile app or internet connection is required. The ESP32 can serve an HTML/CSS/JavaScript control page directly.

Use WebSockets for responsive control rather than repeated ordinary HTTP requests. The browser can send commands such as:

```json
{"type":"drive","left":120,"right":120}
{"type":"drive","left":-100,"right":100}
{"type":"arm","action":"lift","value":180}
{"type":"gripper","action":"close"}
{"type":"stop"}
```

The control page should eventually include:

- Forward/reverse and tank-drive controls
- Zero-radius pivot controls
- Arm left/right control
- Arm up/down/lift control
- Gripper open/close control
- Tower mechanism control
- Emergency-stop button
- Battery voltage and Wi-Fi status
- Robot mode/status indicator
- Command and event log

Required safety behavior:

- Stop drive motors automatically if commands stop arriving for roughly 300–500 ms; tune this during testing.
- Include a physical emergency-stop switch.
- Provide a software stop command.
- Add arm and gripper limits/homing.
- Add battery-voltage warnings.
- Avoid dependence on venue internet or public Wi-Fi.

The ESP32 can log timestamped events such as drive commands, arm movement, gripper actions, stops, and command timeouts. Start with a live browser log; later consider a ring buffer or SD card if competition evidence requires persistent logs.

## Latest update: Blender concept model

A rough concept model was created in Blender. It is a planning visualization only and is not manufacturing-ready. Its proportions and mechanisms must be revised after real component measurements are available.

The model currently represents:

- Compact blue chassis
- Two powered rear wheels
- Two passive front supports/omni-style wheels
- Differential-drive layout
- ESP32 enclosure
- Battery pack
- Front line-sensor array
- Side sensor and colour-sensor placeholders
- Central lift rails and carriage
- Separate arm left/right positioning concept
- Arm boom
- Tower-lift concept
- Rope-winch gripper with two jaws
- Example ball and cargo cube
- Reference white line on the ground

Blender files:

- `C:\Users\jovan\Documents\INOVATEX\techforge_robot_concept.blend`
- `C:\Users\jovan\Documents\INOVATEX\techforge_robot_concept.png`

The model was intentionally kept simple. Do not treat the displayed dimensions, actuator positions, or gripper geometry as final.

## Current design decisions that supersede earlier uncertainty

- Use differential drive unless physical testing proves it cannot provide enough traction or control.
- Two powered rear motors are preferred; front supports should be passive swivel casters or omni wheels.
- Do not add a chassis steering servo unless the five-motor budget is redesigned around it.
- The current five-actuator concept is two rear drive motors, one separate arm left/right actuator, one arm lift actuator, and one rope-winch gripper actuator.
- A lift or elevated arm is required for the approximately 20 cm Tower Goal estimate, but the exact goal height is still unconfirmed.
- ESP32 with browser-based Wi-Fi control is the leading controller plan, subject to competition approval.

## Collaboration and reasoning instructions for future chats

These instructions are part of the project context:

- Do not guess when the arena, rules, components, dimensions, scoring, or mechanism are unclear.
- Ask focused clarification questions before producing final circuitry, mechanical dimensions, or competition code when missing information could change the design.
- Distinguish clearly between confirmed rules, the student’s current understanding, engineering recommendations, and unresolved assumptions.
- When a new user message corrects an earlier interpretation, update the project model and use the newest correction.
- Preserve exact competition labels, timings, limits, and scoring wording supplied by the student; do not silently normalize them.
- Treat unofficial or not-yet-released Senior timing and contact rules as provisional.
- Do not claim that a design is competition-legal until the relevant rule is confirmed.
- Give circuit diagrams as readable tables and text diagrams when requested.
- Explain motor counts carefully: installed motors include servos, and a wheel does not necessarily require its own motor.
- Prefer reliable, testable mechanisms over complex mechanisms that are difficult to calibrate within the five-motor, 1.5 kg, and size limits.
- For code, first state the assumed pin/motor/sensor mapping and ask for model numbers when compatibility is uncertain.
- Include safety behavior such as emergency stop, command timeout, current/voltage protection, limit switches, and homing where relevant.
- Keep the writing clear, direct, and practical. Lead with the result, then explain the important reasoning and tradeoffs.
- Continue from this file rather than restarting the project or repeating already settled decisions.

