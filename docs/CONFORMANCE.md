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
| WAVE-X+ | sí | con el PR de esta misma revisión |
| App Android | sí | falta |
| S.A.T.-APRS+ | sí | falta |
| Tracker, Display | sí | falta |
