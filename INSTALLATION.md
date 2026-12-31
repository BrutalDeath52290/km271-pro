**Français** | [Deutsch](INSTALLATION.de.md) | [English](INSTALLATION.en.md)

# KM271-PRO v0.4 – Apple HomeKit et Home Assistant pour Buderus Logamatic 2107

Logiciel 0.4

Adaptation : RAGOT Damien, 2026. D'après KM271-WiFi v2.1.4 de Daniel Glaser (the78mole), licence TAPR OHL 1.0.
Logiciel : HomeSpan (licence MIT) + protocole vérifié sur ESP_Buderus_KM271 (dewenni) et esphome_components (the78mole).

**PROTOTYPE : aucun exemplaire n'a encore été fabriqué ni essayé sur une vraie chaudière.**

## 1. Charger le logiciel (carte sur la table, PAS dans la chaudière)
1. Brancher la carte à l'ordinateur en USB-C.
2. Ouvrir https://espressif.github.io/esptool-js/ dans Chrome.
3. Cliquer Connect et choisir le port « USB JTAG/serial ».
   Si rien n'apparaît : garder BOOT appuyé, appuyer brièvement sur RESET, relâcher BOOT, recommencer.
4. Adresse `0x0`, fichier `logiciel/chaudiere-km271.bin`, puis Program. Appuyer sur RESET à la fin.

Si l'ordinateur signale une surtension USB au branchement : rebrancher, ou passer par un hub USB alimenté. Les condensateurs vides tirent un fort courant pendant un instant.

## 2. Wi-Fi et Apple HomeKit
1. Sur l'iPhone, rejoindre le Wi-Fi « Chaudiere-Config », mot de passe `homespan`.
2. Choisir le Wi-Fi de la maison (2,4 GHz) et un code d'appairage à 8 chiffres (par défaut 466-37-726).
3. App Maison > + > Ajouter un accessoire > Plus d'options.

## 2 bis. Home Assistant (facultatif, fonctionne en même temps qu'Apple HomeKit)
1. Dans Home Assistant : installer l'application Mosquitto broker et l'intégration MQTT, créer un utilisateur pour la carte.
2. Dans les 15 minutes qui suivent un démarrage de la carte, ouvrir `http://<adresse de la carte>:8080`
   (l'adresse se trouve dans la box, ou dans le moniteur série).
3. Saisir l'adresse du serveur (`mqtt://192.168.x.x:1883`), l'utilisateur et le mot de passe, puis Enregistrer.
4. L'appareil « Chaudiere Buderus » apparaît tout seul : chauffage, eau chaude, températures, brûleur, défaut, tension de la carte.

Dans Apple HomeKit comme dans Home Assistant : Auto = programme de la chaudière, Chauffage = jour permanent, Éteint = régime réduit de nuit
(la chaudière n'est pas coupée). Le mot de passe MQTT est enregistré en clair dans la carte : utiliser un compte dédié.

## 3. Thermomètre du couloir
Modèles prévus : Shelly BLU H&T, avec ou sans écran (Display ZB), en Bluetooth BTHome. Ne pas activer son chiffrement dans l'application Shelly.
Carte allumée et connectée au Wi-Fi, appuyer une fois sur le bouton du thermomètre : il est associé.
Pour en changer : commande `t` dans le moniteur série, puis bouton du nouveau.
**Essayer la portée avant de désactiver la télécommande murale** (la commande `k` affiche la température reçue).

## 4. Mettre la carte dans la régulation
1. **Couper le courant de la chaudière au disjoncteur**, vérifier que l'écran est éteint. Débrancher l'USB.
2. Enficher la carte dans l'emplacement KL4 (tout derrière), et aucun autre. Ne jamais forcer.
3. Refermer, remettre le courant. Au moindre doute (odeur, écran éteint, défaut) : couper et retirer la carte.
4. Quand le thermomètre est bien reçu, mettre « FERNBED 1 » sur AUS dans la régulation : la carte prend la main.

## Comment la température est réglée
La carte corrige la consigne jour de la chaudière (3 °C au plus, un ordre toutes les 30 min au plus) pour que le couloir atteigne
la température demandée dans Maison. Thermomètre muet depuis 30 min : retour à la consigne demandée, sans correction.
Si la carte tombe en panne, la chaudière continue seule avec la dernière consigne reçue.

## Alimentation 5 V
Convertisseur à découpage + 3 réserves de 220 µF. La carte mesure le 5 V et baisse seule la puissance Wi-Fi s'il fléchit.
Commande `k` : tension actuelle et minimale. Dernier recours si elle redémarre encore : l'alimenter par son port USB-C
avec un chargeur de téléphone ; le câble doit rester loin des bornes 230 V.

## Protections (ajoutées en v0.4, comme sur la carte de Daniel)
- D10 (SMAJ5.0A) : surtensions brèves sur le 5 V venant de la chaudière. Ne protège pas d'une surtension permanente.
- U3 (SRV05-4) : électricité statique sur le port USB-C.
