# Nightscout

> Glucose values on the screen can be late or wrong. Don't base treatment decisions on them: check your CGM or meter.

A glucose tile for your Tessera screen: the latest reading from your Nightscout site, its trend arrow, how much it
changed and how old it is. On a tile of two cells or more it also draws a chart of the last 1, 3 or 6 hours, with your
target range as a band behind the line.

The value is coloured by what it means: red when it is low (under 80 mg/dL or 4.4 mmol/L, unless you set another limit) or very high, amber when it is high, and the second line says
it in words too ("Low", "High"). When no new reading came for a while (15 minutes by default) the value turns grey, the
trend arrow goes, and the age stands out instead.

## Set up

1. In Home Assistant, add the **Nightscout** integration (Settings, Devices & services, Add integration) with your
   site's URL and, if your site needs one, its API key. It makes a sensor called **Blood Sugar**
   (`sensor.blood_sugar`).
2. Optional: to read mmol/L, open that sensor's settings in Home Assistant and set its unit to mmol/L. Or leave it
   and choose the unit in the tile's inspector (step 5).
3. Add the Nightscout plugin to a screen in Tessera. The screen builds once.
4. In Layout, place the **Glucose** tile from the library's Plugins group, and choose the **Blood Sugar** sensor.
5. In the inspector, choose how far back the chart goes, the unit, your target range (in mg/dL or mmol/L: a number
   under 30 is read as mmol/L) and after how many minutes a reading counts as old.

## Sizes

- **1x1**: the value with its trend arrow, and under it the change, the unit and the age, as much as fits.
- **2x1 and wider**: the reading on the left, the chart on the right.
- **1x2, 2x2 and larger**: the reading on top, the chart under it, with its span and "Now" under the chart when there
  is room.

## Good to know

- The plugin reads only Home Assistant: the Blood Sugar sensor, and its last hours from Home Assistant's own history
  (the recorder). It talks to no internet service itself, and needs no key of its own.
- Home Assistant's Nightscout integration asks your site for the newest reading once a minute. The chart is drawn
  from what Home Assistant heard; when your site fills in late (an uploader that sends readings in batches), the chart
  is moved so its last point is at the time of the reading itself, and the age on the tile says how late it is.
- Set **Old after** to a little more than your site's usual delay, so a reading that is late as usual stays coloured.
- Nightscout gives the change in mg/dL; on a tile in mmol/L it is converted (1 mmol/L is 18 mg/dL).
- The chart keeps up to 160 points: plenty for 6 hours of readings every 5 minutes. With a reading every minute, a
  long chart shows its newest part.
- "Very low" is under 54 mg/dL (3.0 mmol/L) and "Very high" over 250 mg/dL (13.9 mmol/L), Nightscout's own defaults.
