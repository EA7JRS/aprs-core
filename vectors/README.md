# vectors/ — vectores de conformidad (autoridad del ecosistema)
Juego versionado de casos, en texto para que los lea cualquier lenguaje. La meta es que todos los equipos (C, Kotlin, TypeScript) los ejecuten en su CI; quién lo hace ya está en `../docs/CONFORMANCE.md`. Un vector nuevo = un comportamiento fijado para todos.

- `locator.csv`: localizador Maidenhead, con los seis casos obligatorios de la IARU y los límites de ±180°. Lo ejecuta `test/geo_test.c`.
- `aprs.tsv`: tramas APRS y lo que hay que leer en ellas: posiciones, `!DAO!`, ambigüedad, Mic-E, objetos e ítems, mensajes y acuses, meteorología, telemetría, NMEA y terceros. El formato está en su cabecera. Lo ejecuta `test/vectors_test.c`.
- `rules.tsv`: passcode de APRS-IS, validez de un indicativo y veredicto de una ruta de digipeaters. El formato está en su cabecera. Lo ejecuta `test/rules_test.c`.

## Reglas fijadas
- **PHGR** (`PHGphgdR/`, aprs.org/aprs12/probes.txt): el quinto carácter es la tasa de balizas por hora (0–9, A–Z) **solo si le sigue `/`**, que es lo que lo distingue. Sin barra es el comienzo del comentario: `PHG51324Digi` se lee «4Digi». Quien emite PHGR pone siempre la barra.
- **Rutas** (`rules.tsv`, paradigma New-N, aprs.org/fix14439.html). Cuatro niveles: vale, vale con una observación, carga la red y no funciona.
  - No funciona: `RELAY`, `WIDE`, `TRACE` y `TRACEn-N`; `WIDEn` sin saltos; `WIDEn-N` con N mayor que n; `TCPIP`, `TCPXX` o `qA?`; más de 8 digipeaters.
  - Carga la red: `WIDEn-N` con n mayor que 2, y más saltos de los que admite el medio: **3 en VHF, 2 en LoRa**.
  - Observación: justo 3 saltos en VHF, y `WIDE1-N` que no va el primero.
  - Saltos: `WIDEn-N` y los alias regionales (`SP3-3`) piden N; un indicativo o un alias, uno; `NOGATE` y `RFONLY`, ninguno.
- **Indicativo**: de 3 a 6 letras inglesas y cifras, con al menos una de cada. `NOCALL` y `N0CALL` no valen. El SSID, de 0 a 15 en AX.25 y de una o dos letras o cifras en APRS-IS y en las tramas de texto de LoRa.
- **Passcode**: sin los espacios de alrededor, en mayúsculas y sin SSID.
