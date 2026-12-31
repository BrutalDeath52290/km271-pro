# Modifications / Changes

Carte dérivée de **KM271-WiFi v2.1.4 de Daniel Glaser (the78mole)** : https://github.com/the78mole/km271-wifi
Modifications par RAGOT Damien, 2026. **Ces modifications sont sous licence TAPR Open Hardware License 1.0**, comme l'original.
Les fichiers d'origine, non modifiés, sont dans `original-v2.1.4/`.

*Derived from KM271-WiFi v2.1.4 by Daniel Glaser. Modifications by RAGOT Damien, 2026, are licensed under the TAPR Open Hardware License 1.0. Unmodified original files are in `original-v2.1.4/`.*

| Élément | Changement |
|---|---|
| Circuit imprimé | Redessiné, tous les composants sur une face |
| Convertisseur 3,3 V | TPS62162 |
| Réserves d'énergie | 3 x 220 µF polymère ajoutés |
| Port USB | USB-C, relié directement à l'ESP32-S3 (pas de CP2102N) |
| Extensions | Connecteurs d'extension et Ethernet retirés |
| Protections | SMAJ5.0A sur le 5 V de la chaudière, SRV05-4 sur l'USB |
| Logiciel | Nouveau : Apple HomeKit (HomeSpan) et Home Assistant (MQTT) |

Fichiers modifiés ou créés : `kicad/`, `fabrication-jlcpcb/`, `logiciel/`, `tests/`.
