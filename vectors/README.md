# vectors/ — vectores de conformidad (autoridad del ecosistema)
Juego versionado de casos, en texto para que los lea cualquier lenguaje. La meta es que todos los equipos (C, Kotlin, TypeScript) los ejecuten en su CI; quién lo hace ya está en `../docs/CONFORMANCE.md`. Un vector nuevo = un comportamiento fijado para todos.

- `locator.csv`: localizador Maidenhead, con los seis casos obligatorios de la IARU y los límites de ±180°. Lo ejecuta `test/geo_test.c`.
- `aprs.tsv`: tramas APRS y lo que hay que leer en ellas: posiciones, `!DAO!`, ambigüedad, Mic-E, objetos e ítems, mensajes y acuses, meteorología, telemetría, NMEA y terceros. El formato está en su cabecera. Lo ejecuta `test/vectors_test.c`.

## Reglas fijadas
- **PHGR** (`PHGphgdR/`, aprs.org/aprs12/probes.txt): el quinto carácter es la tasa de balizas por hora (0–9, A–Z) **solo si le sigue `/`**, que es lo que lo distingue. Sin barra es el comienzo del comentario: `PHG51324Digi` se lee «4Digi». Quien emite PHGR pone siempre la barra.
