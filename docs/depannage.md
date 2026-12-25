# Dépannage

Commence par le capteur **Diagnostic** de Home Assistant ou par la page de la carte. Avant de redémarrer la carte, copie `/journal` : il s'efface au redémarrage.

| Diagnostic | Signification | Quoi faire |
|---|---|---|
| `ok` | Tout fonctionne | Rien |
| `Zendure ne lit plus` | Aucune lecture depuis 90 s | Vérifier dans l'application que le compteur choisi est bien le Shelly |
| `Shelly muet` | Le vrai Shelly ne répond pas | Vérifier son câble et son adresse |
| `batterie muette` | L'API locale ne répond pas | Vérifier l'adresse de la batterie |
| `relais arrêté` | La carte n'a pas pris l'adresse | Vérifier que le Wi-Fi du Shelly est coupé |
| `carte absente` | Home Assistant ne joint plus la carte | Vérifier l'alimentation et le Wi-Fi |

**La charge est lancée mais la batterie ne bouge pas.** Zendure ne lit probablement pas le relais. Sur la page, il doit lire toutes les 5 secondes environ.

**« Refusé, adresse prise par l'appareil … »** Un autre appareil utilise l'adresse, en général le Wi-Fi du vrai Shelly. Coupe-le : la carte réessaie toutes les 30 secondes.

**Des creux ou des réponses lentes.** Regarde le signal Wi-Fi : au-dessous de −75 dBm, rapproche la carte de la box.

**« Alimentation trop faible » au démarrage.** Change le chargeur ou le câble.

**La batterie ne fournit rien alors que la maison consomme.** Vérifie le niveau minimum de décharge dans l'application Zendure.

**La carte ne répond plus après « Redémarrer en mode sans échec ».** C'est normal, le relais n'y démarre pas. Débranche et rebranche la carte.

**Une mise à jour de Zendure a tout changé.** Éteins la carte et rallume le Wi-Fi du Shelly : tu retrouves le fonctionnement d'origine.
