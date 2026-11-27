# Nightscout

> Glucosewaarden op het scherm kunnen te laat of fout zijn. Baseer er geen behandelbeslissingen op: controleer je CGM of meter.

Een glucosetegel voor je Tessera-scherm: de laatste meting van je Nightscout-site, de trendpijl, hoeveel ze veranderde
en hoe oud ze is. Op een tegel van twee cellen of meer tekent hij ook een grafiek van het laatste 1, 3 of 6 uur, met je
streefbereik als band achter de lijn.

De waarde krijgt de kleur van wat ze betekent: rood bij laag (onder 80 mg/dL of 4,4 mmol/L, tenzij je een andere grens kiest) of zeer hoog, oranje bij hoog, en de tweede regel zegt het
ook in woorden ("Laag", "Hoog"). Komt er een tijd geen nieuwe meting (standaard 15 minuten), dan wordt de waarde grijs,
verdwijnt de trendpijl en valt de leeftijd op.

## Instellen

1. Voeg in Home Assistant de integratie **Nightscout** toe (Instellingen, Apparaten en diensten, Integratie toevoegen)
   met de URL van je site en, als je site er een vraagt, de API-sleutel. Die maakt een sensor **Blood Sugar**
   (`sensor.blood_sugar`).
2. Optioneel: voor mmol/L open je de instellingen van die sensor in Home Assistant en zet je de eenheid op mmol/L. Of
   laat ze zo en kies de eenheid in de inspector van de tegel (stap 5).
3. Voeg de Nightscout-plugin in Tessera toe aan een scherm. Het scherm bouwt één keer.
4. Plaats in Indeling de tegel **Glucose** uit de groep Plugins van de bibliotheek, en kies de sensor **Blood Sugar**.
5. Kies in de inspector hoe ver de grafiek teruggaat, de eenheid, je streefbereik (in mg/dL of mmol/L: een getal onder
   30 wordt als mmol/L gelezen) en na hoeveel minuten een meting als oud telt.

## Formaten

- **1x1**: de waarde met de trendpijl, en eronder de verandering, de eenheid en de leeftijd, zoveel als past.
- **2x1 en breder**: de meting links, de grafiek rechts.
- **1x2, 2x2 en groter**: de meting bovenaan, de grafiek eronder, met de periode en "Nu" onder de grafiek als er plaats is.

## Goed om te weten

- De plugin leest alleen Home Assistant: de sensor Blood Sugar, en de laatste uren uit de eigen geschiedenis van Home
  Assistant (de recorder). Hij praat zelf met geen enkele internetdienst en heeft geen eigen sleutel nodig.
- De Nightscout-integratie van Home Assistant vraagt je site elke minuut om de nieuwste meting. De grafiek komt uit wat
  Home Assistant hoorde; vult je site laat aan (een uploader die metingen in pakketten stuurt), dan wordt de grafiek
  verschoven zodat het laatste punt op het tijdstip van de meting zelf staat, en de leeftijd op de tegel zegt hoe laat.
- Zet **Oud na** iets hoger dan de gewone vertraging van je site, zodat een meting die zoals altijd laat is gekleurd blijft.
- Nightscout geeft de verandering in mg/dL; op een tegel in mmol/L wordt ze omgerekend (1 mmol/L is 18 mg/dL).
- De grafiek houdt tot 160 punten bij: ruim genoeg voor 6 uur met een meting om de 5 minuten. Met een meting per minuut
  toont een lange grafiek het nieuwste deel.
- "Zeer laag" is onder 54 mg/dL (3,0 mmol/L) en "Zeer hoog" boven 250 mg/dL (13,9 mmol/L), de standaard van Nightscout.
