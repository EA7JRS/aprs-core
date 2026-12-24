# aprs-core · núcleo único del ecosistema APRS LoRa+

Implementación **C de referencia, portable y sin hardware** de la lógica común a todos los equipos de EA7JRS (tracker, iGate, DM-32/WAVE-X+, app Android, S.A.T.-APRS+, RT-880G). **Fuente única de verdad**: los firmwares en C la usan por submódulo; la app (Kotlin) y sat-aprs (TypeScript) portan su lógica y la validan contra **los mismos vectores de prueba** de este repo.

Objetivo: que un mismo paquete/senal se decodifique **idéntico en todos los equipos**, sin divergencias.

## Qué contiene
- **APRS** (normas APRS 1.0.1/1.1/1.2): Mic-E con estado/emergencia (grafía de norma), PHG/PHGR/DFS, `!DAO!`, telemetría base-91, objetos/ítems, terceros, AX.25/KISS, reglas (New-N, dedup, boletines).
- **Filtros/DSP**: paso-banda CW + ZIN, notch adaptativo, reductor de ruido, blanker.
- **CW**: keyer iámbico A/B + decodificador.
- **CAT**: motor `rc_cat` (Icom CI-V, Yaesu texto/5 bytes, Kenwood/Elecraft, Hamlib).
- **S-meter** (escala IARU de color), geodesia/WMM, astro/propagación.

## Conformidad
Cada implementación del ecosistema ejecuta `vectors/` en su CI; un cambio no está hecho hasta pasar en los cinco. Ver `docs/CONFORMANCE.md`.

## Uso
```
make test   # compila src/ y ejecuta el SelfTest contra vectors/
```

GPL-3.0-or-later. `Copyright (C) 2026 Manuel - EA7JRS`.
