# Changelog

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
