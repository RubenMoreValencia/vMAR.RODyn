# API y ABI · 0.3.0 candidata

Cabeceras públicas en include/vmar_rodyn/. El consumidor enlaza vmar::rodyn mediante el paquete CMake vMARRODyn. Las firmas y estructuras de rodyn.h, resources.h y families.h son la referencia normativa.

La biblioteca 0.3.0 declara API 0.3, ABI candidata 0 revisión 3 y SOVERSION 0. Se añaden símbolos a la base 0.2.0. En 0.x no se garantiza estabilidad binaria entre versiones. Recompile los consumidores al actualizar. El contrato matemático de este expediente es H00–H10, revisión 1. El commit de fuentes se registra por separado en RELEASE_ID.json. No se ha creado un tag de release.

## Memoria y errores

Las funciones no reservan memoria en el heap. Las capacidades de workspace se expresan en doubles. Consulte las funciones de tamaño de rodyn.h, resources.h y families.h. Para rodyn_network_step se requieren rodyn_network_workspace(nodes) doubles. Para rodyn_smooth_step se requieren rodyn_smooth_workspace(n). En un paso fallido el estado de salida y recibo permanecen sin cambios. El workspace es temporal. La excepción es rodyn_rollout_run, que conserva el prefijo de etapas confirmadas y devuelve su resumen ante fallo de callback.

Las estructuras, arrays de modelo, entradas, salidas y workspace deben ser disjuntos salvo la igualdad explícitamente permitida entre estado y salida. Los callbacks deben llenar sus salidas, ser deterministas y respetar los argumentos de solo lectura. Los punteros deben tener la longitud declarada. Los errores de argumentos, dimensiones, capacidad, campo, proveedor, factibilidad y límite de intentos se devuelven mediante vmar_rodyn_status.

## Contratos adicionales

rodyn_smooth_step integra el estado aumentado [x,v]. Los límites de dominio y las tolerancias son responsabilidad del consumidor. El resultado de curvatura corresponde a la dirección probe. rodyn_network_step requiere un paso dentro de su cota y conserva el balance con la tolerancia de redondeo documentada en el código.

rodyn_mode_decide devuelve una transición local o conserva el modo. rodyn_rollout_run requiere n doubles de workspace, (horizon+1)n de historia y horizon entradas para acciones y costos. rodyn_scenario_measure recibe arrays de igual longitud y devuelve métricas ponderadas. Los recibos y las hipótesis matemáticas se describen en H05_H09_CONTRATOS.md.
