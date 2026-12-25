# Installation

Compte une petite heure, en journée. Trois adresses sont à noter :

| Rôle | Exemple | Où la trouver |
|---|---|---|
| Relais | `192.0.2.10` | Adresse **Wi-Fi** actuelle du Shelly, celle que lit Zendure |
| Shelly | `192.0.2.20` | Adresse **par câble** du Shelly |
| Batterie | `192.0.2.30` | Adresse de la batterie sur ta box |

Réserve celles du Shelly par câble et de la batterie dans ta box, pour qu'elles ne changent pas.

## 1. Préparer le Shelly

1. Vérifie que le Shelly fonctionne avec Zendure par le **Wi-Fi**, avec une adresse fixe.
2. Branche son câble réseau et ouvre sa page par l'adresse du câble.
3. Vérifie que `http://ADRESSE_SHELLY_CABLE/rpc/EM1.GetStatus?id=0` renvoie la puissance du réseau. Sinon, essaie `id=1` ou `id=2` et reporte ce numéro dans `canal`.
4. Vérifie que `http://ADRESSE_BATTERIE/properties/report` renvoie bien des données.

Ne coupe pas encore son Wi-Fi.

## 2. Préparer ESPHome

1. Copie `esphome/relais-zendure.yaml` dans `/config/esphome/`.
2. Copie le dossier `esphome/components/relais_zendure/` dans `/config/esphome/components/`.
3. Remplace les trois adresses en haut du YAML, dans `substitutions`.
4. Ajoute les secrets, sur le modèle de `esphome/secrets.example.yaml`.

Le Device Builder d'ESPHome peut ajouter le préfixe `relais_zendure__` au nom des secrets. Les noms du YAML en tiennent compte.

## 3. Installer sur la carte

1. Compile, puis installe par USB la première fois. Les mises à jour suivantes se font par Wi-Fi.
2. **Coupe le Wi-Fi du Shelly** depuis sa page, ouverte **par l'adresse du câble**.
3. En une minute au plus, la carte prend l'adresse. Ouvre `http://ADRESSE_RELAIS/` : le relais doit être « permanent » et Zendure doit lire toutes les 5 secondes environ.

Pour revenir en arrière à tout moment, éteins la carte et rallume le Wi-Fi du Shelly.

## 4. Relier Home Assistant

1. Ajoute l'appareil ESPHome, normalement détecté tout seul.
2. Ajoute `zendure_cle` dans `/config/secrets.yaml`, avec la même valeur que sur la carte.
3. Ajoute le contenu de `homeassistant/configuration-a-ajouter.yaml` dans `configuration.yaml`, en adaptant l'adresse.
4. Copie `homeassistant/packages/zendure_surveillance.yaml` dans `/config/packages/`, adapte les deux adresses et active les packages.
5. Copie le blueprint dans `/config/blueprints/automation/`, puis crée l'automatisation. Il lui faut un capteur de couleur Tempo pour aujourd'hui et pour demain, et une prévision solaire.
6. Vérifie la configuration et redémarre Home Assistant.

`zendure_delestage.yaml` est un exemple facultatif : remplace d'abord les appareils par les tiens.

## 5. Vérifier

1. Sur la page de la carte, enregistre la clé et lance une charge de **3 minutes**.
2. La batterie doit monter vers la puissance demandée, puis revenir seule à la normale.
3. Débranche la carte : une alerte doit arriver après 3 minutes, et le vrai Shelly reprendre après 5 minutes.
4. Rebranche-la, puis lance le script « Zendure - Remettre le relais en service ».
