# Conformidad del ecosistema
1. La lógica común vive aquí (C de referencia) con sus vectores.
2. Firmwares C: submódulo de aprs-core; compilan src/ y pasan vectors/ en CI.
3. App (Kotlin) y sat-aprs (TypeScript): portan la lógica y ejecutan los mismos vectors/ en su CI.
4. Un cambio de norma se hace aquí primero; se propaga a todos; no se acepta hasta pasar en los cinco.
5. Grafía y convenciones de aire idénticas (p. ej. estado Mic-E APRS 1.0.1; palabra "EMERGENCY" del comentario).
