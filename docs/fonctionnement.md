# Comment ça marche

## Le principe

Zendure interroge le Shelly à une adresse fixe, toutes les 5 secondes environ (`GET /rpc/Shelly.GetStatus`), puis règle la batterie pour ramener la puissance du réseau à 0 W. Il lit l'appareil qui répond à cette adresse, quel qu'il soit. Les essais qui expliquent ce rythme sont décrits dans [Pourquoi une lecture toutes les 5 secondes ?](rythme-de-lecture.md)

On coupe donc le Wi-Fi du vrai Shelly, qui reste joignable par son câble réseau, et l'ESP32 prend son adresse Wi-Fi. À chaque demande de Zendure, il interroge le vrai Shelly et renvoie sa réponse.

## Le calcul pendant une charge

Zendure cherche toujours à ramener à 0 la puissance qu'il voit. On lui montre donc l'écart avec ce que l'on veut :

```
valeur montrée = min( réseau , max( batterie − demandée , réseau − maximum ) )
```

- `réseau` : puissance mesurée par le Shelly (positive quand la maison achète).
- `batterie` : puissance actuelle de la batterie (positive en charge).
- `demandée` : puissance de charge voulue. Elle passe à 0 quand le niveau est atteint, ce qui garde la batterie pleine.
- `maximum` : puissance totale à ne pas dépasser au compteur.

Exemples, avec 2000 W demandés et 9000 W au maximum :

| Réseau | Batterie | Montré à Zendure | Effet |
|---|---|---|---|
| 500 W | 0 W | −2000 W | Zendure voit un surplus et commence à charger |
| 2500 W | +2000 W | 0 W | Équilibre : la charge reste à 2000 W |
| 9800 W | +2000 W | +800 W | La charge baisse de 800 W |

Le décalage n'est jamais positif : la carte ne peut pas pousser la batterie à se décharger plus qu'en temps normal.

## Quand le décalage s'arrête

La vraie mesure est transmise sans modification si :

- aucune charge n'est demandée, ou la durée est écoulée ;
- la batterie ne répond plus à la carte depuis 15 secondes ;
- une coupure de courant est détectée.

Si le Shelly ne répond pas, la carte renvoie une erreur 503 au lieu d'une ancienne valeur.

## Détecter une coupure

Pendant une coupure, le courant au compteur tombe presque à 0. La carte la signale après 3 mesures de suite sous 0,15 A, et signale le retour après 3 mesures au-dessus de 0,3 A. Ces seuils, dans `calcul.h`, dépendent de l'installation. Vérifie que ton courant normal reste nettement au-dessus de 0,3 A, même quand la puissance est proche de 0 W.

## L'adresse du relais

Avant de prendre l'adresse, la carte vérifie par ARP que personne ne l'utilise. Si le vrai Shelly est encore là, elle refuse, affiche l'adresse matérielle de l'appareil et réessaie toutes les 30 secondes.

## Ce qui n'est pas transmis

Seules quelques méthodes de lecture du Shelly sont autorisées. Aucune commande ne passe, et les demandes contenant `ident`, qui feraient renvoyer la clé cloud du Shelly, sont refusées ou nettoyées.
