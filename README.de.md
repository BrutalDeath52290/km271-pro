[Français](README.md) | **Deutsch** | [English](README.en.md)

# KM271-PRO

WLAN-Karte für die Regelung **Buderus Logamatic 2107**: Apple HomeKit und Home Assistant, ohne zusätzliche Bridge.

![Vorschau der Karte](apercu-carte.png)

> **PROTOTYP v0.4**: bisher nur per Simulation geprüft. Noch kein Exemplar wurde an einer echten Heizung getestet.

Unabhängiges Projekt, ohne Verbindung zu Buderus, Bosch oder Apple.

## Funktionen

- Heizung und Warmwasser in Apple HomeKit und gleichzeitig in Home Assistant (MQTT)
- Raumtemperatur über ein Bluetooth-Thermometer (Shelly BLU H&T) als Ersatz für das Raumgerät
- Programmierung direkt über USB-C, ohne zusätzlichen Adapter
- Schutzbeschaltung gegen kurze Überspannungen auf den 5 V der Heizung und gegen elektrostatische Entladung am USB-Anschluss

Die Einstellungsseite der Karte und die Namen in Home Assistant sind derzeit auf Französisch.

## Inhalt

- [Installation](INSTALLATION.de.md)
- [Änderungen gegenüber der Originalkarte](MODIFICATIONS.md) (Französisch, mit englischer Zusammenfassung)
- `fabrication-jlcpcb/`: Gerber, BOM und CPL
- `kicad/`: Leiterplatte (`build.py` enthält Bauteile und Verbindungen)
- `logiciel/`: Quellcode und fertige Firmware `chaudiere-km271.bin`
- `tests/`: virtuelle Heizung und Simulationen
- `original-v2.1.4/`: unveränderte Originaldateien

## Danksagung und Lizenzen

Hardware: RAGOT Damien, basierend auf [KM271-WiFi](https://github.com/the78mole/km271-wifi) von **Daniel Glaser (the78mole)**, Lizenz [TAPR OHL 1.0](LICENSE).
Software: Bibliothek [HomeSpan](https://github.com/HomeSpan/HomeSpan) (MIT); Protokoll abgeglichen mit [ESP_Buderus_KM271](https://github.com/dewenni/ESP_Buderus_KM271) und [esphome_components](https://github.com/the78mole/esphome_components).
