# Aceptación local macOS · ESTOBS-H01

La secuencia nativa completa se ejecutó en macOS con el script y pasó. Este bloque permite reproducirla si se requiere. Usa una carpeta de evidencia nueva; no borra ni reconfigura carpetas existentes. Se requiere el checkout limpio fijado y el prefijo instalado de NumAlg 1.3.0 candidato. El flujo no cambia NumAlg.

## Terminal · macOS, desde la raíz de `vMAR.EstObs`

Revisa y asigna rutas existentes que correspondan a tu instalación. La carpeta `EVIDENCIA` debe ser nueva. Ejemplo basado en el pin de NumAlg verificado antes en este proyecto:

```bash
ROOT="/Users/rubenmorevalencia/Desktop/vMAR_Proyecto"
ESTOBS="$ROOT/vMAR.EstObs"
NUMALG="$ROOT/vMAR.NumAlg"
NUMALG_PREFIX="$ROOT/Validacion_vMAR_Opt_H01/numalg-install"
EVIDENCIA="$ROOT/Validacion_vMAR_EstObs_H01"

test ! -e "$EVIDENCIA" || { echo "Ya existe $EVIDENCIA; el script no la modificará."; exit 2; }
"$ESTOBS/scripts/validate_macos.sh" "$NUMALG" "$NUMALG_PREFIX" "$EVIDENCIA"
```

El script confirma `HEAD=3f358526315363b17569ae3a00ba37a810f92695`, checkout limpio y prefijo instalado. Después ejecuta en orden: configure/build/CTest Release; configure/build/CTest con ASan/UBSan; instalación; configure/build/ejecución del consumidor CMake externo; símbolos y dependencias dinámicas. Cada paso guarda su log en `EVIDENCIA`. No establece `MACOSX_DEPLOYMENT_TARGET`; se añadirá solo si la biblioteca y el proyecto confirman compatibilidad.

**Resultado observado:** `ESTOBS-H01 native macOS gates PASS`; CTest Release y ASan/UBSan 1/1; consumidor `installed EstObs consumer PASS; x=1.42307692308, P=0.169230769231`. Los registros están en la carpeta local `Validacion_vMAR_EstObs_H01` y el resumen en `RESULTADOS_H01_MACOS.md`. Si al reproducir algo falla, el script termina con error y conserva los logs anteriores.

## RStudio · oráculo independiente

Después de que las puertas nativas pasen, abre RStudio, selecciona la raíz local de `vMAR.EstObs` y ejecuta:

```r
source("reference/run_in_RStudio_ESTOBS_H01.R", encoding = "UTF-8")
```

**Resultado observado:** `ESTOBS-H01 independent R oracle PASS`. La salida informada fue `x=1.42307692308`, `P=0.169230769231`, innovación `0.5`, `S=1.3`, rangos observable `2` y no observable `1`. El script usa R base y no carga la biblioteca C.

## Cierre local

La carpeta de trabajo ya incluye el resumen de salidas compartidas y el manifiesto del paquete de cierre. Después de actualizarla desde el ZIP, verifica `shasum -a 256 -c SHA256SUMS` desde la raíz y conserva la carpeta de evidencia local para auditoría.
