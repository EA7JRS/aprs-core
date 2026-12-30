<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# APRS en HF — plan canónico del ecosistema

Tabla única para **todos** los equipos (tracker, iGate, DM-32/WAVE-X+, app, S.A.T.-APRS+,
RT-880G). El código y los vectores están en `src/hf_aprs.*` y `vectors/hf_aprs.tsv`; esta
página es la versión legible. **Objetivo: un mismo número en todos los sistemas.**

## Cómo funciona en HF

En HF, APRS es AX.25 a **300 baudios** sobre **banda lateral superior (USB)** con AFSK de
desplazamiento 200 Hz. La **frecuencia de dial** (portadora suprimida que marca el equipo)
no es el centro de RF: queda por debajo según los **tonos** del TNC/software:

```
dial = centro_RF − (tono_bajo + tono_alto) / 2      (USB)
dial = centro_RF + (tono_bajo + tono_alto) / 2      (LSB)
```

- Tonos **1600/1800 Hz** → media **1700 Hz** (los que usan DireWolf/SoundModem en HF).
- Tonos **2100/2300 Hz** → media **2200 Hz**.

El **centro de RF es fijo por banda**; el dial cambia con los tonos. Por eso la tabla guarda
el **centro** y el dial se calcula (`hf_aprs_dial_hz`).

## Canales

| Banda | Centro RF (kHz) | Dial USB 1600/1800 (kHz) | Baud | Estado |
|---|---|---|---|---|
| 40 m | 7049,3 | 7047,6 | 300 | Establecido (sobre todo Europa, junto al RPR) |
| **30 m** | **10149,3** | **10147,6** | 300 | **Canal principal de HF APRS** |
| 20 m | 14101,3 | 14099,6 | 300 | Establecido (dial 14.0996 USB = **14.103 LSB**) |
| 17 m | 18106,0 | 18104,3 | 300 | Experimental |
| 15 m | 21106,0 | 21104,3 | 300 | Experimental |
| 12 m | 24926,0 | 24924,3 | 300 | Experimental |
| 10 m | 28120,0 | 28118,3 | 300 | Experimental |
| 10 m FM | 29250,0 | — (FM) | 1200 | FM Bell 202, móviles en apertura |

- **30 m** es donde está casi todo el tráfico y la mayoría de los iGates permanentes; **20 m**
  es el segundo. **17-10 m** son experimentales y con poco tráfico: dependen de la propagación
  y hay poca puerta de enlace escuchando.
- Para los tonos **2100/2300**, resta 2200 Hz en vez de 1700 (p. ej. 30 m → dial 10147,1 kHz).

### La trampa de 30 m (misma señal, dos diales)

El mismo canal de 30 m se da de dos formas que **son la misma señal de RF**:
- **Tradicional**: dial **10,151 MHz en LSB** — los tonos de 300 bd quedan por debajo del dial,
  así que la RF real cae en 10,1492-10,1494 MHz, dentro de la banda.
- **Moderna**: dial **10,1476 MHz en USB** — la misma señal, más cómoda para los equipos y
  los módems de tarjeta de sonido que usan USB para datos.
- **No** sintonices 10,151 en USB: pondría los tonos por encima del dial, fuera del borde de banda.

**Robust Packet Radio (RPR)** (OFDM, el APRS HF moderno) va junto al canal de 300 bd:
**10,1473 MHz USB** en 30 m, **7,0473 USB** en 40 m y **14,1033** en 20 m. El firmware de este
ecosistema recibe **AFSK a 300 bd**, no RPR; estas frecuencias son informativas.

## Notas de operación (IARU Región 1 / España)

- **Modo**: USB (DIG-U) en todas las bandas de HF; el 10 m FM es la excepción (29,250 MHz, FM).
- **Ancho de banda**: en los segmentos estrechos de 17 m (18,100-18,109) y 12 m (24,915-24,929)
  mantén la emisión digital **≤ 500 Hz** para no interferir con otros modos estrechos (plan de
  bandas de la URE / IARU R1).
- **Segmentos digitales**: respeta el segmento de datos de cada banda (p. ej. 21,070-21,110 en
  15 m).
- **iGates**: la mayoría escucha en **30 m** (y algo en 20 m). En 17-10 m hay pocas estaciones
  recibiendo de forma continua.
- **Intervalo de baliza**: el canal HF es lento (300 bd) y propenso a colisiones. Fijo:
  **15-30 min**. Móvil: SmartBeaconing conservador.

## Fuentes

- aprs.net.au/hf (pares europeos) y aprs.org (AFRS / freq spec).
- 30 m: dial 10,1476 MHz USB con tonos 1600/1800 es el valor de referencia habitual.
- Las frecuencias de 17-10 m no están en la fuente europea autorizada; son las de uso común,
  calculadas con la misma fórmula (centro − 1,7 kHz), y deben confirmarse en el aire.
