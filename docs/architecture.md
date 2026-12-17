# Architecture de MqttAirQSensor

Ce document décrit le fonctionnement interne du firmware, pour qui veut le modifier.

## Vue d'ensemble

```mermaid
flowchart LR
    subgraph Capteurs["Module I2C"]
        AHT["AHT21<br/>température · humidité"]
        ENS["ENS160<br/>eCO₂ · TVOC · IQA"]
    end

    subgraph ESP["ESP32-S3"]
        MAIN["main.cpp<br/>lecture toutes les 2 s"]
        STATE[("AppState<br/>dernières mesures")]
        AQ["lib/AirQuality<br/>indice continu + dégradé"]
        LED["led.cpp<br/>code couleur, fondu"]
        NET["network.cpp<br/>Wi-Fi · AP · mDNS · MQTT"]
        WEB["web_server.cpp<br/>page + API JSON"]
        NVS[("settings.cpp<br/>NVS")]
    end

    AHT -- "T, HR" --> MAIN
    MAIN -- "compensation T/HR" --> ENS
    ENS -- "eCO₂, TVOC, IQA" --> MAIN
    MAIN --> STATE
    STATE --> AQ --> LED --> WS["LED WS2812<br/>GPIO 48"]
    STATE --> WEB
    MAIN -- "JSON" --> NET --> BROKER[("Broker MQTT")]
    NVS <--> WEB
    NVS --> NET
    NVS --> LED
    WEB <--> NAV["Navigateur"]
```

La boucle principale (`loop()`) ne bloque jamais : chaque module avance d'un pas à chaque passage (`netLoop`,
`webLoop`, lecture des capteurs cadencée, `ledUpdate`). Le serveur web reste donc réactif même si le broker MQTT
ou le Wi-Fi sont absents.

## Machine d'états Wi-Fi

```mermaid
stateDiagram-v2
    [*] --> Connexion: SSID enregistré
    [*] --> PointAcces: aucun SSID
    Connexion --> Connecte: connecté
    Connexion --> PointAcces: échec après 20 s
    Connecte --> Connexion: connexion perdue
    Connecte --> Connecte: AP coupé 60 s après reconnexion (si aucun client)
    PointAcces --> Connexion: toutes les 2 min, si aucun client sur l'AP

    state "Connexion (STA, LED bleue clignotante)" as Connexion
    state "Connecté (STA)" as Connecte
    state "Point d'accès + portail captif (LED violette)" as PointAcces
```

- Le point d'accès fonctionne en mode `WIFI_AP_STA` : le capteur continue à mesurer et peut retenter le réseau
  configuré sans couper l'AP.
- Les tentatives sont suspendues tant qu'un client est connecté au point d'accès : une tentative fait changer
  la radio de canal et perturberait la configuration en cours.
- Portail captif : un serveur DNS répond l'adresse de l'AP pour tous les noms, et toute requête HTTP vers un autre
  hôte est redirigée vers `http://192.168.4.1/`. Les tests de connectivité d'Android, iOS et Windows ouvrent
  ainsi la page automatiquement.

## MQTT

- Connexion non bloquante, avec délai progressif entre les tentatives : 10 s, 20 s, 40 s, puis 60 s maximum.
  Il revient à 5 s après une connexion réussie ou un changement de réglages.
- `setSocketTimeout(5)` limite la durée d'une tentative vers un broker injoignable.
- Publication dès la première mesure valide, puis tous les `publishInterval` secondes.
- Les réglages MQTT s'appliquent à chaud via `netMqttApplySettings()`.

## Mesures

| Étape | Détail |
|---|---|
| AHT21 | Lu toutes les 2 s. Un échec de lecture marque le capteur absent. |
| Compensation | T et HR convertis au format brut de l'ENS160 (`Ens16x_CalcTempInFromCelsius`, `Ens16x_CalcRhIn`) et écrits avant chaque lecture. |
| ENS160 | Mode standard (une mesure par seconde). Lecture non bloquante via `update()` + `hasNewData()`. 5 erreurs consécutives marquent le capteur absent. |
| Re-détection | Un capteur absent est ré-initialisé toutes les 10 s. |
| Validité | Bits VALIDITY du registre d'état : 0 normal, 1 préchauffage, 2 démarrage initial, 3 invalide. |

## LED

1. `ledState()` choisit la couleur cible et le mode (fixe, clignotant, respiration) selon l'ordre de priorité :
   point d'accès → connexion Wi-Fi → erreur capteur → attente de mesure → préchauffage → qualité d'air.
2. En qualité d'air, la couleur vient de `AirQuality::gradientColor(score)`, interpolée entre 5 couleurs.
3. `ledUpdate()` (environ 60 Hz) fait glisser la couleur affichée vers la cible (filtre du 1er ordre, τ = 600 ms),
   applique le mode puis la luminosité, et n'écrit sur la LED que si la valeur change.
4. `ledOutputColor()` expose la valeur réellement envoyée, affichée par l'interface web.

## Réglages persistants (NVS, espace `mqttairq`)

| Clé | Type | Défaut | Rôle |
|---|---|---|---|
| `wifi_ssid` | chaîne | `DEFAULT_WIFI_SSID` (vide) | Réseau Wi-Fi |
| `wifi_pass` | chaîne | `DEFAULT_WIFI_PASSWORD` (vide) | Mot de passe Wi-Fi |
| `mqtt_host` | chaîne | `DEFAULT_MQTT_HOST` (vide = désactivé) | Broker |
| `mqtt_port` | uint16 | 1883 | Port |
| `mqtt_user` | chaîne | vide | Utilisateur |
| `mqtt_pass` | chaîne | vide | Mot de passe |
| `mqtt_topic` | chaîne | vide = `sensors/<MAC>` | Topic |
| `pub_interval` | uint16 | 30 | Intervalle de publication (s), minimum 5 |
| `led_bright` | uint8 | 20 | Luminosité de la LED (0 à 255) |

Les valeurs `DEFAULT_*` se définissent à la compilation (`build_flags`) et ne servent que tant que la clé n'existe
pas en NVS. Les mots de passe ne sont jamais renvoyés par l'API.

## Mémoire flash (table `default_16MB.csv`)

| Adresse | Contenu |
|---|---|
| `0x0` | bootloader |
| `0x8000` | table de partitions |
| `0x9000` | NVS (réglages) |
| `0xE000` | otadata (`boot_app0.bin`) |
| `0x10000` | application (`firmware.bin`) |

L'image `factory.bin` de la release couvre de `0x0` à la fin de l'application, NVS compris : elle remet donc les
réglages à zéro. `firmware.bin` seul, écrit en `0x10000`, les conserve.
