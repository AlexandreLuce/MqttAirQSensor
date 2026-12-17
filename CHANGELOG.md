# Changelog

## [2.1.1] - 2026-12-17

### Corrigé
- Interface OTA : la barre de progression disparaît quand une mise à jour est refusée ou interrompue (elle restait pleine à côté du message d'erreur).
- Interface OTA : le fichier est désélectionné après une mise à jour réussie, pour ne pas le réinstaller par erreur.
- Interface OTA : le message passe de « validation automatique après 30 s » à « mise à jour validée » une fois le firmware confirmé.
- Interface OTA : un retour automatique à la version précédente (firmware qui plante au démarrage ou avant sa validation) est signalé au lieu d'un faux « mise à jour réussie ».

## [2.1.0] - 2026-12-17

### Ajouté
- Mise à jour du firmware **OTA depuis l'interface web** (onglet Appareil), avec barre de progression, et route `POST /api/update`.
- Vérification du fichier avant écriture : application ESP32-S3, refus des images factory/bootloader, marqueur des firmwares MqttAirQSensor compatibles OTA.
- **Retour automatique** à la version précédente si un nouveau firmware plante pendant ses 30 premières secondes.
- Informations de l'appareil : date de compilation, partition active, état « en validation ».
- État LED « mise à jour en cours » (blanc clignotant rapide).
- Tests Unity de la vérification des fichiers firmware (`test_firmware_image`).

### Modifié
- Mise à jour par USB : écrire aussi `boot_app0.bin` (le capteur peut tourner sur la 2e partition après une mise à jour OTA).
- Plateforme PlatformIO figée sur `espressif32 @ 7.0.1` (Arduino-ESP32 2.0.17) : les versions plus récentes embarquent Arduino-ESP32 3.x/4.x, incompatible.

## [2.0.0] - 2026-12-17

Première version publiée sous le nom **MqttAirQSensor**.

### Ajouté
- Interface web embarquée : tableau de bord en direct, réglages Wi-Fi, MQTT et appareil, adresses directes par onglet.
- Point d'accès de secours `MqttAirQSensor-XXXX` avec portail captif, et nouvelles tentatives automatiques vers le réseau configuré.
- Réglages persistants en NVS, configurables sans recompiler ; mots de passe jamais renvoyés par l'API.
- API HTTP JSON (`/api/status`, `/api/config`, `/api/wifi`, `/api/mqtt`, `/api/device`, `/api/scan`, `/api/restart`, `/api/reset`).
- LED : dégradé continu de qualité d'air calculé à partir de l'eCO₂ et du TVOC, fondu entre couleurs, codes d'état, luminosité réglable.
- mDNS (`mqttairqsensor-xxxx.local`) et heure NTP intégrée à l'ESP32.
- Champ `validity` (préchauffage de l'ENS160) dans le message MQTT.
- Tests Unity exécutés sur la carte (logique de l'indice et matériel).

### Corrigé
- Compensation température/humidité de l'ENS160 envoyée au mauvais format (valeurs tronquées au lieu du format brut).
- `ENS160::init()` jamais appelé.
- LED rouge vif au démarrage (indice 0 donnant une composante négative).
- `digitalWrite` sur la broche de la LED NeoPixel.
- Blocages : attentes infinies du Wi-Fi, de MQTT et de l'AHT21 absent.
- Identifiants Wi-Fi et MQTT écrits en clair dans le code.

### Modifié
- Température et humidité arrondies à 2 décimales dans le JSON MQTT.
- Bibliothèque NTPClient remplacée par le SNTP de l'ESP32.
- Topic par défaut inchangé (`sensors/<MAC>`) pour rester compatible avec les installations existantes.
