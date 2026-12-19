# MqttAirQSensor

[![Build](https://github.com/AlexandreLuce/MqttAirQSensor/actions/workflows/build.yml/badge.svg)](https://github.com/AlexandreLuce/MqttAirQSensor/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/AlexandreLuce/MqttAirQSensor)](https://github.com/AlexandreLuce/MqttAirQSensor/releases/latest)
[![License: MIT](https://img.shields.io/badge/licence-MIT-blue.svg)](LICENSE)

Capteur de qualité d'air Wi-Fi à base d'**ESP32-S3**, d'un **ENS160** (eCO₂, COV totaux, indice UBA) et d'un **AHT21**
(température, humidité). Il publie ses mesures en JSON sur un broker **MQTT** et embarque une **interface web** pour
suivre les valeurs en direct et tout configurer, sans recompiler.

> **In English:** Wi-Fi indoor air quality sensor built on an ESP32-S3 with an ENS160 (eCO₂, TVOC, UBA air quality
> index) and an AHT21 (temperature, humidity). It publishes JSON readings to an MQTT broker and has a built-in web
> interface (in French) for live values and configuration, a fallback access point with captive portal, OTA firmware
> updates and an RGB LED showing air quality as a green-to-red gradient. Ready-to-flash binaries are in the
> [releases](https://github.com/AlexandreLuce/MqttAirQSensor/releases/latest).

<p align="center"><img src="docs/img/ui-dash.png" alt="Tableau de bord de l'interface web" width="820"></p>

## Sommaire

- [Fonctionnalités](#fonctionnalités)
- [Matériel et câblage](#matériel-et-câblage)
- [Installation](#installation)
- [Première configuration](#première-configuration)
- [Interface web](#interface-web)
- [Mise à jour du firmware (OTA)](#mise-à-jour-du-firmware-ota)
- [Code couleur de la LED](#code-couleur-de-la-led)
- [MQTT](#mqtt)
- [API HTTP](#api-http)
- [Tests](#tests)
- [Structure du projet](#structure-du-projet)
- [Dépannage](#dépannage)
- [Crédits et licence](#crédits-et-licence)

Documentation technique (architecture, machine d'états Wi-Fi, stockage) : [docs/architecture.md](docs/architecture.md).

## Fonctionnalités

- Mesure toutes les 2 s ; l'ENS160 est compensé en température et humidité par l'AHT21.
- Publication MQTT en JSON, intervalle réglable (30 s par défaut), topic personnalisable.
- Interface web responsive en français, fonctionnant hors ligne (aucune ressource externe).
- **Point d'accès de secours** `MqttAirQSensor-XXXX` avec portail captif lorsque le Wi-Fi est absent ou injoignable.
- Réglages enregistrés dans la mémoire flash (NVS) : aucun identifiant dans le code source ni dans le firmware.
- LED RGB : **dégradé continu** vert → rouge selon la qualité de l'air, codes d'état, luminosité réglable en direct.
- Reconnexion Wi-Fi et MQTT non bloquante (délai progressif), capteurs absents re-détectés automatiquement.
- Accessible par mDNS : `http://mqttairqsensor-xxxx.local`.
- **Mise à jour OTA** depuis l'interface web, avec vérification du fichier et **retour automatique** à la version précédente si la nouvelle plante au démarrage.

## Matériel et câblage

| Élément | Détail |
|---|---|
| Carte | ESP32-S3 N16R8 (16 Mo flash, 8 Mo PSRAM), USB natif, LED WS2812 intégrée sur GPIO 48 |
| Capteurs | Module combiné **ENS160 + AHT21** (I2C) — ENS160 en `0x53`, AHT21 en `0x38` |
| Alimentation | USB-C 5 V ; le module est alimenté en 3,3 V par la carte |

<p align="center"><img src="docs/wiring.svg" alt="Schéma de câblage ESP32-S3 vers module ENS160 + AHT21" width="820"></p>

| ESP32-S3 | Module ENS160 + AHT21 |
|---|---|
| 3V3 | VIN |
| GND | GND |
| GPIO 4 | SDA |
| GPIO 5 | SCL |

Les broches se changent dans [src/main.cpp](src/main.cpp) (`SDA_PIN`, `SCL_PIN`) et [src/led.h](src/led.h) (`LED_PIN`).

## Installation

### Option 1 — firmware prêt à l'emploi (sans compiler)

Télécharger `MqttAirQSensor-vX.Y.Z-factory.bin` depuis la [dernière release](https://github.com/AlexandreLuce/MqttAirQSensor/releases/latest), puis :

- **depuis le navigateur** (Chrome ou Edge) : ouvrir l'[ESP Web Flasher d'Espressif](https://espressif.github.io/esptool-js/),
  *Connect*, choisir le port de la carte, adresse **`0x0`**, sélectionner le fichier `factory.bin`, *Program* ;
- **ou en ligne de commande** :

  ```bash
  pip install esptool
  esptool.py --chip esp32s3 write_flash 0x0 MqttAirQSensor-v2.1.1-factory.bin
  ```

> L'image `factory` efface les réglages enregistrés. Pour **mettre à jour** un capteur déjà installé, utiliser
> plutôt la [mise à jour par l'interface web](#mise-à-jour-du-firmware-ota). Par USB en gardant les réglages,
> écrire `boot_app0.bin` **et** `firmware.bin` (après une mise à jour OTA, le capteur peut tourner sur la
> 2e partition ; `boot_app0.bin` le ramène sur la 1re) :
> `esptool.py --chip esp32s3 write_flash 0xe000 MqttAirQSensor-v2.1.1-boot_app0.bin 0x10000 MqttAirQSensor-v2.1.1-firmware.bin`
>
> Un capteur en **v2.0.0** n'a pas encore l'OTA : le passer une fois en v2.1.1 par USB.

Si la carte n'est pas détectée : maintenir **BOOT**, appuyer sur **RESET**, relâcher **BOOT**, puis relancer.

### Option 2 — compiler avec PlatformIO

1. Installer [VS Code](https://code.visualstudio.com/) et l'extension PlatformIO, puis cloner ce dépôt.
2. Ouvrir le dossier : la plateforme (`espressif32 @ 7.0.1`, soit Arduino-ESP32 2.0.17) et les bibliothèques s'installent automatiquement. Le projet n'est pas compatible avec Arduino-ESP32 3.x ou plus récent.
3. `PlatformIO: Upload` (ou `pio run -t upload`).

Options de compilation facultatives dans [platformio.ini](platformio.ini) (`build_flags`) : logs série (`-D DEBUG=1`),
valeurs Wi-Fi/MQTT par défaut, mot de passe du point d'accès (`-D AP_PASSWORD=\"...\"`).

## Première configuration

1. Au premier démarrage, la LED **respire en violet** : le capteur crée le réseau `MqttAirQSensor-XXXX`
   (mot de passe **`airquality`**). `XXXX` = fin de l'adresse MAC.
2. S'y connecter avec un téléphone ou un PC : la page de configuration s'ouvre (sinon `http://192.168.4.1`).
3. Onglet **Wi-Fi** : *Rechercher les réseaux*, choisir le sien, saisir le mot de passe, *Enregistrer et redémarrer*.
4. Revenir sur son réseau et ouvrir `http://mqttairqsensor-xxxx.local` (ou l'adresse IP attribuée par la box).
5. Onglet **MQTT** : adresse du broker, port, identifiants, topic, intervalle. Appliqué immédiatement.

Si le réseau configuré devient injoignable pendant 20 s, le point d'accès se rallume. Le capteur réessaie le réseau
toutes les 2 minutes tant que personne n'est connecté au point d'accès, puis éteint celui-ci une fois reconnecté.

## Interface web

| Tableau de bord | Wi-Fi | MQTT | Mobile |
|---|---|---|---|
| <img src="docs/img/ui-dash.png" alt="Tableau de bord : indice UBA, température, humidité, eCO₂ et TVOC" width="260"> | <img src="docs/img/ui-wifi.png" alt="Onglet Wi-Fi : recherche des réseaux et mot de passe" width="260"> | <img src="docs/img/ui-mqtt.png" alt="Onglet MQTT : broker, port, identifiants, topic et intervalle" width="260"> | <img src="docs/img/ui-mobile.png" alt="Interface web sur téléphone" width="150"> |

- **Tableau de bord** : jauge d'indice UBA, température, humidité, eCO₂, TVOC avec niveau, état des connexions.
- **Voyant LED** : LED virtuelle reproduisant la vraie (couleur, clignotement), curseur de **luminosité** appliqué en
  direct, valeurs R/V/B réellement envoyées à la LED, position sur le dégradé de qualité d'air.
- **Wi-Fi** : recherche des réseaux, saisie du mot de passe (vide = conserver l'actuel).
- **MQTT** : broker, port, utilisateur, mot de passe (jamais réaffiché), topic, intervalle.
- **Appareil** : informations (version, date de compilation, partition active), mise à jour du firmware, redémarrage, réinitialisation des réglages.

Chaque onglet a son adresse directe : `/#wifi`, `/#mqtt`, `/#device`.

## Mise à jour du firmware (OTA)

<p align="center"><img src="docs/img/ui-device.png" alt="Onglet Appareil : mise à jour du firmware" width="820"></p>

1. Télécharger `MqttAirQSensor-vX.Y.Z-firmware.bin` depuis la [dernière release](https://github.com/AlexandreLuce/MqttAirQSensor/releases/latest).
2. Interface web, onglet **Appareil** › *Mise à jour du firmware* › *Choisir un fichier…* › *Installer la mise à jour*.
3. La progression s'affiche ; le capteur redémarre sur la nouvelle version (environ 15 s), réglages conservés.

Sécurités :

- **Fichier vérifié avant écriture** (dans le navigateur puis sur le capteur) : application ESP32-S3, pas une image
  `factory` ni un bootloader, et présence du marqueur des firmwares MqttAirQSensor compatibles OTA. Un firmware
  d'un autre projet, ou une version sans OTA, est refusé.
- **Intégrité** : l'image (somme de contrôle et SHA-256) est vérifiée avant d'être sélectionnée au démarrage.
  Le firmware en cours n'est pas touché : la mise à jour est écrite sur l'autre partition.
- **Retour automatique** : la nouvelle version reste « en validation » pendant ses 30 premières secondes de
  fonctionnement. Si elle plante avant, le capteur redémarre sur la version précédente.

En ligne de commande :

```bash
curl -F "firmware=@MqttAirQSensor-v2.1.1-firmware.bin" http://mqttairqsensor-xxxx.local/api/update
```

## Code couleur de la LED

| LED | Signification |
|---|---|
| Vert → vert-jaune → jaune → orange → rouge (dégradé continu) | Qualité de l'air, d'excellente à malsaine |
| Couleur de qualité d'air **clignotante** | Broker MQTT configuré mais non connecté |
| Bref flash blanc | Publication MQTT |
| Cyan fixe | Préchauffage de l'ENS160 (≈ 3 min ; ≈ 1 h lors de la toute première mise en service) |
| Blanc fixe | Démarrage / attente de la première mesure |
| Bleu clignotant | Connexion au Wi-Fi |
| Violet « respirant » | Point d'accès de configuration actif |
| Rouge clignotant rapide | Capteur absent ou en erreur |
| Blanc clignotant rapide | Mise à jour du firmware en cours |

La couleur de qualité d'air suit un **indice continu de 1 à 5**, calculé à partir du **moins bon** des deux gaz :

| Indice | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| eCO₂ (ppm) | ≤ 400 | 600 | 800 | 1000 | ≥ 1500 |
| TVOC (ppb) | 0 | 65 | 220 | 660 | ≥ 2200 |

Entre deux paliers, la couleur est interpolée et chaque changement se fait en fondu d'environ 2 s.
Les teintes sont ajustées pour une LED WS2812, dont le vert domine : un jaune « écran » paraîtrait vert.

## MQTT

- Topic par défaut : `sensors/<MAC>` (adresse MAC sans `:`, par ex. `sensors/A0B1C2D3E4F5`), modifiable.
- Client ID : `<MAC>`. QoS 0, sans rétention.

```json
{
  "timestamp": "2026-01-01T12:00:00Z",
  "eco2": 450,
  "tvoc": 38,
  "aqi": 1,
  "humidity": 45.2,
  "temperature": 21.4,
  "rssi": -61,
  "validity": 0
}
```

| Champ | Unité | Description |
|---|---|---|
| `timestamp` | UTC ISO 8601 | Heure NTP de la mesure |
| `eco2` | ppm | CO₂ équivalent (ENS160) |
| `tvoc` | ppb | Composés organiques volatils totaux (ENS160) |
| `aqi` | 1 à 5 | Indice de qualité d'air UBA calculé par l'ENS160 |
| `humidity` | % HR | Humidité relative (AHT21) |
| `temperature` | °C | Température (AHT21) |
| `rssi` | dBm | Niveau du signal Wi-Fi |
| `validity` | 0 à 3 | ENS160 : 0 normal, 1 préchauffage, 2 démarrage initial, 3 invalide |

<details>
<summary>Exemple d'intégration Home Assistant</summary>

```yaml
mqtt:
  sensor:
    - name: "Salon eCO2"
      state_topic: "sensors/A0B1C2D3E4F5"
      value_template: "{{ value_json.eco2 }}"
      unit_of_measurement: "ppm"
      device_class: carbon_dioxide
    - name: "Salon TVOC"
      state_topic: "sensors/A0B1C2D3E4F5"
      value_template: "{{ value_json.tvoc }}"
      unit_of_measurement: "ppb"
    - name: "Salon température"
      state_topic: "sensors/A0B1C2D3E4F5"
      value_template: "{{ value_json.temperature }}"
      unit_of_measurement: "°C"
      device_class: temperature
    - name: "Salon humidité"
      state_topic: "sensors/A0B1C2D3E4F5"
      value_template: "{{ value_json.humidity }}"
      unit_of_measurement: "%"
      device_class: humidity
```
</details>

## API HTTP

| Méthode | Chemin | Paramètres | Rôle |
|---|---|---|---|
| GET | `/api/status` | — | Mesures, état Wi-Fi / MQTT, état et sortie de la LED |
| GET | `/api/config` | — | Réglages (les mots de passe ne sont jamais renvoyés) |
| POST | `/api/wifi` | `ssid`, `pass` | Enregistre le Wi-Fi puis redémarre (`pass` vide = conserver) |
| POST | `/api/mqtt` | `host`, `port`, `user`, `pass`, `clear_pass`, `topic`, `interval` | Applique sans redémarrer (`host` vide = MQTT désactivé) |
| POST | `/api/device` | `led_brightness` (0-255) | Luminosité de la LED |
| GET | `/api/scan` | — | Recherche Wi-Fi asynchrone (rappeler tant que `scanning` vaut `true`) |
| POST | `/api/restart` | — | Redémarrage |
| POST | `/api/reset` | — | Efface tous les réglages et redémarre en point d'accès |
| POST | `/api/update` | fichier `firmware` (multipart) | Mise à jour OTA puis redémarrage |

Les `POST` (sauf `/api/update`) attendent un formulaire `application/x-www-form-urlencoded`. Exemple :

```bash
curl -X POST --data "led_brightness=60" http://mqttairqsensor-xxxx.local/api/device
```

> L'interface n'a pas d'authentification : toute personne sur le réseau local peut modifier les réglages
> et installer un firmware. À n'utiliser que sur un réseau de confiance.

## Tests

Les tests s'exécutent **sur la carte** (framework Unity) ; la CI GitHub compile le firmware et les tests à chaque push :

```bash
pio test -e test
```

| Suite | Contenu |
|---|---|
| `test_air_quality` | Indice continu (paliers, interpolation, pire des deux gaz, NaN), arrondi de niveau, dégradé de couleur (paliers, bornes, continuité) |
| `test_firmware_image` | Vérification des fichiers OTA : en-tête ESP32-S3, refus des images factory/bootloader et autres puces, recherche du marqueur à cheval sur deux blocs |
| `test_hardware` | Présence I2C de l'AHT21 et de l'ENS160, lecture plausible, initialisation et mesure de l'ENS160 avec compensation |

## Structure du projet

```
├── src/
│   ├── main.cpp          # setup/loop, lecture des capteurs, publication
│   ├── network.cpp/.h    # Wi-Fi, point d'accès + portail captif, mDNS, MQTT
│   ├── web_server.cpp/.h # serveur HTTP et API JSON
│   ├── web_page.h        # interface web (HTML/CSS/JS embarqués)
│   ├── led.cpp/.h        # code couleur, fondu, luminosité de la LED
│   ├── ota.cpp/.h        # mise à jour OTA, validation et retour automatique
│   ├── settings.cpp/.h   # réglages persistants (NVS)
│   └── app_state.h       # état partagé, macro de log
├── lib/
│   ├── AirQuality/       # indice continu et dégradé (fonctions pures, testées)
│   ├── FirmwareImage/    # vérification des fichiers firmware OTA (testée)
│   └── Custom_AHT21/     # lecture de l'AHT21
├── test/                 # tests Unity exécutés sur la carte
├── docs/                 # schéma de câblage, architecture, captures
└── platformio.ini
```

## Dépannage

| Symptôme | Piste |
|---|---|
| LED rouge clignotant vite | Capteur non détecté : vérifier SDA/SCL et l'alimentation 3,3 V. Re-détection automatique toutes les 10 s. |
| LED cyan longtemps | Normal à la première mise en service : l'ENS160 a besoin d'environ 1 h de rodage, puis de 3 min à chaque démarrage. |
| eCO₂ bloqué à 400 ppm | Valeur plancher de l'ENS160 en air propre, ou capteur en préchauffage. |
| Page `.local` introuvable | mDNS non pris en charge par le client (certains Android) : utiliser l'adresse IP. |
| MQTT « Identifiants refusés » / « Non autorisé » | Vérifier utilisateur et mot de passe, et les ACL du broker. |
| Température trop élevée | Éloigner le module de l'ESP32 et de son régulateur, qui chauffent. |
| Mise à jour refusée | Utiliser `firmware.bin` (pas `factory.bin`) d'une version 2.1.0 ou plus récente. |
| Retour à l'ancienne version après une mise à jour | La nouvelle a planté au démarrage : le retour automatique a fonctionné. Signaler le problème. |
| Logs série | Ajouter `-D DEBUG=1` dans `build_flags`, puis moniteur série à 115200 bauds. |

## Crédits et licence

Version réécrite et étendue d'après le projet ENS160 + AHT21 de **bgramaje**.
Bibliothèques : ScioSense ENS16x, Adafruit AHTX0, Adafruit NeoPixel, PubSubClient, ArduinoJson.

Distribué sous licence [MIT](LICENSE).
