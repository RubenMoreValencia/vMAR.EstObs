# Resultados de aceptación ESTOBS-H01 · macOS y R

Fecha informada: 14-12-2026. La evidencia resumida aquí procede de las salidas compartidas por el investigador en esta conversación; los registros completos permanecen en su carpeta local de validación.

## Entorno y dependencia

- macOS 15.7.9, Apple clang 17.0.0, CMake 3.21.2.
- NumAlg: commit fijado `3f358526315363b17569ae3a00ba37a810f92695`; prefijo `/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/Validacion_vMAR_Opt_H01/numalg-install`.
- Carpeta de evidencia: `/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/Validacion_vMAR_EstObs_H01`.

## Puertas nativas

| Puerta | Resultado informado |
|---|---|
| Configuración y compilación Release | PASS; biblioteca compartida y contrato compilados. |
| CTest Release | 1/1 PASS (`estobs_contract`). |
| Configuración y compilación ASan/UBSan | PASS. |
| CTest ASan/UBSan | 1/1 PASS (`estobs_contract`). |
| Instalación | PASS; `libvmar_estobs.0.1.0.dylib`, encabezado público y paquete CMake instalados. |
| Consumidor CMake externo | PASS; `x=1.42307692308`, `P=0.169230769231`. |
| Símbolos públicos | PASS; se observaron `vmar_estobs_error_map`, `vmar_estobs_kalman_discrete_step`, `vmar_estobs_observability_rank`, las consultas de workspace y las funciones de estado/error. |
| Carga dinámica | PASS; `otool -L` mostró `@rpath/libvmar_estobs.0.dylib` y `@rpath/libvmar_numalg.dylib`. |
| Oráculo independiente R | PASS; estado `1.42307692308`, covarianza `0.169230769231`, innovación `0.5`, `S=1.3`; rangos observable `2` y no observable `1`. |

El oráculo R usa R base y no carga la biblioteca C. Su coincidencia con el consumidor externo constituye una comprobación independiente de los valores de referencia de H01.

## Registros locales

Los archivos completos se encuentran bajo `Validacion_vMAR_EstObs_H01`, entre ellos `estobs-ctest-release.log`, `estobs-ctest-sanitize.log`, `estobs-install.log`, `consumer-run.log`, `public-symbols.txt` y `estobs-otool.txt`. La salida del oráculo se conserva en el historial de RStudio del investigador.

## Estado del hito

ESTOBS-H01: aceptación local informada como PASS. La versión `0.1.0` continúa identificada como candidata y no publicada; no se creó etiqueta ni repositorio remoto. Estos resultados no amplían H01 a filtros continuos o no lineales ni representan por sí solos el cierre completo de MP-F8.
