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
| **3** | **Button Data** | 5V | `write_pin` (e.g. `GPIO27`) |
| **4** | **GND** | 0V | Common **GND** (Balboa + Level Shifter + ESP32) |
| **5** | **Display Data** | 5V | Level Shifter → `read_pin` (e.g. `GPIO14`) |
| **6** | **Clock** | 5V | Level Shifter → `clock_pin` (e.g. `GPIO13`) |
| **7** | **+5V DC** | 5V | `HV` (5V side) |
| **8** | Floating | — | Do not connect |

> **Note:** Connect `LV` on your level shifter to the **3.3V** pin of your ESP32 and ensure a solid common **GND** connection across all components.

---

## 📦 ESPHome Configuration Example

<img width="522" height="808" alt="image" src="https://github.com/user-attachments/assets/1fc94865-adab-4896-b361-ae4b713e2c65" />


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
      ref: v1.0.0
    components: [ balboa_gs ]
    refresh: 0s

balboa_gs:
  # GPIO-Pins am ESP32 (hinter dem 5V <-> 3.3V Level-Shifter!)
  clock_pin: GPIO13
  read_pin: GPIO14
  write_pin: GPIO27

  # --- Sensoren & Text-Anzeigen (für dein Balboa.png Dashboard) ---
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

  # --- Status-Anzeigen (leuchtende Tastenrahmen & Heizung) ---
  heater:
    name: "SPA Heater"
  pump1:
    name: "SPA Pump1"
  pump2:
    name: "SPA Pump2"
  blower:
    name: "SPA Blober"
  light:
    name: "SPA Lights"

  # --- Die 8 Tasten auf deinem Balboa.png Panel ---
  time_button:
    name: "SPA Time Toggle"
  temp_up_button:
    name: "SPA TempUp Toggle"
  temp_down_button:
    name: "SPA TempDown Toggle"
  mode_button:
    name: "SPA ModeProg Toggle"
    
  heating_mode_select:
    name: "SPA Heating Mode"
  # --- Zusätzlich: Echtes Thermostat für Home Assistant ---
  thermostat:
    name: "SPA Thermostat"

```

---

## 🛠️ Protocol Notes & Limitations

* **Temperature Adjustment:** The Balboa GS bus does not accept direct numeric target temperatures. When changing the target temperature via the `thermostat` entity, the component calculates the difference in `0.5 °C` steps and asynchronously simulates the required number of `Temp Up` / `Temp Down` button presses (with a `500 ms` interval).
* * **Automatic Target Temperature:** On boot, the component sends a single `Temp Up` pulse once to fetch the current target temperature from the bus without changing the setpoint.
* **Live Bus Status:** Hardware states are decoded directly from the 72-bit stream (`Heater` bit 39, `Blower` bit 42, `Light` bit 47, `Pump 1` bit 48, `Pump 2` bit 49, `Standard` bit 59, `Eco` bit 60).
* **Heating Mode Dropdown:** Single-step mode changes trigger `Temp Up` + `Mode` (`500 ms` apart), while two-step changes add a `4 s` pause so the panel cleanly exits its menu between steps.



---

## 🙏 Credits & Acknowledgements

This ESPHome component is based on the reverse-engineering and protocol analysis work of:
* [Shuraxxx/-Balboa-GS523DZ-with-panel-VL801D-DeluxeSerie--MQTT](https://github.com/Shuraxxx/-Balboa-GS523DZ-with-panel-VL801D-DeluxeSerie--MQTT)
* [MagnusPer/Balboa-GS510SZ](https://github.com/MagnusPer/Balboa-GS510SZ)
* [NickB1/OpenSpa](https://github.com/NickB1/OpenSpa)
