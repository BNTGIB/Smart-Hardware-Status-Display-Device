# Smart Hardware Status Display

**English** | [Tiếng Việt](README.vi.md)

A desk gadget built on the ESP32-C3 SuperMini and FreeRTOS. It shows live PC stats (CPU, RAM, GPU) and room temperature and humidity on a small OLED, controlled with a rotary knob. This is my first embedded project.

![Demo: switching between the five screens](Document/GIF/demo.gif)

> **Note:** the OLED on this unit arrived with a cracked corner and only every other pixel row lights up. The UI uses bold fonts to stay readable, and the history charts look dashed because of this hardware defect.

## Features

- Five screens, switched with the rotary encoder: room temperature and humidity, CPU and RAM, GPU load and temperature, CPU history, GPU history (last 20 samples).
- GPU overheat alarm (≥ 90 °C) with a buzzer and a warning screen; press the knob to dismiss it.
- PC data is sent over Wi-Fi (UDP), and the device is found through mDNS (`smartmonitor.local`).
- Two Wi-Fi networks can be configured.

| Front | Side |
| --- | --- |
| ![Front view](Document/Image/device1.jpg) | ![Angled view](Document/Image/device2.jpg) |

### Overheat alarm

![GPU overheat alarm](Document/GIF/alarm.gif)

## Hardware

| Part | Role |
| --- | --- |
| ESP32-C3 SuperMini | Microcontroller |
| SSD1306 OLED 128×64 (I2C) | Display |
| KY-040 rotary encoder | Input |
| DHT11 | Temperature and humidity |
| Buzzer module | Alarm |
| 470 µF electrolytic capacitor | Across 3V3 and GND, buffers supply current spikes |

### Wiring

| Module pin | ESP32-C3 |
| --- | --- |
| OLED SDA / SCL | GPIO8 / GPIO9 |
| Encoder CLK / DT / SW | GPIO5 / GPIO6 / GPIO7 |
| DHT11 DATA | GPIO4 |
| Buzzer signal | GPIO0 |
| Module VCC | 3V3 |
| GND | GND |
| 470 µF capacitor (+ / −) | 3V3 / GND |

![Wiring diagram](Document/Image/wiring.png)

*The diagram is illustrative: the build uses a DHT11 and an ESP32-C3 SuperMini. Follow the GPIO numbers above.*

## Build process

| Parts | Soldered board | Inside the case |
| --- | --- | --- |
| ![Parts](Document/Image/parts.jpg) | ![Board](Document/Image/board.jpg) | ![Inside](Document/Image/inside.jpg) |

The case is made of Formex with a printed screen frame: [cutting layout](Document/Image/Formex_cutting_layout.png).

## How it works

```mermaid
flowchart LR
    PC["PC: pc_monitor.py"] -- "UDP :4210, every 1 s" --> Net[Network task]
    DHT[DHT11] --> Sensor[Sensor task]
    Enc[Rotary encoder] --> ISR[GPIO interrupts]
    Net --> Data[("Shared data + mutex")]
    Sensor --> Data
    ISR -- queue --> UI[UI task]
    Data --> UI
    UI --> OLED[OLED]
    Net -- semaphore --> Alarm[Alarm task]
    Alarm --> Buzzer
```

| Task | Priority | Job |
| --- | --- | --- |
| Alarm | 3 | Waits on a semaphore, then sounds the buzzer |
| UI | 2 | Handles input events and draws the screen |
| Sensor | 1 | Reads the DHT11 every 2 s |
| Network | 1 | Keeps Wi-Fi connected and receives PC data |

## Getting started

Requirements: PlatformIO, Python 3, and a 2.4 GHz Wi-Fi network shared by the PC and the device. GPU stats need an NVIDIA GPU; otherwise they show 0.

```bash
git clone https://github.com/BNTGIB/Smart-Hardware-Status-Display-Device.git
cd Smart-Hardware-Status-Display-Device/Smart-desk-monitor
cp include/secrets.example.h include/secrets.h   # then enter your Wi-Fi details
pio run -t upload
pip install -r PythonScript/requirements.txt
python PythonScript/pc_monitor.py
```

## What I learned

### Reading a noisy rotary encoder
My first version compared the CLK and DT signals to decide the direction. Contact bounce made the screens jump randomly. With help from an AI assistant I found the Gray code method, then studied how it works: the previous and current 2-bit states index a 16-entry table that returns +1, −1 or 0. Invalid transitions count as 0, and an event is sent only after two valid steps in the same direction.

### A mutex that was never released
The device froze because I had merged two conditions into one `if`:

```cpp
// Bug: if the take succeeds but timeout != 0, the mutex is never given back
if (xSemaphoreTake(xMutexData, pdMS_TO_TICKS(20)) == pdTRUE && timeout == 0) { ... }

// Fix: check the condition first, then take and give as a pair
if (timeout == 0) {
    if (xSemaphoreTake(xMutexData, pdMS_TO_TICKS(20)) == pdTRUE) {
        // update shared data
        xSemaphoreGive(xMutexData);
    }
}
```

Lesson: every successful take needs a give on every path.

### Splitting work into FreeRTOS tasks
This took the most reading. Interrupts only push events into a queue, shared data is protected by a mutex, and a binary semaphore wakes the alarm task.

### Keeping secrets out of Git
I once committed my Wi-Fi passwords. Deleting the file later does not remove them from Git history, so a leaked password has to be changed. Credentials now live in `secrets.h`, which is ignored by Git.

I also used AI to help with syntax and debugging while learning.

## References

- [ESP32-C3 SuperMini pinout](https://lastminuteengineers.com/esp32-c3-super-mini-pinout-reference/)
- [SSD1306 datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
- [DHT11 sensor](https://www.adafruit.com/product/386)
- [KY-040 encoder](https://www.handsontec.com/dataspecs/module/Rotary%20Encoder.pdf)

## License

[MIT](LICENSE)
