# Nightscout

> Los valores de glucosa en la pantalla pueden llegar tarde o ser erróneos. No tomes decisiones de tratamiento basándote en ellos: comprueba tu MCG o glucómetro.

Un mosaico de glucosa para tu pantalla Tessera: la última lectura de tu sitio Nightscout, su flecha de tendencia,
cuánto cambió y su antigüedad. En un mosaico de dos celdas o más también dibuja un gráfico de la última 1, 3 o 6 horas,
con tu rango objetivo como una banda detrás de la línea.

El valor toma el color de lo que significa: rojo cuando está bajo (menos de 80 mg/dL o 4,4 mmol/L, salvo que elijas otro límite) o muy alto, naranja cuando está alto, y la segunda
línea también lo dice con palabras («Bajo», «Alto»). Si no llega una lectura nueva durante un rato (15 minutos por
defecto), el valor se vuelve gris, la flecha desaparece y la antigüedad destaca.

## Configuración

1. En Home Assistant, añade la integración **Nightscout** (Ajustes, Dispositivos y servicios, Añadir integración) con
   la URL de tu sitio y, si tu sitio la pide, su clave de API. Crea un sensor **Blood Sugar** (`sensor.blood_sugar`).
2. Opcional: para leer mmol/L, abre los ajustes de ese sensor en Home Assistant y pon su unidad en mmol/L. O déjala y
   elige la unidad en el inspector del mosaico (paso 5).
3. Añade el plugin Nightscout a una pantalla en Tessera. La pantalla se compila una vez.
4. En Diseño, coloca el mosaico **Glucosa** del grupo Plugins de la biblioteca y elige el sensor **Blood Sugar**.
5. En el inspector, elige hasta cuándo llega el gráfico, la unidad, tu rango objetivo (en mg/dL o mmol/L: un número
   menor que 30 se lee como mmol/L) y tras cuántos minutos una lectura cuenta como antigua.

## Tamaños

- **1x1**: el valor con su flecha y, debajo, el cambio, la unidad y la antigüedad, tanto como quepa.
- **2x1 y más ancho**: la lectura a la izquierda, el gráfico a la derecha.
- **1x2, 2x2 y más grande**: la lectura arriba, el gráfico debajo, con su duración y «Ahora» bajo el gráfico si hay sitio.

## Conviene saber

- El plugin solo lee Home Assistant: el sensor Blood Sugar y sus últimas horas del historial de Home Assistant (el
  registrador). No habla con ningún servicio de internet por sí mismo y no necesita clave propia.
- La integración Nightscout de Home Assistant pide a tu sitio la lectura más reciente cada minuto. El gráfico sale de
  lo que Home Assistant recibió; si tu sitio se rellena con retraso (un cargador que envía lecturas por lotes), el
  gráfico se desplaza para que su último punto quede a la hora de la propia lectura, y la antigüedad en el mosaico dice
  cuánto retraso hay.
- Pon **Antigua después de** un poco por encima del retraso habitual de tu sitio, para que una lectura con el retraso
  de siempre siga en color.
- Nightscout da el cambio en mg/dL; en un mosaico en mmol/L se convierte (1 mmol/L son 18 mg/dL).
- El gráfico guarda hasta 160 puntos: suficiente para 6 horas de lecturas cada 5 minutos. Con una lectura por minuto,
  un gráfico largo muestra su parte más reciente.
- «Muy bajo» es menos de 54 mg/dL (3,0 mmol/L) y «Muy alto» más de 250 mg/dL (13,9 mmol/L), los valores por defecto
  de Nightscout.
