**Français** | [Deutsch](README.de.md) | [English](README.en.md)

# KM271-PRO

Carte Wi-Fi pour régulation **Buderus Logamatic 2107** : Apple HomeKit et Home Assistant, sans boîtier supplémentaire.

![Aperçu de la carte](apercu-carte.png)

> **PROTOTYPE v0.4** : vérifié par simulation uniquement. Aucun exemplaire n'a encore été essayé sur une vraie chaudière.

Projet indépendant, sans lien avec Buderus, Bosch ou Apple.

- [Installation](INSTALLATION.md)
- [Modifications par rapport à la carte d'origine](MODIFICATIONS.md)
- `fabrication-jlcpcb/` : Gerber, BOM et CPL
- `kicad/` : circuit imprimé (`build.py` contient la liste des composants et des connexions)
- `logiciel/` : code source et `chaudiere-km271.bin`
- `tests/` : chaudière virtuelle et simulations
- `original-v2.1.4/` : fichiers d'origine

## Crédits et licences

Matériel : RAGOT Damien, d'après [KM271-WiFi](https://github.com/the78mole/km271-wifi) de **Daniel Glaser (the78mole)**, licence [TAPR OHL 1.0](LICENSE).
Logiciel : bibliothèque [HomeSpan](https://github.com/HomeSpan/HomeSpan) (MIT) ; protocole vérifié sur [ESP_Buderus_KM271](https://github.com/dewenni/ESP_Buderus_KM271) et [esphome_components](https://github.com/the78mole/esphome_components).
