# RODYN-H03 — Núcleo dinámico y recibo

## Alcance implementado

La biblioteca compartida 0.1.0 candidata expone integración genérica mediante vmar_step y un modelo cuadrático isotrópico con un semiespacio fijo. El modelo utiliza vMAR.Hybrid para localizar el cruce y reiniciar en la frontera. La reacción de H01 mantiene el movimiento tangente. La trayectoria conserva un recibo por paso y el resumen indica estacionariedad tolerada o límite de pasos.

La API de integración genérica admite Euler y RK4. El modelo del semiespacio restringe el paso a 0 < h ≤ 1. Las entradas deben ser finitas y la normal debe ser no nula. El modelo requiere un estado inicialmente factible dentro de la tolerancia declarada. La proyección al plano corrige desviaciones numéricas y su distancia se acumula en el recibo. El límite de evento y las tolerancias forman parte de la configuración.

## Validación

El ejemplo usa r=(4,4), a=(1,1), b=4, x₀=(0,2). H01 deriva el instante de cruce ln(3/2), la trayectoria por tramos y el equilibrio (2,2). El oráculo Python utiliza únicamente la biblioteca estándar y la solución analítica. Se incluye un oráculo R independiente para ejecución local. Ninguno integra el modelo de producción.

Los resultados de la compilación directa GCC se conservan en evidence/. La prueba RK4 con h=0.05 compara 240 estados y un evento. El error máximo de coordenadas fue 5.82e-8 y la violación máxima observada fue cero. La sensibilidad de paso hasta el horizonte 4 figura en convergencia-rk4.csv. El error incluye la localización del evento sobre la trayectoria numérica. La reducción observada es específica de este caso.

El contrato C fue ejecutado con optimización y con sanitizadores de dirección y comportamiento indefinido. También se enlazó un consumidor contra una biblioteca compartida construida directamente. La instalación mediante CMake, las pruebas CTest y el oráculo R quedan pendientes en un entorno que disponga de esas herramientas. El script de aceptación ejecuta las verificaciones de instalación en macOS o Linux.

## Decisión de continuidad

H03 queda implementado como candidato con evidencia de compilación directa. La aceptación formal de instalación y la validación en macOS siguen abiertas. H04 puede prepararse en especificación. Su cierre exige formular y probar las restricciones múltiples, la política de factibilidad y la respuesta ante perturbaciones de recursos. Los resultados de H03 no acreditan un solver LP, MILP o estocástico.
