# Card Critter

A pet to raise on the M5Stack Cardputer ADV. The loop: **play a mini-game, get XP and coins, level up,
spend coins in the shop, play harder games, evolve, be reborn with a permanent bonus, repeat.**
The bottom line of every screen says what to press.

![Card Critter](../../site/screens/card-critter.png)
## The loop

* **Home**: the pet, three needs (hunger, mood, energy) and a level/XP bar. `ENTER` or BtnA opens the game list.
* **Mini-games** (20-30 s each, difficulty grows with the pet level, more XP/coins for a better score):
  * **CATCH**: food and rocks fall, tilt the device (IMU, neutral = the pose at game start) or hold `,` `/` to move the basket.
  * **BEAT**: tap `ENTER` / `SPACE` / BtnA when a note hits the box (perfect / good / miss).
  * **GUESS**: watch the treat, follow the shuffling cups, press `1` `2` `3`. Unlocked in the shop.
  * **STROKE**: tap fast to hold the heart meter above half, stop while the pet is ticklish.
* **Level**: XP bar fills, level 1 to 10 takes roughly 15-20 minutes of play. Evolution at levels **5 / 10 / 20**
  (baby, teen, adult, master; a new sprite each time).
* **Shop** (`S`): food (snack, meal, cake), toys, upgrades (coin multiplier, slower hunger, bigger basket),
  new games (BEAT at level 3, GUESS at level 5), cosmetics (3 colors, 3 hats).
* **Needs are soft**: they fall in real time and bottom out at 5. The pet gets sad (earns 30% less) but never dies,
  even after a night. Time spent switched off counts at 40% and stops at 20 (needs the RTC to be set).
  `F` eats, `T` plays with a toy, `Z` naps.
* **Rebirth** (`P`, from level 20): level, coins and upgrades reset; you get a star: **+15% coins and +10% XP for good**,
  plus a small starting purse. Cosmetics, records and items stay.

## Controls

| Key | Action |
| --- | --- |
| **ENTER** / BtnA | play / confirm |
| **1-4** or **; . , /** | pick a game / move in lists |
| **S** shop, **F** eat, **T** toy, **Z** nap, **P** rebirth | home screen |
| **`** or **Del** | back |
| **M** | sound on/off |

## Task events (bonus)

Agent task events still arrive over USB serial or BLE: a closed task is a treat (+40 food, +15 mood, +10 coins, +15 XP),
an overdue one drops mood a little, blocked is only a note. One JSON object per line:

```
{"event":"task_done"}
{"event":"overdue"}
{"event":"blocked"}
```

* USB serial: 115200 baud, write the line to the port.
* BLE: advertises as `cardputer-agent-pet` with the Nordic UART service (`6e400001-b5a3-f393-e0a9-e50e24dcca9e`);
  write lines to the RX characteristic (`6e400002-...`). The home screen shows `LINK` while a host is talking.

`tools/pet-feed/feed.py` sends events:

```sh
pip install pyserial bleak
python3 tools/pet-feed/feed.py serial --port /dev/ttyACM0 task_done
python3 tools/pet-feed/feed.py ble overdue
python3 tools/pet-feed/feed.py serial --dry-run blocked    # just print the line
```

## Save data

NVS namespace **`tama2`** (blob `s`, plus `seen` = last RTC time). An older namespace is left alone
and nothing erases NVS, so other apps' and the signer's keys are untouched. Saved every minute and on every event.

## Build

```sh
pio run                 # build
pio run -t upload       # flash
pio test -e native      # host tests: economy, mini-games, shop, prestige, 8 h of neglect, level-10 pacing
(cd tools/pet-feed && python3 -m unittest)
```

* `src/economy.h`: levels, XP, rewards, needs, shop, prestige, events, save record.
* `src/minigames.h`: the four mini-games as pure logic.
* `src/draw.h`: all screens, generic over the canvas; `src/main.cpp`: input, sound, NVS, BLE/serial.
* `tools/screens/`: host tool that runs the real drawing code against a command recorder plus an HTML page that renders it
  (`c++ -std=c++17 -I../../src sim.cpp -o sim && (printf 'const SCENES='; ./sim; printf ';') > scenes.js`, open `screens.html`).

The pacing test plays a simulated "decent" player (about 65% scores, eats, shops, naps) and requires level 10
in 15-20 minutes on average; `TILT_SIGN` (-DTILT_SIGN=-1) flips the tilt direction if the IMU axis is mirrored.
