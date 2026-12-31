# cruise

Driving game ("Круиз") for the M5Stack Cardputer ADV: a pseudo-3D road: sunset horizon, turns, hills, traffic, a clock and checkpoints.

![Cruise](../../site/screens/cruise.png)

* **Keys:** hold **Space** (or `W` / up arrow) for gas, **S** (or down arrow) to brake, **< >** (`,` `/`, or `A` / `D`) to steer. **T** switches steering by tilt on and off, **Tab** opens the pause menu (resume, language RU/EN, sound, tilt). Enter / Space / BtnA start and restart. BtnA held 1.5 s returns to the launcher.
* **Turns:** the car is pushed to the outside of a turn, the harder the faster you go. Lift off or brake before a sharp turn, steer against the push; at the limit the tyres slide (smoke, squeal, you lose speed). Hills slow you going up and let you roll going down. Off the road you slow down hard; trees, rocks, signs and cars cost you speed and a second of flicker.
* **Clock:** 26 s to the first checkpoint gate; each gate adds time (24 s, then one second less each time, down to 15 s). When the time is out the run ends. Overtaking a car is +50 points, score = metres driven + 50 per overtake. The best score is kept in NVS (namespace `cruise`).
* **Tilt steering (optional):** the IMU roll axis (device `ax`), calibrated at the start of each run, dead zone 0.05 g, full steering at 0.4 g. Off by default. If your board steers the wrong way, build with `-DTILT_SIGN=-1`.
* **Sound:** engine note from the speaker (five "gears", the pitch climbs and drops at each shift), tyre squeal, crash, overtake blip, checkpoint jingle, countdown beeps. Volume is the shared one (Fn + "-" / "=").

## Build and test

```sh
pio run                 # firmware
pio test -e native      # track, physics, drift, traffic, overtakes, crashes, clock and checkpoints, autopilot laps, saves, key flow, screen bounds
tools/screens/render.sh out.png 7   # PNG of sample screens (needs Google Chrome)
```
