# Nightscout

> Les valeurs de glycémie à l'écran peuvent être en retard ou fausses. Ne prenez pas de décision de traitement sur cette base : vérifiez votre CGM ou votre lecteur.

Une tuile de glycémie pour votre écran Tessera : la dernière mesure de votre site Nightscout, sa flèche de tendance, sa
variation et son âge. Sur une tuile de deux cases ou plus, elle dessine aussi un graphique de la dernière heure ou des
3 ou 6 dernières heures, avec votre plage cible en bande derrière la courbe.

La valeur prend la couleur de ce qu'elle signifie : rouge quand elle est basse (sous 80 mg/dL ou 4,4 mmol/L, sauf si vous choisissez une autre limite) ou très haute, orange quand elle est
haute, et la deuxième ligne le dit aussi en mots (« Bas », « Haut »). Sans nouvelle mesure pendant un moment (15 minutes
par défaut), la valeur devient grise, la flèche disparaît et l'âge ressort.

## Mise en place

1. Dans Home Assistant, ajoutez l'intégration **Nightscout** (Paramètres, Appareils et services, Ajouter une
   intégration) avec l'URL de votre site et, si votre site en demande une, sa clé d'API. Elle crée un capteur
   **Blood Sugar** (`sensor.blood_sugar`).
2. Facultatif : pour lire des mmol/L, ouvrez les réglages de ce capteur dans Home Assistant et choisissez l'unité
   mmol/L. Ou laissez-la et choisissez l'unité dans l'inspecteur de la tuile (étape 5).
3. Ajoutez le plugin Nightscout à un écran dans Tessera. L'écran se compile une fois.
4. Dans Disposition, placez la tuile **Glycémie** du groupe Plugins de la bibliothèque, et choisissez le capteur
   **Blood Sugar**.
5. Dans l'inspecteur, choisissez jusqu'où remonte le graphique, l'unité, votre plage cible (en mg/dL ou mmol/L : un
   nombre inférieur à 30 est lu en mmol/L) et après combien de minutes une mesure est ancienne.

## Tailles

- **1x1** : la valeur avec sa flèche, et dessous la variation, l'unité et l'âge, autant que la place le permet.
- **2x1 et plus large** : la mesure à gauche, le graphique à droite.
- **1x2, 2x2 et plus grand** : la mesure en haut, le graphique dessous, avec sa durée et « Maintenant » sous le
  graphique quand il y a la place.

## Bon à savoir

- Le plugin ne lit que Home Assistant : le capteur Blood Sugar, et ses dernières heures dans l'historique de Home
  Assistant (l'enregistreur). Il ne contacte lui-même aucun service internet et n'a besoin d'aucune clé.
- L'intégration Nightscout de Home Assistant demande la dernière mesure à votre site chaque minute. Le graphique vient
  de ce que Home Assistant a reçu ; si votre site se remplit en retard (un envoi des mesures par lots), le graphique est
  décalé pour que son dernier point soit à l'heure de la mesure elle-même, et l'âge sur la tuile indique le retard.
- Réglez **Ancienne après** un peu au-delà du retard habituel de votre site, pour qu'une mesure en retard comme
  d'habitude reste en couleur.
- Nightscout donne la variation en mg/dL ; sur une tuile en mmol/L elle est convertie (1 mmol/L vaut 18 mg/dL).
- Le graphique garde jusqu'à 160 points : assez pour 6 heures de mesures toutes les 5 minutes. Avec une mesure par
  minute, un long graphique montre sa partie la plus récente.
- « Très bas » est sous 54 mg/dL (3,0 mmol/L) et « Très haut » au-dessus de 250 mg/dL (13,9 mmol/L), les valeurs par
  défaut de Nightscout.
