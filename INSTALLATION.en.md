[Français](INSTALLATION.md) | [Deutsch](INSTALLATION.de.md) | **English**

# KM271-PRO v0.4 – Installation

**PROTOTYPE: no unit has been tested on a real boiler yet.**

## 1. Load the firmware (board on the table, NOT in the boiler)
1. Connect the board to the computer with USB-C.
2. Open https://espressif.github.io/esptool-js/ in Chrome.
3. Click Connect and choose the "USB JTAG/serial" port.
   If nothing appears: hold BOOT, briefly press RESET, release BOOT, try again.
4. Address `0x0`, file `logiciel/chaudiere-km271.bin`, then Program. Press RESET when done.

If the computer reports a USB power surge when you plug the board in, plug it in again or use a powered USB hub: the empty capacitors briefly draw a high current.

## 2. Wi-Fi and Apple HomeKit
1. On the iPhone, join the "Chaudiere-Config" Wi-Fi network, password `homespan`.
2. Choose your home Wi-Fi (2.4 GHz) and an 8-digit pairing code (default 466-37-726).
3. Home app > + > Add Accessory > More options.

## 3. Home Assistant (optional, runs alongside HomeKit)
1. In Home Assistant, install the Mosquitto broker and the MQTT integration, and create a user for the board.
2. Within 15 minutes of the board starting, open `http://<board address>:8080`
   (find the address in your router or in the serial monitor).
3. Enter the server address (`mqtt://192.168.x.x:1883`), user and password, then "Enregistrer" (Save).
4. The "Chaudiere Buderus" device appears by itself.

The MQTT password is stored unencrypted on the board: use a dedicated account.

In both HomeKit and Home Assistant: Auto = the boiler's own programme, Heat = permanent day mode, Off = reduced night mode.
**"Off" does not switch the boiler off.**

## 4. Room thermometer
Intended models: Shelly BLU H&T, with or without a screen (Display ZB), over Bluetooth BTHome. Do not enable encryption in the Shelly app.
With the board on and connected to Wi-Fi, press the thermometer's button once: it is paired.
To change it: command `t` in the serial monitor, then press the new thermometer's button.
**Check the range before disabling the wall-mounted room unit** (command `k` shows the temperature received).

## 5. Fit the board in the controller
1. **Switch the boiler off at the circuit breaker** and check that the display is off. Unplug the USB cable.
2. Insert the board in slot KL4 (at the very back) and no other. Never force it.
3. Close the housing and restore power. If in any doubt (smell, blank display, fault): switch off and remove the board.
4. Once the thermometer is received reliably, set "FERNBED 1" to AUS (off) in the controller: the board takes over.

## How the temperature is controlled
The board adjusts the boiler's day setpoint (by 3 °C at most, one command every 30 minutes at most) so that the room reaches the temperature set in HomeKit. If the thermometer is silent for 30 minutes, the requested setpoint is used again without correction.
If the board fails, the boiler carries on by itself with the last setpoint received.

## 5 V supply and protection
The board measures the 5 V supply and lowers its own Wi-Fi power if the voltage drops. Command `k` shows the current and lowest voltage.
Last resort if it still restarts: power it through USB-C with a phone charger; keep the cable well away from the 230 V terminals.

- D10 (SMAJ5.0A): short surges on the boiler's 5 V supply. It does not protect against a lasting overvoltage.
- U3 (SRV05-4): static discharge on the USB-C port.
