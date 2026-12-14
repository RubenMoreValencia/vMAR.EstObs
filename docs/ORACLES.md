# Oráculos independientes y aceptación de ESTOBS-H01

## Referencias independientes

`reference/run_in_RStudio_ESTOBS_H01.R` calcula en R base un caso escalar de Kalman y dos rangos de observabilidad mediante `svd`. No carga EstObs ni NumAlg. El contrato C incluye el mismo caso escalar, uno con dimensiones `nx=2, nu=1, ny=1`, el caso sin entrada, y rechazos atómicos.

### Caso escalar

Con A=B=H=1, Q=0.1, R=0.2, estado previo 0, P previo 1, u=1 e y=1.5:

- `x_pred=1`, `P_pred=1.1`, `innovation=0.5`, `S=1.3`;
- `K=1.1/1.3`, `x_post=1+K*0.5`;
- `P_post=(1-K)^2*1.1 + K^2*0.2`.

Las aserciones tienen tolerancia relativa/absoluta `2e-12` en el script R. El C contract usa hasta `3e-14` para este ejemplo bien condicionado.

### Observabilidad

Para A=[[1,1],[0,1]] y H=[1,0], la matriz finita es `[[1,0],[1,1]]` y el rango es 2. Para A=diag(0.9,0.5), H=[1,0], ambas filas están en la dirección del primer estado y el rango es 1. El oracle calcula valores singulares con R base y aplica el umbral `max(atol,rtol*sigma_max)`.

## Evidencia que no debe confundirse

La prueba contractual ejecutada en este entorno usa compilación GCC directa de las fuentes de NumAlg del ZIP adjunto y del candidato. El contrato también pasó ASan/UBSan con detección de fugas desactivada; LeakSanitizer no pudo iniciarse en el contenedor por su restricción de `ptrace`. Estos resultados preliminares no sustituyen la aceptación nativa. CMake/CTest, instalación, consumidor macOS y oráculo R se ejecutaron después en la máquina del investigador; sus resultados informados se resumen en `docs/RESULTADOS_H01_MACOS.md`.
