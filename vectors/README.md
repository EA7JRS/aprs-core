# vectors/ — vectores de conformidad (autoridad del ecosistema)
Juego versionado de casos, en texto para que los lea cualquier lenguaje. La meta es que todos los equipos (C, Kotlin, TypeScript) los ejecuten en su CI; quién lo hace ya está en `../docs/CONFORMANCE.md`. Un vector nuevo = un comportamiento fijado para todos.

- `locator.csv`: localizador Maidenhead, con los seis casos obligatorios de la IARU y los límites de ±180°. Lo ejecuta `test/geo_test.c`.
- `aprs.tsv`: tramas APRS y lo que hay que leer en ellas: posiciones, `!DAO!`, ambigüedad, Mic-E, objetos e ítems, mensajes y acuses, meteorología, telemetría, NMEA y terceros. El formato está en su cabecera. Lo ejecuta `test/vectors_test.c`.

## Cuestiones de conformidad abiertas (a fijar para todo el ecosistema)
- **PHGR de 5 dígitos SIN separador** (p. ej. `PHG51324Digi`): el DM-32/WAVE-X+ solo trata el 5º dígito (tasa R) como parte del PHG si le sigue separador o fin; sat-aprs lo quita siempre. Decidir la regla única y fijarla con un vector. Con separador o PHG de 4 dígitos no hay divergencia.
