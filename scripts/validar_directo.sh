#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
BUILD_DIR=${RODYN_BUILD_DIR:-build-directo}
CC=${CC:-cc}
mkdir -p "$BUILD_DIR"
"$CC" -std=c2x -O2 -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off \
  -Iinclude -Idependencies/vMAR/include -Idependencies/vMAR.Hybrid/include \
  src/rodyn.c src/resources.c src/families.c dependencies/vMAR/src/vmar_core.c dependencies/vMAR.Hybrid/src/hybrid.c \
  tests/test_rodyn.c -lm -o "$BUILD_DIR/rodyn_contract"
"$CC" -std=c2x -O2 -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off \
  -Iinclude -Idependencies/vMAR/include -Idependencies/vMAR.Hybrid/include \
  src/rodyn.c src/resources.c src/families.c dependencies/vMAR/src/vmar_core.c dependencies/vMAR.Hybrid/src/hybrid.c \
  examples/halfspace.c -lm -o "$BUILD_DIR/rodyn_example"
"$BUILD_DIR/rodyn_contract"
python3 reference/oracle_halfspace.py "$BUILD_DIR/rodyn_example"

"$CC" -std=c2x -O2 -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off \
  -Iinclude -Idependencies/vMAR/include -Idependencies/vMAR.Hybrid/include \
  src/rodyn.c src/resources.c src/families.c dependencies/vMAR/src/vmar_core.c dependencies/vMAR.Hybrid/src/hybrid.c \
  tests/test_resources.c -lm -o "$BUILD_DIR/rodyn_resources_contract"
"$CC" -std=c2x -O2 -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off \
  -Iinclude -Idependencies/vMAR/include -Idependencies/vMAR.Hybrid/include \
  src/rodyn.c src/resources.c src/families.c dependencies/vMAR/src/vmar_core.c dependencies/vMAR.Hybrid/src/hybrid.c \
  examples/resources.c -lm -o "$BUILD_DIR/rodyn_resources_example"
"$BUILD_DIR/rodyn_resources_contract"
python3 reference/oracle_resources.py "$BUILD_DIR/rodyn_resources_example"

"$CC" -std=c2x -O2 -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off \
  -Iinclude -Idependencies/vMAR/include -Idependencies/vMAR.Hybrid/include \
  src/rodyn.c src/resources.c src/families.c dependencies/vMAR/src/vmar_core.c dependencies/vMAR.Hybrid/src/hybrid.c \
  tests/test_families.c -lm -o "$BUILD_DIR/rodyn_families_contract"
"$CC" -std=c2x -O2 -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off \
  -Iinclude -Idependencies/vMAR/include -Idependencies/vMAR.Hybrid/include \
  src/rodyn.c src/resources.c src/families.c dependencies/vMAR/src/vmar_core.c dependencies/vMAR.Hybrid/src/hybrid.c \
  examples/eight_families.c -lm -o "$BUILD_DIR/rodyn_eight_families"
"$BUILD_DIR/rodyn_families_contract"
python3 reference/oracle_eight.py "$BUILD_DIR/rodyn_eight_families"
