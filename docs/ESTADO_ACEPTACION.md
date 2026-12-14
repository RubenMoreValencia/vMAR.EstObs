# Estado de aceptación · ESTOBS-H01

**Versión candidata:** 0.1.0. **Sin publicación, release ni etiqueta.**  
**Hito:** ESTOBS-H01 · MP-F8 / SPEC-11.  
**Dependencia:** NumAlg 1.3.0 candidata, commit `3f358526315363b17569ae3a00ba37a810f92695`.

## Estado observado

| Puerta | Resultado | Evidencia |
|---|---|---|
| Revisión de contrato y código C23 | Revisado | Plan Maestro D05/D07/D09, Directiva DEH 1.0 §02 y §11, fuentes adjuntas NumAlg y Signal. |
| GCC estricto, compilación directa del núcleo/contrato | PASS | Compilación manual de fuentes NumAlg del ZIP adjunto y EstObs en el entorno de trabajo. |
| Contrato C | PASS, 25 comprobaciones | `tests/test_estobs.c`, compilado y ejecutado directamente contra las fuentes de NumAlg adjuntas. |
| CMake Release y CTest en macOS | PASS, 1/1 | `Validacion_vMAR_EstObs_H01/estobs-ctest-release.log`, salida compartida por el investigador el 14-12-2026. |
| ASan/UBSan en macOS | PASS, 1/1 | `Validacion_vMAR_EstObs_H01/estobs-ctest-sanitize.log`, salida compartida por el investigador el 14-12-2026. |
| Instalación y consumidor externo CMake | PASS | Instalación de `libvmar_estobs.0.1.0.dylib`; consumidor informa `installed EstObs consumer PASS; x=1.42307692308, P=0.169230769231`. |
| Símbolos y carga dinámica macOS | PASS | Se observaron los símbolos públicos `vmar_estobs_*`; `otool -L` confirma las cargas `@rpath/libvmar_estobs.0.dylib` y `@rpath/libvmar_numalg.dylib`. |
| Oráculo R independiente | PASS | `reference/run_in_RStudio_ESTOBS_H01.R`; salida compartida por el investigador el 14-12-2026, con estado, covarianza e índices de observabilidad esperados. |
| Manifiesto SHA-256 del paquete de cierre | PASS en el artefacto preparado | Los 24 archivos están incluidos en el manifiesto del ZIP de cierre. Verificar nuevamente después de actualizar la carpeta local. |

## Alcance de la aceptación

La aceptación documentada cubre el hito ESTOBS-H01 con la revisión de NumAlg fijada en `docs/dependencies.lock`. No equivale al cierre completo de MP-F8 ni amplía el alcance de H01 a filtros no lineales, continuos o de suavizado. La versión 0.1.0 sigue siendo candidata: no tiene publicación ni etiqueta; el investigador conserva la decisión y el acto de publicarla.
