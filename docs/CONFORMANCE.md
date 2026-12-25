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
