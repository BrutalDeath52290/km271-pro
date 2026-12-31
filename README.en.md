[Français](README.md) | [Deutsch](README.de.md) | **English**

# KM271-PRO

Wi-Fi board for the **Buderus Logamatic 2107** heating controller: Apple HomeKit and Home Assistant, no extra bridge needed.

![Board preview](apercu-carte.png)

> **PROTOTYPE v0.4**: checked by simulation only. No unit has been tested on a real boiler yet.

Independent project, not affiliated with Buderus, Bosch or Apple.

## Features

- Heating and hot water in Apple HomeKit and, at the same time, in Home Assistant (MQTT)
- Room temperature from a Bluetooth thermometer (Shelly BLU H&T), replacing the wall-mounted room unit
- Flashing directly over USB-C, no extra adapter
- Protection against short surges on the boiler's 5 V supply and against static discharge on the USB port

The board's settings page and the entity names in Home Assistant are currently in French.

## Contents

- [Installation](INSTALLATION.en.md)
- [Changes from the original board](MODIFICATIONS.md) (French, with an English summary)
- `fabrication-jlcpcb/`: Gerber, BOM and CPL
- `kicad/`: circuit board (`build.py` lists the parts and connections)
- `logiciel/`: source code and ready-to-flash firmware `chaudiere-km271.bin`
- `tests/`: virtual boiler and simulations
- `original-v2.1.4/`: unmodified original files

## Credits and licences

Hardware: RAGOT Damien, based on [KM271-WiFi](https://github.com/the78mole/km271-wifi) by **Daniel Glaser (the78mole)**, [TAPR OHL 1.0](LICENSE) licence.
Software: [HomeSpan](https://github.com/HomeSpan/HomeSpan) library (MIT); protocol checked against [ESP_Buderus_KM271](https://github.com/dewenni/ESP_Buderus_KM271) and [esphome_components](https://github.com/the78mole/esphome_components).
