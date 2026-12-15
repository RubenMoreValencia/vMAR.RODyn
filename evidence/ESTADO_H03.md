# Evidencia de ejecución

Fecha 15 de diciembre de 2026. Entorno Linux x86_64, GCC 14.2.0 (Debian). Se usó -std=c2x con advertencias estrictas y operaciones de coma flotante sin fast-math ni contracción FMA.

- gcc-directo.log corresponde a sh scripts/validar_directo.sh.
- gcc-sanitizers.log corresponde a compilación directa con -fsanitize=address,undefined y -fno-omit-frame-pointer. Se ejecutó con ASAN_OPTIONS=detect_leaks=0. Las pruebas no evalúan fugas.
- gcc-shared-consumer.log corresponde a compilación directa de una biblioteca compartida Linux con visibilidad oculta y VMAR_RODYN_BUILDING. Se enlazó y ejecutó el consumidor C y se inspeccionaron los símbolos con nm. Este control aún no valida una instalación CMake.
- convergencia-rk4.csv corresponde a python3 reference/convergence_halfspace.py build-directo/rodyn_example.

La compilación y la ejecución directa pasaron. El entorno no dispone de cmake, ctest ni Rscript. La instalación CMake, el oráculo R y la aceptación en macOS permanecen pendientes. Tampoco se ha acreditado el commit remoto correspondiente a las instantáneas ZIP. No se ha publicado el proyecto.
