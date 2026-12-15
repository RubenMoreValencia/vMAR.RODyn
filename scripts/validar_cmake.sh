#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
BUILD=${RODYN_BUILD_DIR:-build-acceptance}
mkdir -p "$BUILD"
BUILD=$(cd "$BUILD" && pwd)
mkdir -p "$BUILD/evidence"
sh scripts/verificar_locks.sh > "$BUILD/evidence/source-locks.log" 2>&1
shasum -a 256 -c dependencies/SHA256SUMS > "$BUILD/evidence/dependencies-sha256.log"
cmake -S . -B "$BUILD/release" -DCMAKE_BUILD_TYPE=Release -DRODYN_BUNDLED_VMAR=ON > "$BUILD/evidence/configure-release.log" 2>&1
cmake --build "$BUILD/release" --parallel > "$BUILD/evidence/build-release.log" 2>&1
ctest --test-dir "$BUILD/release" --output-on-failure > "$BUILD/evidence/ctest-release.log" 2>&1
cmake --install "$BUILD/release" --prefix "$BUILD/install" > "$BUILD/evidence/install.log" 2>&1
cmake -S examples/installed_consumer -B "$BUILD/consumer" -DCMAKE_PREFIX_PATH="$BUILD/install" > "$BUILD/evidence/configure-consumer.log" 2>&1
cmake --build "$BUILD/consumer" --parallel > "$BUILD/evidence/build-consumer.log" 2>&1
"$BUILD/consumer/rodyn_installed_consumer" > "$BUILD/evidence/consumer.log" 2>&1
python3 reference/oracle_halfspace.py "$BUILD/release/rodyn_example" > "$BUILD/evidence/oracle-python.log" 2>&1
python3 reference/oracle_resources.py "$BUILD/release/rodyn_resources_example" > "$BUILD/evidence/oracle-resources-python.log" 2>&1
python3 reference/oracle_eight.py "$BUILD/release/rodyn_eight_families" > "$BUILD/evidence/oracle-eight-python.log" 2>&1
cmake -S . -B "$BUILD/sanitize" -DCMAKE_BUILD_TYPE=Debug -DRODYN_SANITIZE=ON > "$BUILD/evidence/configure-sanitize.log" 2>&1
cmake --build "$BUILD/sanitize" --parallel > "$BUILD/evidence/build-sanitize.log" 2>&1
ctest --test-dir "$BUILD/sanitize" --output-on-failure > "$BUILD/evidence/ctest-sanitize.log" 2>&1
printf 'RODyn CMake acceptance completed. Evidence: %s/evidence\n' "$BUILD"
