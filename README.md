# Trackbot (Pip)

Pip is a small, cat-eared, tracked desk robot with a forklift and a lot of personality. He has moods, a procedural animated face, his own voice, a glowing shell, and opinions about being poked. Everything is 3D printed or off the shelf, built around a Seeed XIAO ESP32-S3 on a custom PCB.

<p align="center">
  <img src="docs/images/pip-front.jpg" alt="Pip from the front, eyes on, fork down" width="48%">
  <img src="docs/images/pip-side.jpg" alt="Pip from the side, showing the tracks, the fork arms and the glowing shell" width="46%">
</p>

> ⚠️ **Work in progress.** Pip is built and most of the hardware has been bench-tested, but the firmware is still being tuned on the robot. Expect bugs and **a LOT of changes**.

## What he does
- **Face:** eyes drawn in code on a 128×64 OLED. They blend between moods, blink, look around and slide when you tilt him.
- **Moods:** happiness, energy, trust, anger, boredom and more. Each has a "right now" level and a slower "how his day is going" level, saved between reboots.
- **Reactions:** hands coming close, peekaboo, head pats, knocks, being picked up, shaken, or driven to a table edge.
- **Forklift:** a four-bar arm for lifting, waving, nodding and copying your hand.
- **Phone controller:** a full-screen page served by Pip himself, with driving, a fork slider, a pet pad, mood rings, a live view of what his distance sensor sees, a focus timer and music he dances to.

## Status
| Part | State |
|---|---|
| Screen, motion sensor, distance sensor, LED, motors, servo | Bench-tested, working |
| Sound | Written, not yet heard on the robot (the amp was damaged and needs replacing) |
| Hand tracking | Works, but rough |
| Driving on his own | Off by default (`AUTO_MOTION 0`) until motor directions are confirmed |

**Next:** mask the fork out of the distance sensor's view, set the sensor's orientation, smooth hand tracking, and tune motor direction and minimum power, motion sensor axes and pat sensitivity.

## Repo layout
| Folder | Contents |
|---|---|
| [`firmware/Trackbot/`](firmware/Trackbot/) | Arduino sketch, including the phone controller page |
| [`hardware/`](hardware/) | STL files, PCB Gerbers, wiring and parts |
| [`android/PipController/`](android/PipController/) | Android app that opens the controller full screen |
| [`tools/Pip_BenchTest/`](tools/Pip_BenchTest/) | Sketch for testing each part on its own |
| [`tools/sound_bank/`](tools/sound_bank/) | Script that generates Pip's sounds |
| `docs/images/` | Photos and diagrams |

## The phone app
Pip serves his own controller page over WiFi, so any phone browser can drive him. The Android app opens the same page full screen and finds Pip for you. Because the page lives in the firmware, updating Pip updates the app too.

<p align="center">
  <img src="docs/images/app-1-drive.jpg" alt="Drive tab: joystick, pet pad, fork slider, gesture buttons and mood rings" width="90%">
</p>

The rings along the top show his **happiness, energy and trust**. The outer ring is how he feels right now, and the fill is how his days have been going. Next to them are his current mood and the last thing he noticed.

| | |
|---|---|
| ![Modes tab](docs/images/app-2-modes.jpg)<br>**Modes:** let him do his own thing, follow your hand, wander or sleep. | ![Focus tab](docs/images/app-3-focus.jpg)<br>**Focus:** a study timer. Pip naps until it ends, then wakes up with a stretch. |
| ![Vision tab](docs/images/app-4-vision.jpg)<br>**Vision:** the live 8×8 distance grid he sees, in millimetres. | ![Music tab](docs/images/app-5-music.jpg)<br>**Music:** pick a song on your phone and Pip plays it and dances to the beat. |
| ![More tab](docs/images/app-6-more.jpg)<br>**More:** volume, glow, speed and follow tuning, his memory, and buttons that fake events for testing. | **Drive** (shown above): joystick for the tracks, slider for the fork, a pad to pet him, and gestures like wave, nod and high five. **Manual** stops him moving on his own. |

### Install it
Download `Trackbot.apk` from [Releases](https://github.com/Tejlilboy/Trackbot/releases) and install it, allowing installs from unknown sources if asked. It needs Android 8 or newer. To build it yourself, see the [app README](android/PipController/README.md). On an iPhone or any other device, use the browser.

### Connect
- **Same WiFi as Pip:** open the app, or go to `http://pip.local` or the IP address he prints to the Serial Monitor.
- **No WiFi:** join the hotspot **Pip** (password `pip12345`), then open the app or go to `http://192.168.4.1`. You can change the password in `secrets.h`.

## The PCB
Pip runs on a custom two-layer carrier board, **Trackbot v1**, designed in KiCad. It replaces the breadboard wiring: the modules and connectors all solder or plug into one 75 × 25 mm board that fits inside his body.

<p align="center">
  <img src="docs/images/pcb-bare.jpg" alt="Bare Trackbot v1 PCB" width="48%">
  <img src="docs/images/pcb-assembled.jpg" alt="Trackbot v1 PCB with the motor driver and motion sensor fitted" width="48%">
</p>

- **On the board:** the XIAO ESP32-S3, DRV8833 motor driver, MPU6050 motion sensor, a bulk capacitor for motor and servo current spikes, and the LED's 330 Ω resistor.
- **Connectors:** screen, distance sensor, speaker amp, fork servo, LED, both motors and power.
- **Power:** `BATT1` takes **regulated 5 V** from a buck converter. Never connect the battery to it directly. The XIAO supplies 3.3 V to the screen and sensors.
- **Easy to solder:** every part is through-hole on 2.54 mm headers, with no surface-mount soldering.

![Trackbot v1 PCB layout](docs/images/pcb-layout.png)

**Order one:** upload [`trackbot-v1-gerbers.zip`](hardware/pcb/trackbot-v1-gerbers.zip) to any PCB maker as a two-layer board. The schematic, parts list and pin map are in the [hardware README](hardware/README.md).

## Build the firmware
**1. Board.** In Arduino IDE, install **esp32 by Espressif, version 3.3.x**, then set:
- Board: **XIAO_ESP32S3**
- USB CDC On Boot: **Enabled**
- Partition scheme: the default, which supports wireless updates

Core 4.0.0 fails to link if your Windows user folder has a space in its name.

**2. Libraries** (Library Manager):
- SparkFun VL53L5CX Arduino Library
- Adafruit SSD1306
- Adafruit GFX Library
- Adafruit NeoPixel
- ESP Async WebServer (by ESP32Async)
- Async TCP (by ESP32Async)

**3. WiFi (optional).** Copy `firmware/Trackbot/secrets.example.h` to `secrets.h` in the same folder and fill in your network. Git ignores `secrets.h`. If you skip this, Pip makes his own hotspot.

**4. Upload.** Open `firmware/Trackbot/Trackbot.ino` and upload. Pins, limits and tuning values are all in `config.h`. Values marked `TUNE` depend on your build. To leave out a part you haven't wired yet, set its `USE_*` switch to 0.

## Test without the phone
Open the Serial Monitor at 115200 and send a letter to fake an event:

| Key | Event | Key | Event | Key | Event |
|---|---|---|---|---|---|
| `p` | pet | `t` | tap | `h` | hand appears |
| `f` | fast hand | `l` | hand leaves | `u` | picked up |
| `d` | set down | `s` | shaken | `k` | knock |
| `e` | table edge | `b` | peekaboo | `5` | high five |
| `c` | sneeze | `i` | hiccup | `o` | zoomies |
| `w` | wander | `z` | sleep | `1` | 1-minute focus timer |
| `m` | print moods | | | | |

With `AUTO_MOTION 0` (the default for now) the tracks stay still for wandering, Follow mode and reactions, except that they spin briefly when he panics at being picked up (`u`). The fork still moves, and the phone joystick still drives him. Set it to 1 in `config.h` once the motor directions are right.

**Bench test:** for a new build, upload `tools/Pip_BenchTest/` first. It checks the I2C bus, screen, sensors, motors, servo, LED and speaker one at a time. Send `h` for the list of commands.

## Regenerate the sounds
Pip's 99 sound clips are synthesized by a script (needs Python 3):

```
cd tools/sound_bank
pip install numpy scipy
python3 gen_sound_bank.py
cp sound_bank.h ../../firmware/Trackbot/
```

This also writes WAV previews to `previews/`. Change `SEED` in the script for a new set.

## Credits
Pip's top shell (`top-shell.stl`) is by [Dorian Todd](https://github.com/dorianborian), from the open-source [Sesame Robot project](https://github.com/dorianborian/sesame-robot). The chassis, tracks, forklift, PCB, firmware and app were made for this project.

## License
[MIT](LICENSE): free to use, copy, modify and share, for anything, hardware files included. The one exception is `top-shell.stl`, which is under the [Apache License 2.0](hardware/stl/LICENSE-top-shell.txt).

The firmware can also play three optional R2-D2 clips. They are copyrighted, so they are not included. Without them Pip uses his own sounds.
