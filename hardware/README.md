# Hardware

| Folder | Contents |
|---|---|
| `stl/` | Printable parts |
| `pcb/` | `trackbot-v1-gerbers.zip`, ready to upload to a PCB maker, plus the separate files in `gerbers/` |

## Printed parts
| File | Quantity |
|---|---|
| `main-chassis.stl` | 1 |
| `top-shell.stl` | 1 (white, so the LED glows through). By [Dorian Todd](https://github.com/dorianborian/sesame-robot), [Apache 2.0](stl/LICENSE-top-shell.txt) |
| `fork.stl` | 1 |
| `top-left-arm.stl`, `top-right-arm.stl` | 1 each |
| `bottom-left-arm.stl`, `bottom-right-arm.stl` | 1 each |
| `front-wheel.stl` | 2 |
| `rear-wheel.stl` | 2 |
| `small-wheels.stl` | 6 |
| `track-thread.stl` | 70 (one track link, 35 per side) |

## Electronics
| Part | Notes |
|---|---|
| Seeed XIAO ESP32-S3 | Powered through its 5V pin |
| DRV8833 motor driver | |
| 2× N20 90° worm-gear motors | 3–6 V, about 71 RPM at 5 V |
| MG90S servo | Fork |
| SSD1306 OLED, 128×64, I2C | Address 0x3C |
| VL53L5CX 8×8 distance sensor | Address 0x29 |
| MPU6050 motion sensor | Address 0x68 |
| PAM8302 amp and 8 Ω speaker | |
| WS2812B LED | 1, with a 330 Ω resistor on the data line |
| Bulk capacitor | Across the 5V rail |
| 2S Li-ion pack and 5 V, 3 A buck converter | `BATT1` takes **regulated 5 V**, never the battery directly |

## PCB
![Schematic](../docs/images/schematic.png)
![PCB layout](../docs/images/pcb-layout.png)

| Bare board | Assembled |
|---|---|
| ![Bare PCB](../docs/images/pcb-bare.jpg) | ![PCB with the motor driver and motion sensor fitted](../docs/images/pcb-assembled.jpg) |

![3D render of the PCB](../docs/images/pcb-3d-render.png)

`J1` was for a touch pad that has been dropped. Leave it empty.

## Pin map
| Pin | GPIO | Use |
|---|---|---|
| D0 | 1 | Speaker amp input |
| D1 | 2 | Free (was the touch pad) |
| D2 | 3 | Free |
| D3 | 4 | LED data |
| D4 | 5 | I2C SDA |
| D5 | 6 | I2C SCL |
| D6 | 43 | Motor A IN1 |
| D7 | 44 | Motor A IN2 |
| D8 | 7 | Motor B IN1 |
| D9 | 8 | Motor B IN2 |
| D10 | 9 | Fork servo |
