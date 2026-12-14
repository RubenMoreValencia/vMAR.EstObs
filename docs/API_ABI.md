# API / ABI de ESTOBS-H01

## API normativa

Header: `include/vmar_estobs/estobs.h`. CMake: `vmar::estobs`. Lenguaje: C23. La biblioteca es un consumidor de `vmar::vmar_numalg` fijado en `docs/dependencies.lock`.

| Símbolo | Función |
|---|---|
| `vmar_estobs_workspace_required` | Consulta memoria real y workspace de índices del paso Kalman. |
| `vmar_estobs_kalman_discrete_step` | Un paso lineal discreto de predicción y actualización. |
| `vmar_estobs_observability_workspace_required` | Consulta memoria para el rango de observabilidad finita. |
| `vmar_estobs_observability_rank` | Rango LTI discreto y valores singulares del horizonte `nx`. |
| `vmar_estobs_status_string` | Texto estable por estado de EstObs. |
| `vmar_estobs_error_map` | Conversión de errores NumAlg a estados EstObs. |

## Dimensiones, memoria y alias

Matrices densas contiguas en orden por filas: A (`nx×nx`), B (`nx×nu`), H (`ny×nx`), Q/P (`nx×nx`), R/S (`ny×ny`), K (`nx×ny`). `nx` y `ny` deben ser positivos; `nu=0` indica que no hay entrada conocida y exige punteros B/u nulos.

El consumidor solicita capacidades de doubles e índices mediante las funciones `*_workspace_required`. No hay heap ni estado global en el código C. Entradas, resultados, workspace real y workspace de índices deben estar en regiones disjuntas; las salidas del paso se escriben juntas solo después del cálculo exitoso. Los punteros deben referirse a bloques contiguos del tamaño indicado por las dimensiones, pues C no permite descubrir la capacidad real del objeto apuntado.

## Estados de error

`OK`, argumento, dimensión, capacidad/desbordamiento, alias, workspace, dato no finito/rango, covarianza inválida, error NumAlg y resultado numérico inválido. Los rechazos conservan las salidas públicas. Las fallas internas pueden modificar el workspace, que no forma parte de la salida.

## Compatibilidad

EstObs comienza como ABI `0.1`, sin ABI histórica. `SOVERSION=0` e identificador de CMake `0.1.0` describen este candidato, no una release. Los cambios de estructura, símbolo o semántica requerirán decisión de compatibilidad antes de publicar un tag. NumAlg permanece en el pin exacto; no se reemplaza por `HEAD`.
