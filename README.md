# vMAR.EstObs

**Biblioteca de estimación y observabilidad del ecosistema vMAR**  
**Hito de implementación:** ESTOBS-H01 · MP-F8 / SPEC-11  
**Idioma:** Español · [English](README.en.md)  
**Estado:** candidato 0.1.0, no publicado ni etiquetado.

vMAR.EstObs separa la inferencia sobre el estado de un sistema de la dinámica que lo genera y de la señal observada. El primer hito ofrece dos operaciones lineales discretas con dimensiones declaradas por el consumidor:

- una actualización de Kalman con entrada conocida, innovación, covarianza de innovación, ganancia y covarianza posterior;
- un diagnóstico numérico del rango de la matriz de observabilidad finita, con valores singulares y tolerancias explícitas.

## Posición en el ecosistema

```mermaid
flowchart TD
    MODEL["Modelo discreto A, B, H, Q, R"] --> EST["vMAR.EstObs · predicción y actualización"]
    NUM["vMAR.NumAlg · productos, Cholesky, SVD y rango"] --> EST
    SAMPLES["Observaciones y entrada conocida"] --> EST
    SIGNAL["vMAR.Signal · preprocesamiento opcional"] -. "si la tarea lo requiere" .-> SAMPLES
    EST --> RESULT["Estado estimado, covarianza e innovación"]
    RESULT -. "estimación antes de identificar" .-> ID["vMAR.IdentSys · biblioteca futura"]
```

El **Plan Maestro**, D05 y D09, ubica EstObs en MP-F8 y fija NumAlg como proveedor algebraico mínimo. La **Directiva DEH 1.0**, §11, atribuye a EstObs la estimación, observabilidad, incertidumbre y covarianzas; Signal se usa solo si el problema lo requiere. IdentSys conserva la identificación paramétrica y la validación fuera del ajuste. EstObs no controla el movimiento ni integra el sistema.

## ESTOBS-H01

La rutina `vmar_estobs_kalman_discrete_step` implementa un paso para

\[
x_k=A x_{k-1}+B u_k+w_k, \qquad y_k=H x_k+v_k,
\]

con covarianzas \(Q\) y \(R\). Calcula la predicción, innovación, covarianza de innovación y ganancia; actualiza la covarianza con la forma de Joseph. Si `nu=0`, se omite `B` y la entrada. `nx`, `nu` y `ny` son independientes.

La operación `vmar_estobs_observability_rank` evalúa el rango de

\[
\mathcal O_{n_x}=\begin{bmatrix}H\\HA\\\vdots\\HA^{n_x-1}\end{bmatrix}
\]

con SVD de NumAlg. El consumidor declara las tolerancias absoluta y relativa; el umbral sigue `max(atol, rtol * sigma_max)` y los valores singulares en el umbral no se cuentan como rango.

## Dependencia y versiones

El candidato fija **vMAR.NumAlg 1.3.0**, commit `3f358526315363b17569ae3a00ba37a810f92695`, y consume sus operaciones C23 de matrices, Cholesky, resolución Cholesky, SVD y rango. El lock prohíbe sustituir el pin por `HEAD` o actualizarlo automáticamente. NumAlg 1.3.0 se identifica como candidato; la dependencia no declara por sí sola una publicación estable. Signal es un adaptador de datos opcional, no dependencia de compilación de H01.

## Compilación local

La aceptación macOS debe ejecutarse en el orden de [ACEPTACION_MACOS.md](docs/ACEPTACION_MACOS.md). El script de validación usa una carpeta de evidencia nueva, compila Release y ASan/UBSan, ejecuta CTest, instala la biblioteca y construye un consumidor CMake externo. Requiere que el checkout y prefijo de NumAlg coincidan con `docs/dependencies.lock`.

El consumidor de instalación está en `examples/installed_consumer`. La referencia independiente R se ejecuta desde RStudio con:

```r
setwd("/ruta/a/vMAR.EstObs")
source("reference/run_in_RStudio_ESTOBS_H01.R", encoding = "UTF-8")
```

Ese script calcula sus oráculos con R base; no carga la biblioteca C.

## Límites de H01

H01 no implementa filtros continuos, EKF/UKF, modelos no lineales o variantes robustas, suavizado, fusión multisensor, identificación de parámetros, control ni integración diferencial. La positividad semidefinida de `Q` y de la covarianza previa es una precondición del consumidor y no se certifica espectralmente en cada paso. EstObs comprueba simetría exacta de esas matrices y comprueba que `R` y la covarianza de innovación sean definidas positivas mediante Cholesky. El diagnóstico de observabilidad es para modelos LTI discretos con horizonte `nx`; no certifica observabilidad no lineal, detectabilidad ni estabilidad.
