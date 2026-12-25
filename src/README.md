# src/ — núcleo C de referencia (fuente única)

Módulos portables, sin dependencias de placa, **copiados tal cual del DM-32/WAVE-X+** (misma grafía y comportamiento, mismo `Copyright (C) 2026 Manuel - EA7JRS`). Se copian entre los dos repositorios: un cambio en uno se lleva al otro. La app (Kotlin) y sat-aprs (TypeScript) validan su versión contra `../vectors`.

Sembrado (PR #1): parser/formateador APRS y capa AX.25/FX.25/IL2P.
- `aprs_fmt.c/.h` — APRS: Mic-E (estado/emergencia, grafía APRS 1.0.1), PHG/PHGR/DFS, `!DAO!`, telemetría base-91, objetos/ítems, terceros, meteo, mensajes/boletines.
- `ax25.c/.h`, `fx25.c/.h`, `il2p.c/.h`, `rs8.c/.h` — AX.25 UI, FX.25 e IL2P (Reed-Solomon).
- `fmath.c/.h` — trigonometría sin biblioteca de C; `geo.c` la necesita en una radio.
- `mini.c/.h` — memoria/cadenas para *freestanding* (no se enlaza en el test de host, que usa libc).

Sembrado (PR #2): **CW** (`cwkeyer` iámbico A/B, peso, ACS) y **DSP/filtros** (`adsp`: paso-banda CW + ZIN, notch adaptativo, reductor de ruido, SSB/AM, `dvmem` de rascar) con sus tests.

Sembrado (PR #3): **geodesia/WMM** (`geo`: distancia/rumbo haversine, locator Maidenhead, declinación WMM2025, altura solar).

**Decodificador de CW** (`cwdec`): Morse de 5 a 40 WPM con tono de 300 a 1000 Hz, y modo `cwdec_nav` para el ident de VOR / ILS (1020 ± 50 Hz, confirmado por repetición). Es la excepción a «copiado tal cual»: en WAVE-X+ el mismo código vive dentro de `src/analog.c` (2.1.15), así que un cambio se lleva a mano de uno a otro. La app y sat-aprs tienen todavía su propio decodificador, sin vectores comunes.

**Reglas de configuración** (`aprs_rules`): passcode de APRS-IS, validez del indicativo y veredicto de una ruta. Nace aquí: WAVE-X+ no lo lleva. Las versiones en Python (`wx3cfg`), TypeScript (sat-aprs) y Kotlin (app) se validan con `../vectors/rules.tsv`; el iGate compila este mismo archivo.

Pendiente de sembrar: CAT (del rotor), S-meter, astro (Celnav/Ephem, hoy en la app/plotter).
