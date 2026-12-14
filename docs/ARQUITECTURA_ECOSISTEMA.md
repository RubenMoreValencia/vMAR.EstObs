# Arquitectura y límites de composición · EstObs

```mermaid
flowchart LR
    DYN["Modelo del sistema · A, B, H, Q"] --> EST["EstObs · inferencia de estado"]
    NUM["NumAlg · álgebra y descomposición"] --> EST
    SIG["Signal · muestras filtradas opcionales"] --> EST
    EST --> IDS["IdentSys · parámetros y validación"]
    EST --> CTRL["CtrlMov · usa estado estimado si el consumidor compone ambos"]
```

Las flechas son flujos conceptuales. El único enlace de compilación obligatorio de ESTOBS-H01 es NumAlg. Signal no se enlaza desde el núcleo: el consumidor puede filtrar o transformar mediciones por separado. EstObs entrega estado, covarianza, innovación, S y K; no decide acción ni parámetros del modelo.

| Componente | Responsabilidad | Relación con EstObs-H01 |
|---|---|---|
| NumAlg | Reducciones y operaciones algebraicas lineales. | Dependencia obligatoria fijada por commit. |
| Signal | Ventanas, FIR, convolución y FFT. | Preprocesamiento opcional; no estima estados. |
| EQUDIF / DinDifMBody | Modelo y dinámica del sistema. | El consumidor prepara A/B/H/Q; sin duplicar modelos ni dinámica. |
| IdentSys | Identificación de parámetros y validación fuera de ajuste. | Consumidor posterior; separado del filtrado de estado. |
| CtrlMov | Selección de tarea, referencia y ley de control. | Puede consumir una estimación mediante composición externa, sin dependencia en H01. |

Esta frontera sigue Plan Maestro D05/D09 y Directiva DEH 1.0, §11. Ninguna flecha de composición constituye por sí sola una nueva dependencia de compilación.
