# Registro de cambios

## 0.1.0 — candidato no publicado

- Inicio de vMAR.EstObs para MP-F8 / SPEC-11.
- ESTOBS-H01: actualización de Kalman discreta con entrada conocida, covarianza de Joseph y dimensiones independientes `nx`, `nu`, `ny`.
- Diagnóstico LTI discreto de rango de observabilidad finita mediante SVD y rango de NumAlg, con tolerancias declaradas.
- Dependencia fijada a la candidata vMAR.NumAlg 1.3.0, commit `3f358526315363b17569ae3a00ba37a810f92695`.
- API C23, paquete CMake instalable, consumidor externo, prueba de contrato y oráculo de referencia R base independiente.
- Validación directa GCC del núcleo y contrato en el entorno de trabajo: 25 comprobaciones PASS. ASan/UBSan: 25 PASS con detección de fugas desactivada, por limitación de LeakSanitizer en el contenedor. CMake/CTest nativos, consumidor instalado en macOS y ejecución R quedan pendientes de la máquina del investigador.
- `0.1.0` es identificador candidato; sin release ni etiqueta.
