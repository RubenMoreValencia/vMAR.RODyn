#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
root=$(pwd)
for tool in shasum git cmake ctest python3 Rscript; do
  command -v "$tool" >/dev/null 2>&1 || { echo "Falta herramienta: $tool" >&2; exit 1; }
done
shasum -a 256 -c SHA256SUMS
sh scripts/verificar_locks.sh
build=${RODYN_BUILD_DIR:-build-acceptance}
mkdir -p "$build"
build=$(cd "$build" && pwd)
export RODYN_BUILD_DIR="$build"
sh scripts/validar_cmake.sh
export RODYN_EXAMPLE="$build/release/rodyn_example"
export RODYN_RESOURCES_EXAMPLE="$build/release/rodyn_resources_example"
export RODYN_EIGHT_EXAMPLE="$build/release/rodyn_eight_families"
for h in H03 H04 H10; do
  Rscript "$root/reference/run_in_RStudio_RODYN_$h.R" > "$build/evidence/oracle-R-$h.log" 2>&1
done
{
  printf 'Fecha UTC: '; date -u '+%Y-%m-%dT%H:%M:%SZ'
  uname -a
  cmake --version | head -1
  Rscript --version 2>&1
  python3 --version
  printf 'Secuencia H11 ejecutada satisfactoriamente. Revisar registros y matriz.\n'
} > "$build/evidence/acceptance-environment.log"
printf 'RODyn H11 local checks completed. Evidence: %s/evidence\n' "$build"
