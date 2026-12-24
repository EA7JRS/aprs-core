# vectors/ — vectores de conformidad (autoridad del ecosistema)
Juego versionado de casos: tramas APRS (Mic-E, DAO, base-91, PHG/PHGR/DFS, objetos/ítems, terceros), CAT, y muestras I/Q de DSP.
Todos los equipos (C, Kotlin, TypeScript) los ejecutan en su CI. Un vector nuevo = un comportamiento fijado para todos.

- `locator.csv`: localizador Maidenhead, con los seis casos obligatorios de la IARU y los límites de ±180°. Lo ejecuta `test/geo_test.c`.

## Cuestiones de conformidad abiertas (a fijar para todo el ecosistema)
- **PHGR de 5 dígitos SIN separador** (p. ej. `PHG51324Digi`): el DM-32/WAVE-X+ solo trata el 5º dígito (tasa R) como parte del PHG si le sigue separador o fin; sat-aprs lo quita siempre. Decidir la regla única y fijarla con un vector. Con separador o PHG de 4 dígitos no hay divergencia.
