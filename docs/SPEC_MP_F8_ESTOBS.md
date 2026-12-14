# Especificación del hito ESTOBS-H01 · MP-F8 / SPEC-11

## 1. Propósito y límites

Implementar una primera capacidad verificable de estimación de estado y observabilidad lineal discreta. La fuente rectora asigna a EstObs estimación, observabilidad, incertidumbre y covarianzas. Signal puede aportar muestras filtradas si una tarea lo requiere, pero no es dependencia obligatoria. IdentSys conserva la estimación de parámetros y la evaluación fuera del ajuste.

## 2. Modelo y convenciones

Un paso usa

\[
x_k=A x_{k-1}+B u_k+w_k,\quad y_k=H x_k+v_k,
\]

donde `nx=length(x)`, `nu=length(u)` y `ny=length(y)` son dimensiones independientes. Matrices contiguas en orden por filas; vectores contiguos; escala `double` IEEE-754 binary64. El caso sin entradas usa `nu=0`, `B=NULL`, `u=NULL`.

La covarianza previa es \(P_{k-1}\), el ruido de proceso \(Q\) y el ruido de observación \(R\). Se asume que w y v son de media cero, no correlacionados entre sí ni con el error previo, y que el modelo y las covarianzas son válidos durante el paso. No hay conversión de unidades ni discretización interna.

## 3. Requisitos funcionales

| ID | Requisito | Operación / evidencia |
|---|---|---|
| EST-H01-01 | Aceptar `nx>0`, `ny>0`, `nu>=0` independientes. | API y prueba 2 estados, 1 entrada, 1 observación; también `nu=0`. |
| EST-H01-02 | Calcular predicción de estado y covarianza. | `x⁻=Ax+Bu`; `P⁻=APAᵀ+Q`. |
| EST-H01-03 | Calcular innovación, covarianza de innovación y ganancia sin inversa explícita. | `r=y−Hx⁻`, `S=HP⁻Hᵀ+R`; resolver `S Kᵀ=(HP⁻)`. |
| EST-H01-04 | Actualizar estado y covarianza usando Joseph. | `x=x⁻+Kr`; `P=(I−KH)P⁻(I−KH)ᵀ+KRKᵀ`. |
| EST-H01-05 | Diagnosticar rango de observabilidad finita para LTI discreto. | SVD de `[H;HA;…;HA^(nx−1)]`, política de rango explícita. |
| EST-H01-06 | Mantener resultados atómicos y distinguir errores de forma, alias, workspace, finitud, covarianza y NumAlg. | Pruebas de rechazo y centinelas. |
| EST-H01-07 | No reservar memoria ni retener estado global en el núcleo. | Workspace real e índice proporcionados por el consumidor. |

## 4. Criterios numéricos y precondiciones

- A, B, H, Q, R, estado, observación, entrada y P deben contener valores finitos.
- P, Q y R deben ser exactamente simétricas en la representación binary64 suministrada. EstObs rechaza la asimetría de entrada; no corrige silenciosamente el modelo.
- El consumidor garantiza que P y Q son semidefinidas positivas. H01 no ejecuta una prueba espectral de semidefinitud en cada paso.
- R debe ser definida positiva; EstObs la comprueba por Cholesky. La covarianza S también debe resultar definida positiva para factorizar y actualizar.
- El gain se obtiene con Cholesky y resolución de sistema; no se construye `S⁻¹`. La covarianza usa la forma de Joseph y se vuelve exactamente simétrica en salida al promediar cada pareja reflejada tras la operación en punto flotante.
- El rango numérico de observabilidad cuenta `sigma_i > max(atol, rtol*sigma_max)`; el SVD de NumAlg recibe `rotation_rtol` y `max_sweeps` explícitos.
- Las tolerancias del rango son decisiones del consumidor, dependientes de escala y ruido; no son certificados universales de observabilidad física.

## 5. Exclusiones

Filtros continuos; EKF, UKF, partículas o métodos robustos; suavizado; fusión multisensor; estimación de parámetros; identificación, optimización, leyes de control, integración diferencial, diseño de filtros o gestión de modos. No se estima una dinámica desconocida. No se afirma estabilidad, detectabilidad ni observabilidad no lineal.

## 6. Dependencias y trazabilidad

NumAlg 1.3.0 candidata, commit exacto en `dependencies.lock`. Se usan matrices/operaciones lineales, Cholesky, Cholesky solve, SVD y rango. Signal queda opcional para preprocesamiento; EQUDIF/DinDifMBody se representan mediante matrices entregadas por el consumidor, sin adaptador directo en H01. Fuentes: Plan Maestro D05/D09; Directiva DEH 1.0, §02 H01–H03, §11 y regla de orientación.
