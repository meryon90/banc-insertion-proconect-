# Banc d'insertion PROCONECT : IHM et tests unitaires

Code écrit pendant mon stage de 3e année (ETN, Polytech Nantes) chez PROCONECT, du 22 juin au 28 août 2026.

Le banc insère et retire des connecteurs en boucle avec un vérin pneumatique, et vérifie que les efforts restent dans les plages de la norme ISO 461-1. J'ai remplacé la commande d'origine (Raspberry Pi Zero 2W, sans interface) par une Arduino GIGA R1 WiFi avec le Giga Display Shield (écran tactile 800×480).

## Contenu

`test_unitaires/` : un sketch par sous-système, validé seul avant l'intégration.

| Dossier | Ce qui est testé |
| --- | --- |
| `capteur_de_force/` | Capteur en S 100 kg lu par un HX711 : lecture, calibration, hystérésis, affichage |
| `capteur_fin_de_course/` | Modélisation des fins de course, puis capteurs ILS sur les anneaux du vérin |
| `verin_1FC/` | Commande du vérin avec une fin de course |
| `test_relais/` | Commande d'un relais |
| `pression/` | Appuis sur l'écran tactile (appui long, navigation entre menus) |
| `compteur/` | Comptage d'appuis sur un bouton |
| `test_usb/` | Écriture sur clé USB |
| `wifi/`, `envoi_wifi/` | Connexion Wi-Fi et petit serveur HTTP |
| `test_bi_processeur/` | Essai de répartition entre les cœurs M7 et M4 |

`test_affichage/IHM/` : les versions successives de l'IHM.

- `test_1` à `test_6` et `test_7_M4` / `Dual_processor/test_7_M7` : affichage avec ArduinoGraphics (LVGL apparaît dans `test_6`), puis essai sur les deux cœurs. Cette piste a été abandonnée : l'affichage faisait perdre les interruptions des fins de course, et la version bi-cœur provoquait des déconnexions aléatoires.
- `lvgl/test_8` à `lvgl/test_16` : passage à LVGL 8.3.11. `test_16` est la dernière version.

## Version finale (`lvgl/test_16`)

![Machine à états](docs/machine_a_etats.png)

Source draw.io et PDF dans `docs/`.

- Machine à 8 états : ETEINT, ARMEMENT, RECALAGE, IDLE, AVANCE, RECULE, PAUSE, ERREUR, plus un mode manuel.
- Erreurs gérées : timeout en insertion, timeout en désinsertion, ILS incohérent au recalage. Acquittement depuis l'écran d'erreur.
- Mesures stockées en SDRAM pendant le test, puis export CSV sur clé USB avec vérification de la taille du fichier.
- Non fait : envoi des données sur le serveur réseau et capture de photos (les options existent dans l'IHM, sans code derrière), arrêt sur effort hors plage (`ERR_FORCE_HORS_BORNE` est défini mais jamais levé).

## Utilisation

Ouvrir un sketch dans l'IDE Arduino avec la carte Arduino GIGA R1 WiFi. Bibliothèques : LVGL 8.3.11, Arduino_H7_Video, Arduino_GigaDisplayTouch, HX711, RTClib.

Pour les sketches Wi-Fi, copier `arduino_secrets.example.h` en `arduino_secrets.h` dans le même dossier et renseigner le réseau. Ce fichier n'est pas suivi par Git.

Les schémas électriques et le rapport de stage appartiennent à PROCONECT et ne sont pas dans ce dépôt.
