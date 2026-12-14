# Resultados preliminares del entorno de trabajo (etapa previa a macOS)

Fecha: 2026-12-14. Entorno Linux del espacio de trabajo, GCC disponible; CMake y R no están instalados.

- Las siete unidades de fuente C de NumAlg del ZIP de proyecto se compilaron con GCC `-std=c2x -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off`.
- EstObs se compiló con los mismos avisos estrictos y se enlazó junto con esas fuentes de NumAlg.
- El ejecutable de contrato informó **25 comprobaciones PASS**, incluidas actualizaciones escalares, dimensiones mixtas, MIMO, más observaciones que estados, entrada ausente, rango observable/no observable, tolerancias y atomicidad de rechazos.
- La compilación y ejecución directas con ASan/UBSan también informaron **25 comprobaciones PASS** usando `ASAN_OPTIONS=detect_leaks=0`. LeakSanitizer no se pudo iniciar porque el entorno de contenedor informa `LeakSanitizer does not work under ptrace`; esa limitación no constituye un hallazgo de fuga.
- En esta etapa inicial todavía no se habían ejecutado CMake/CTest, instalación, consumidor macOS ni el oráculo R. Las salidas posteriores del investigador se registran en `docs/RESULTADOS_H01_MACOS.md`.

Este resultado verifica una compilación directa de las fuentes adjuntas. No demuestra que el checkout local del investigador corresponda al commit exacto ni declara aceptación o release.
