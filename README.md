# aprs-core · núcleo único del ecosistema APRS LoRa+

Implementación **C de referencia, portable y sin hardware** de la lógica común a todos los equipos de EA7JRS (tracker, iGate, DM-32/WAVE-X+, app Android, S.A.T.-APRS+, RT-880G). Los módulos son los mismos ficheros que lleva WAVE-X+; hoy se copian, ningún firmware usa todavía este repositorio como submódulo. La app (Kotlin) y sat-aprs (TypeScript) tienen su propia versión, y los **vectores de prueba** de este repositorio son lo que las hace iguales.

Objetivo: que un mismo paquete/senal se decodifique **idéntico en todos los equipos**, sin divergencias.

## Qué contiene
- **APRS** (normas APRS 1.0.1/1.1/1.2): Mic-E con estado/emergencia (grafía de norma), PHG/PHGR/DFS, `!DAO!`, telemetría base-91, objetos/ítems, terceros, AX.25/KISS, reglas (New-N, dedup, boletines).
- **Reglas de configuración** (`aprs_rules`): passcode de APRS-IS, si un indicativo vale y qué pide una ruta de digipeaters (paradigma New-N), con un límite de saltos para VHF y otro para LoRa.
- **Filtros/DSP**: paso-banda CW + ZIN, notch adaptativo, reductor de ruido, blanker.
- **CW**: manipulador iámbico A/B, vertical y con ACS; decodificador de Morse (5 a 40 WPM) y del ident de VOR / ILS.
- **Geodesia**: distancia, rumbo, localizador, declinación WMM2025 y altura del Sol.
- **APRS en HF** (`hf_aprs`): plan de canales de HF (40/30/20 m establecidos, 17-10 m experimentales, 10 m FM) y la relación dial↔centro↔tonos (el dial es el centro de RF menos la media del par de tonos en USB), con vectores de conformidad. Ver [`docs/HF_APRS.md`](docs/HF_APRS.md).

Pendiente de traer: CAT (`rc_cat`, del rotor), S-meter y astronomía.

## Conformidad
La regla es que cada implementación ejecute `vectors/` en su CI y que un cambio no esté hecho hasta pasar en todas. Qué ejecuta hoy cada una está en `docs/CONFORMANCE.md`.

## Uso
```
make test     # compila src/ y ejecuta las pruebas y los vectores
make seguro   # lo mismo con vigilancia de memoria y desbordamientos, más tramas dañadas al azar, con char con y sin signo
make enlace   # todos los módulos enlazan en un ARM sin biblioteca de C (necesita arm-none-eabi-gcc)
```

GPL-3.0-or-later. `Copyright (C) 2026 Manuel - EA7JRS`.
