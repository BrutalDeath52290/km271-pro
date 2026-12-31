[Français](INSTALLATION.md) | **Deutsch** | [English](INSTALLATION.en.md)

# KM271-PRO v0.4 – Installation

**PROTOTYP: Noch kein Exemplar wurde an einer echten Heizung getestet.**

## 1. Firmware aufspielen (Karte auf dem Tisch, NICHT in der Heizung)
1. Karte per USB-C mit dem Computer verbinden.
2. https://espressif.github.io/esptool-js/ in Chrome öffnen.
3. Auf Connect klicken und den Anschluss „USB JTAG/serial“ wählen.
   Erscheint nichts: BOOT gedrückt halten, kurz RESET drücken, BOOT loslassen, erneut versuchen.
4. Adresse `0x0`, Datei `logiciel/chaudiere-km271.bin`, dann Program. Zum Schluss RESET drücken.

Meldet der Computer beim Einstecken eine USB-Überlastung, neu einstecken oder einen USB-Hub mit eigenem Netzteil verwenden: Die leeren Kondensatoren ziehen kurz einen hohen Strom.

## 2. WLAN und Apple HomeKit
1. Am iPhone das WLAN „Chaudiere-Config“ wählen, Passwort `homespan`.
2. Heim-WLAN (2,4 GHz) und einen 8-stelligen Kopplungscode festlegen (Standard: 466-37-726).
3. App Home > + > Gerät hinzufügen > Weitere Optionen.

## 3. Home Assistant (optional, läuft gleichzeitig mit HomeKit)
1. In Home Assistant den Mosquitto broker und die MQTT-Integration installieren und einen Benutzer für die Karte anlegen.
2. Innerhalb von 15 Minuten nach einem Start der Karte `http://<Adresse der Karte>:8080` öffnen
   (die Adresse steht im Router oder im seriellen Monitor).
3. Serveradresse (`mqtt://192.168.x.x:1883`), Benutzer und Passwort eintragen, dann „Enregistrer“ (Speichern).
4. Das Gerät „Chaudiere Buderus“ erscheint automatisch.

Das MQTT-Passwort wird im Klartext auf der Karte gespeichert: bitte ein eigenes Konto dafür verwenden.

In HomeKit und in Home Assistant gilt: Auto = Programm der Heizung, Heizen = dauerhaft Tagbetrieb, Aus = abgesenkter Nachtbetrieb.
**„Aus“ schaltet die Heizung nicht ab.**

## 4. Raumthermometer
Vorgesehene Modelle: Shelly BLU H&T, mit oder ohne Display (Display ZB), über Bluetooth BTHome. Die Verschlüsselung in der Shelly-App nicht aktivieren.
Karte eingeschaltet und mit dem WLAN verbunden: einmal die Taste am Thermometer drücken, damit ist es gekoppelt.
Zum Wechseln: Befehl `t` im seriellen Monitor, dann die Taste des neuen Thermometers drücken.
**Reichweite testen, bevor das Raumgerät deaktiviert wird** (der Befehl `k` zeigt die empfangene Temperatur an).

## 5. Einbau in die Regelung
1. **Heizung an der Sicherung stromlos schalten** und prüfen, dass das Display aus ist. USB abziehen.
2. Karte in den Steckplatz KL4 (ganz hinten) stecken, in keinen anderen. Niemals Gewalt anwenden.
3. Gehäuse schließen, Strom einschalten. Im Zweifel (Geruch, dunkles Display, Störung): Strom abschalten und Karte entfernen.
4. Wird das Thermometer zuverlässig empfangen, „FERNBED 1“ in der Regelung auf AUS stellen: Die Karte übernimmt.

## Temperaturregelung
Die Karte korrigiert den Tag-Sollwert der Heizung (höchstens 3 °C, höchstens ein Befehl alle 30 Minuten), damit der Raum die in HomeKit gewünschte Temperatur erreicht. Sendet das Thermometer 30 Minuten lang nichts, gilt wieder der gewünschte Sollwert ohne Korrektur.
Fällt die Karte aus, läuft die Heizung mit dem zuletzt empfangenen Sollwert weiter.

## 5-V-Versorgung und Schutz
Die Karte misst die 5 V und senkt die WLAN-Leistung selbst, wenn die Spannung einbricht. Der Befehl `k` zeigt die aktuelle und die niedrigste Spannung.
Letzter Ausweg bei Neustarts: Versorgung über USB-C mit einem Handyladegerät; das Kabel muss Abstand zu den 230-V-Klemmen halten.

- D10 (SMAJ5.0A): kurze Überspannungen auf den 5 V der Heizung. Schützt nicht vor einer dauerhaften Überspannung.
- U3 (SRV05-4): elektrostatische Entladung am USB-C-Anschluss.
