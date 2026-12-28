# ESPHome Balboa GS523DZ / VL801D Component

<img width="1450" height="682" alt="Balboa" src="https://github.com/user-attachments/assets/da8f70cd-c772-4bc3-bb40-6ebf52bade97" />


Native **ESPHome** external component for interfacing with **Balboa GS523DZ** (and compatible GS5xxSZ) spa controllers equipped with the **VL801D Deluxe Series** control panel.

Supports **ESP32** (`esp-idf` & `arduino` frameworks) and **ESP8266**, exposing water temperature, a native Home Assistant `climate` thermostat, display text, status indicators, raw protocol bits, and button controls.

---

## ⚠️ Important Safety & Liability Disclaimer

**USE AT YOUR OWN RISK!**

This project provides experimental custom software and hardware documentation for interfacing with Balboa spa controllers. It is **not** an official product and is **not** affiliated with, endorsed, or supported by Balboa Water Group.

* **High Voltage & Water Hazard:** Hot tubs and spas operate with dangerous mains voltages (230V / 400V) in close proximity to water. Improper wiring, faulty isolation, or hardware modifications can cause **electric shock, fire, severe injury, or death**.
* **Disconnect Power:** Always completely disconnect the spa from the main power supply (breaker off) before opening the control box or connecting/disconnecting any cables.
* **No Warranty / No Liability:** The software, schematics, and documentation in this repository are provided **"AS IS"**, without warranty of any kind, express or implied. The author(s) assume **no responsibility or liability** for any damage to your spa controller, voided manufacturer warranties, property damage, personal injury, or data loss resulting from the use of this code or hardware instructions.
* **3.3V vs. 5V Logic Level Warning:** The Balboa RJ45 panel port operates at **5V logic levels**, whereas ESP32 and ESP8266 GPIO pins are only **3.3V tolerant**. You **must** use a bidirectional 5V ↔ 3.3V logic level shifter between the spa controller and your microcontroller.

---

## 🔌 Hardware Wiring (RJ45 Pinout)

The controller communicates with the VL801D panel via an 8-pin RJ45 connector:

| RJ45 Pin | Signal | Level | Connection to ESP32 (via Level Shifter!) |
| :--- | :--- | :--- | :--- |
| **1** | Unclear / Reserved | — | Do not connect |
| **2** | Unclear / Reserved | — | Do not connect |
| **3** | **Button Data** | 5V | Level Shifter → `write_pin` (e.g. `GPIO21`) |
| **4** | **GND** | 0V | Common **GND** (Balboa + Level Shifter + ESP32) |
| **5** | **Display Data** | 5V | Level Shifter → `read_pin` (e.g. `GPIO19`) |
| **6** | **Clock** | 5V | Level Shifter → `clock_pin` (e.g. `GPIO18`) |
| **7** | **+5V DC** | 5V | Level Shifter `HV` (5V side) |
| **8** | Floating | — | Do not connect |

> **Note:** Connect `LV` on your level shifter to the **3.3V** pin of your ESP32 and ensure a solid common **GND** connection across all components.

---

## 📦 ESPHome Configuration Example

Add this component directly from GitHub using `external_components`:

```yaml
esphome:
  name: balboa-whirlpool
  friendly_name: Balboa Whirlpool

esp32:
  board: esp32dev
  framework:
    type: esp-idf

logger:

api:
  encryption:
    key: "YOUR_API_ENCRYPTION_KEY"

ota:
  - platform: esphome

wifi:
  ssid: !secret wifi_ssid
  password: !secret wifi_password

external_components:
  - source:
      type: git
      url: https://github.com/ggtimtom/esphome-balboa-gs523dz
      ref: main
    components: [ balboa_gs ]

balboa_gs:
  clock_pin: GPIO18
  read_pin: GPIO19
  write_pin: GPIO21

  # Sensors & Text Displays
  water_temperature:
    name: "SPA WaterTemp"
  display_text:
    name: "SPA Display"
  heating_mode_text:
    name: "SPA HeatingMode"
  filter_text:
    name: "SPA Filter"
  ampm_text:
    name: "SPA AMPM"
  raw_bits:
    name: "SPA Raw Bits"

  # Binary Status Sensors
  heater:
    name: "SPA Heater"
  heat_icon:
    name: "SPA Heat Icon"
  filter:
    name: "SPA Filter Icon"
  filter1:
    name: "SPA Filter 1"
  filter2:
    name: "SPA Filter 2"
  filtration:
    name: "SPA Filtration"
  display_backlight:
    name: "SPA Display Backlight"
  standard_mode:
    name: "SPA Standard Mode"
  eco_mode:
    name: "SPA Eco Mode"

  # Switches
  pump1:
    name: "SPA Pump 1"
  pump2:
    name: "SPA Pump 2"
  blower:
    name: "SPA Blower"
  light:
    name: "SPA Light"

  # Direct Panel Buttons
  time_button:
    name: "SPA Time"
  temp_up_button:
    name: "SPA Temp Up"
  temp_down_button:
    name: "SPA Temp Down"
  mode_button:
    name: "SPA Mode"
  blower_button:
    name: "SPA Blower Toggle"
  light_button:
    name: "SPA Light Toggle"
  pump1_button:
    name: "SPA Pump 1 Toggle"
  pump2_button:
    name: "SPA Pump 2 Toggle"

  # Home Assistant Climate Thermostat
  thermostat:
    name: "SPA Thermostat"
```

---

## 🛠️ Protocol Notes & Limitations

* **Temperature Adjustment:** The Balboa GS bus does not accept direct numeric target temperatures. When changing the target temperature via the `thermostat` entity, the component calculates the difference in `0.5 °C` steps and asynchronously simulates the required number of `Temp Up` / `Temp Down` button presses (with a `500 ms` interval).
* **Light State:** The VL801D display stream does not broadcast a dedicated status bit for the spa light. The `light` switch tracks an internal toggle state whenever triggered via ESPHome.

---

## 🙏 Credits & Acknowledgements

This ESPHome component is based on the reverse-engineering and protocol analysis work of:
* [Shuraxxx/-Balboa-GS523DZ-with-panel-VL801D-DeluxeSerie--MQTT](https://github.com/Shuraxxx/-Balboa-GS523DZ-with-panel-VL801D-DeluxeSerie--MQTT)
* [MagnusPer/Balboa-GS510SZ](https://github.com/MagnusPer/Balboa-GS510SZ)
* [NickB1/OpenSpa](https://github.com/NickB1/OpenSpa)
