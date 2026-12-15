# H04.6 · Expediente de aceptación 0.2.0 candidata

Rama local rodyn/h04-recursos-0.2.0. Base 0.1.0 en 7fd8fc3. Se mantienen los contratos de H03 y las fuentes originales de vMAR y vMAR.Hybrid. H04 consume la integración de vMAR a través de la API de RODyn. El tratamiento de eventos de recursos usa partición temporal explícita y observación de umbrales. Los proveedores NumAlg y GeoAlgSpa se reservan para futuros contratos que requieran sus operadores.

## Evidencia

- H04.1, formulación y certificados analíticos en H04_1_FORMULACION.md.
- H04.2 y H04.3, representación y ley en resources.h y resources.c, justificación en H04_2_H04_3_DINAMICA.md.
- H04.4 y H04.5, cambio programado y recibos en H04_4_H04_5_EVENTOS.md.
- H04.6, pruebas C en tests/test_resources.c, oráculos independientes en reference/ y registros h04-* en evidence/.
- La versión 0.1.0 fue validada en macOS según la salida compartida por el usuario. Los registros individuales de ese equipo quedan bajo su custodia.

La compilación directa GCC y el oráculo Python se ejecutaron en Linux. Las pruebas con sanitizadores de dirección y comportamiento indefinido se ejecutaron con detección de fugas desactivada. Se verificó un consumidor enlazado a una biblioteca compartida construida directamente. En este entorno faltan CMake, CTest y Rscript. La aceptación de instalación CMake, los oráculos R y la validación macOS de 0.2.0 quedan pendientes.

## Decisión

H04 implementado como candidato. La aceptación formal requiere ejecutar scripts/validar_cmake.sh y el oráculo R en el equipo de destino, conservar los registros y revisar las diferencias numéricas. No se ha publicado ningún repositorio remoto. La identidad de las instantáneas vMAR sigue fijada por hashes de fuentes y ZIP. Sus commits remotos permanecen sin acreditar.

## Límites

La familia admitida es de consumos no negativos y capacidades por tramos constantes. Las direcciones de intercambio pueden omitir movimientos necesarios para alcanzar el óptimo. Se conservan ejemplos que exhiben ese límite. Los certificados de los ejemplos son independientes y no forman parte de un solver LP general.
