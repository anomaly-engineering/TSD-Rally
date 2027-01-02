# TSD Rally: where we are and what comes next

Written 2 January 2027. Everything up to the kilometres/miles option is installed and backed up (commit 87d823a).

## What the game has now
- 5 vehicle types (coupe, hatchback, compact SUV, truck, buggy) with 3 bodies each. The type decides how a car drives; the 3 bodies differ in looks only.
- 7 stages: gravel, tarmac, snow, desert, mountain, mixed surfaces and an untimed haptics lab. Dry or rain; day, dusk or night. Free drive on a random road.
- Rally weekends of 3 to 5 stages with rivals, repairs and results. Each weekend stands alone; nothing carries over.
- Credits for finishing stages. They buy 14 paints, 8 wheel finishes and 5 lamp colours: looks only.
- Damage, solid roadside objects, co-driver, radio, force feedback, SimHub, controller, VR (not tested on a headset yet).

## The four new ideas, in the order to build them
### 1. Tuning (started first, because career upgrades use the same settings)
Ride height, spring and damper stiffness, anti-roll bars, camber, toe, brake balance, gearing, tyre type and pressure.
Saved separately for each vehicle type, with a reset. The standard setup must drive exactly as it does today.
### 2. Career
A season of weekends that covers every surface and gets harder: short dry gravel first, then tarmac, desert, rain, mountain, night, snow, and a mixed final.
Start with one modest car. Prize money buys performance upgrades (engine, gearbox, suspension, brakes, tyres, weight, strength) and further cars.
Performance upgrades count in career only. Its own saved file, so single stages and weekends stay as they are.
### 3. Patterns and wheels
Real differences in design, not only colour: new graphic layouts that go with any paint, and new wheel shapes beside new finishes.
### 4. More cars, closer to real ones
Each of the 3 bodies gets its own specs (weight, power, gearing, balance), then new bodies. Generic designs, no real brands.
Bodies the player has approved stay as they are. Largest piece; each new car is shown as a photo before the next one.

## Still open from before
- VR on the headset, the co-driver's mph recordings and the miles dashboard on the wheel display: waiting for the player to try them.
- The "How to play" film still shows an older version of the game.

## Progress
- Tuning: built (garage, Tuning). 14 settings per vehicle type; `Tune` and `CarSpec::With` in Car.h/.cpp; `Tests/tune` measures each setting. Not done: a feel check by the player, and a way to change the setup from the pause menu.
- Career: next. Its upgrades can be made the same way as `CarSpec::With`.
