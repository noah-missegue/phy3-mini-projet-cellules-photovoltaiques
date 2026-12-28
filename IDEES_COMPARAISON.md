# Idées de comparaison

Question de départ : **combien d'énergie gagne-t-on en suivant le soleil, et est-ce que ça vaut la peine ?**

Les idées 1 à 3 forment la base et n'utilisent que les mesures du tracker. Les idées 4 à 7 sont des compléments, à choisir selon le temps disponible.

| # | Comparaison | Ce qu'il faut |
|---|---|---|
| 1 | Cellules mobiles ou fixes | Une journée de mesure |
| 2 | Gain du suivi ou énergie consommée | La même journée |
| 3 | Taille de panneaux à partir de laquelle le suivi est rentable | Les résultats de 1 et 2 |
| 4 | Gain heure par heure | La même journée |
| 5 | Journée ensoleillée ou couverte | Au moins deux journées |
| 6 | Réduire la consommation du tracker | Les résultats de 2, plus une mesure au multimètre |
| 7 | Mesure ou théorie (PVGIS) | Une journée ensoleillée et une courbe U-I |

## Notations

| Symbole | Signification | Où le lire (ligne `Total` de `mesures.csv`) |
|---|---|---|
| E_m | Énergie des 4 cellules mobiles | `Production mobile` |
| E_f | Énergie de 4 cellules fixes équivalentes | `Production fixes` (déjà multipliée par 2) |
| E_c | Énergie consommée par les servos et l'ESP32 | `Consommation` |

---

## 1. Cellules mobiles ou fixes

C'est la comparaison principale : même jour, même météo, mêmes cellules.

```
gain (%) = (E_m − E_f) / E_f × 100
```

Le résultat dépend beaucoup de l'orientation des cellules fixes. Plein sud, inclinées d'environ 35°, elles représentent une installation classique en Suisse. Posées à plat, elles produisent moins et font paraître le suivi meilleur qu'il ne l'est. Noter l'orientation choisie dans le rapport.

## 2. Gain du suivi ou énergie consommée

Le suivi n'est utile que si l'énergie **gagnée** dépasse l'énergie **consommée** :

```
bilan du suivi = (E_m − E_f) − E_c
```

- Positif : le suivi rapporte plus qu'il ne coûte.
- Négatif : des cellules fixes auraient fourni plus d'énergie utile.

> ⚠ Le « bilan net » affiché par le tracker est `E_m − E_c`. Il peut être positif alors que le suivi n'est pas rentable, car il ne tient pas compte de ce que des cellules fixes auraient produit.

Avec de si petites cellules, un bilan négatif est probable. Ce n'est pas un échec : c'est le point de départ de l'idée 3.

## 3. À partir de quelle taille le suivi devient-il rentable ?

L'énergie gagnée augmente avec la surface des panneaux. Si la consommation du tracker reste la même, il faut multiplier la surface par :

```
k = E_c / (E_m − E_f)
```

Le seuil correspond donc à `4 × k` cellules. Cela n'a de sens que si `E_m` est plus grand que `E_f`.

**Exemple avec des valeurs inventées**, à remplacer par les mesures :

| Grandeur | Calcul | Résultat |
|---|---|---|
| Énergies | E_m, E_f, E_c | 6,0 Wh, 4,5 Wh, 5,0 Wh |
| Gain du suivi | (6,0 − 4,5) / 4,5 | 33 % |
| Bilan du suivi | (6,0 − 4,5) − 5,0 | −3,5 Wh |
| Facteur k | 5,0 / (6,0 − 4,5) | 3,3 |
| Seuil de rentabilité | 4 × 3,3 | environ 14 cellules, soit 6 W crête (0,43 W par cellule) |

Dans cet exemple, le « bilan net » du tracker vaudrait +1,0 Wh, alors que le suivi fait perdre 3,5 Wh par rapport à des cellules fixes.

**Limite :** des panneaux plus grands sont plus lourds et prennent plus le vent, donc ils demandent des moteurs plus puissants. Le seuil calculé est une estimation optimiste.

**Graphique possible :** le bilan du suivi en fonction du nombre de cellules. C'est une droite, et le seuil est le point où elle coupe zéro.

## 4. Gain heure par heure

Tracer les colonnes `Production mobile` et `Production fixes` de `mesures.csv` sur le même graphique, en fonction de l'heure : c'est l'énergie par tranche de 1 minute (5 minutes dans les fichiers plus anciens).

Avec des cellules fixes plein sud, on s'attend à un gain important le matin et le soir, et faible vers midi, quand elles sont presque face au soleil.

## 5. Journée ensoleillée ou couverte

Refaire le calcul du gain pour chaque type de journée. Par temps couvert, la lumière est diffuse et vient de tout le ciel : s'orienter vers le soleil devrait apporter beaucoup moins, alors que la consommation ne change presque pas.

## 6. Réduire la consommation du tracker

La consommation vient de deux sources :

- **ESP32** : le programme suppose un courant constant de 0,10 A. Sous 5 V, cela fait 0,5 W, soit environ 4,3 Wh sur une journée de décembre (8 h 40). Mesurer le vrai courant au multimètre et le reporter dans `COURANT_ESP32_A` de [`config.h`](programmation/include/config.h).
- **Servos** : c'est le reste de `E_c`.

On peut ensuite estimer l'effet d'une amélioration sur le seuil de l'idée 3, par exemple couper le WiFi pendant la journée, mettre l'ESP32 en veille entre deux mouvements ou bouger les servos moins souvent.

## 7. Mesure ou théorie (PVGIS)

[PVGIS](https://joint-research-centre.ec.europa.eu/photovoltaic-geographical-information-system-pvgis_en) est un outil gratuit de la Commission européenne. Il donne l'irradiance heure par heure pour un plan fixe et pour un suivi 2 axes.

⚠ **Ne pas comparer directement le gain de PVGIS et le gain mesuré.** PVGIS donne l'énergie solaire *reçue*, alors que le tracker mesure l'énergie électrique dans une résistance fixe de 1 Ω. Les deux ne sont pas proportionnelles : P varie à peu près comme le carré de l'irradiance par faible soleil, et plafonne en plein soleil.

Méthode :

1. Dans l'outil « Daily radiation », entrer le lieu et le mois, puis relever l'irradiance par ciel clair pour les deux orientations.
2. À partir de la courbe U-I de la cellule, calculer la puissance attendue dans 1 Ω pour chaque irradiance.
3. Additionner sur la journée, puis comparer aux énergies mesurées.

La courbe de la manipulation 1 a été mesurée sous des lampes, avec un courant bien plus faible qu'en plein soleil. Vérifier qu'il s'agit du même modèle de cellule, et si possible refaire quelques points au soleil.

---

## Conditions pour une comparaison fiable

- **Vérifier que les cellules sont équivalentes.** Avant la mesure, placer les 6 cellules dans la même orientation et comparer leurs tensions. Un écart entre elles fausse directement le gain.
- **Mesurer chaque résistance de 1 Ω** et reporter les valeurs dans `config.h`. Une erreur de 5 % sur R donne environ 5 % d'erreur sur P.
- **Éviter les ombres** sur les cellules, mobiles et fixes, pendant toute la journée.
- **Lancer avant le lever du soleil** pour avoir une journée complète.
- **Noter à chaque mesure** la date, le lieu, la météo, ainsi que l'inclinaison et l'orientation des cellules fixes.

**Limite à citer dans le rapport :** la résistance de 1 Ω ne fait pas travailler les cellules à leur puissance maximale en permanence. Le gain mesuré est donc valable pour ce montage. Une vraie installation, dont l'onduleur cherche le point de puissance maximale, donnerait un gain différent.
