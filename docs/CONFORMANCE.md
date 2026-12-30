# Conformidad del ecosistema
1. La lógica común vive aquí (C de referencia) con sus vectores.
2. Firmwares C: compilan los mismos ficheros de src/ (hoy copiados; submódulo cuando se decida) y pasan vectors/ en CI.
3. App (Kotlin) y sat-aprs (TypeScript): portan la lógica y ejecutan los mismos vectors/ en su CI.
4. Un cambio de norma se hace aquí primero; se propaga a todos; no se acepta hasta pasar en los cinco.
5. Grafía y convenciones de aire idénticas (p. ej. estado Mic-E APRS 1.0.1; palabra "EMERGENCY" del comentario).

## Qué ejecuta hoy cada equipo
| Equipo | `locator.csv` | `aprs.tsv` |
|---|---|---|
| aprs-core | sí | sí |
| WAVE-X+ | sí | sí |
| App Android | sí | sí, salvo ambigüedad y capacidad de mensajería |
| S.A.T.-APRS+ | sí | sí, salvo los campos meteorológicos, ambigüedad y capacidad de mensajería |
| Tracker | sí | sí |
| Display | sí | no hace falta: recibe del tracker las tramas ya leídas |

(Los «sí» de `aprs.tsv` cuentan con los PR de diciembre de 2026 de cada repositorio.)

## `rules.tsv`: passcode, indicativo y ruta
| Equipo | Estado |
|---|---|
| aprs-core | sí |
| wx3in1 (`wx3cfg` 1.2.0) | sí |
| S.A.T.-APRS+ | sí (`server/aprsReglas.ts`; lleva además la copia de `wx3cfg`) |
| App Android | sí (`AprsRules.kt`: passcode y consejo de ruta) |
| iGate | sí; compila el mismo `aprs_rules.c` (acceso a APRS-IS y nodo digipeater). Su WebUI sigue con su comprobación en JavaScript |
| Tracker | **no**: la comprobación de su WebUI (`cfgRules`) y la copia de la app (`ConfigCheck`) siguen con sus reglas, que dan por buenas `RELAY` y `WIDE2-0` |
| WAVE-X+, RT-880G | no comprueban rutas todavía |

## IL2P: nivel de corrección al emitir
Desde diciembre de 2026 se emite en el **nivel 1** («max FEC», el que Dire Wolf usa de fábrica): 16 bytes de control por bloque, que corrigen 8 bytes erróneos; el nivel 0 pone de 2 a 8 según el tamaño. Todos **leen los dos niveles** desde antes (la cabecera dice cuál), así que un equipo sin actualizar entiende a uno actualizado. Con 200 tramas y ruido: en AFSK 1200, de 80 a 166 leídas; en FSK 9600, de 82 a 174. Cuesta de 8 a 14 bytes más por trama.

| Equipo | Emite en el nivel 1 | Lee los dos |
|---|---|---|
| aprs-core | sí (`IL2P_TX_MAXFEC`) | sí |
| WAVE-X+, RT-880G | con su copia de `il2p.c` | sí |
| Tracker, iGate | sí (`IL2P::TX_MAX_FEC`; mismos bytes que Dire Wolf en 12 tramas) | sí |
| App Android | no emite IL2P | sí |
| S.A.T.-APRS+ | lo que tenga Dire Wolf (`IL2PTX`, de fábrica el nivel 1) | sí |

(Los «sí» cuentan con los PR de diciembre de 2026 de cada repositorio.)

## Arreglo de bits de AX.25
`ax25.c` prueba a arreglar uno o dos bits de una trama con el CRC mal. Si el demodulador dice lo seguro que fue cada tono (`ax25_rx_bitq`), solo prueba los dudosos: un tono, o dos. Con bits sin calidad (`ax25_rx_bit`) prueba todos, uno o dos seguidos. En FSK (G3RUH) no se usa (`nofix`). Es el de WAVE-X+ 2.1.24; la RT-880G lo lleva en sus copias.

## APRS en HF: plan de canales (`hf_aprs`)
Tabla única de frecuencias de HF APRS y la relación dial↔centro↔tonos (`src/hf_aprs.*`, `vectors/hf_aprs.tsv`, [`docs/HF_APRS.md`](HF_APRS.md)). El centro de RF es fijo por banda; el dial = centro − media de los tonos (USB). 30 m (10.1476 USB) es el canal principal; 40/20 m establecidos; 17-10 m experimentales; 10 m FM 1200 bd. Nace aquí; se propaga a los equipos con RX/TX de HF.

| Equipo | Estado |
|---|---|
| aprs-core | sí (tabla + vectores, fuente de verdad) |
| RT-880G | pendiente: tiene RX de HF (SI4732); candidato a memorias y, más adelante, módem APRS 300 bd USB |
| WAVE-X+ (DM-32) | pendiente (solo como memorias/referencia; su front-end es VHF/UHF, no recibe HF de forma útil) |
| App Android / tracker LoRa+ | pendiente (referencia; posible decodificador por SDR) |
| S.A.T.-APRS+ | pendiente (referencia; recepción por SDR/direwolf) |

(Las frecuencias de 17-10 m son de uso común pero no están en la fuente europea autorizada: a verificar en el aire.)
