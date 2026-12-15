# Cierre local H11 · 0.3.0

La secuencia CMake, CTest, instalación, consumidor, sanitizadores y oráculos Python y R terminó satisfactoriamente en macOS. Los registros originales se conservan en evidence/acceptance-macos/. La evidencia acredita las capacidades acotadas del banco H10. Los commits de proveedores corresponden a instantáneas locales. Sus identidades Git originales permanecen sin acreditar.

El expediente anterior se conserva a continuación como historial de preparación.

# H11 · Expediente técnico de la candidata 0.3.0

## Identidad

RELEASE_ID.json separa software, API, ABI, contrato matemático, commit de fuentes y tag. La candidata no tiene tag de release. El commit de fuentes identifica el desarrollo local previo al empaquetado. Los commits de instantáneas de proveedores se verifican mediante los bundles de dependencies/locks y scripts/verificar_locks.sh. Son commits locales de los archivos suministrados. No acreditan commits originales de GitHub.

## Puertas

| Puerta | Evidencia disponible | Estado |
|---|---|---|
| G0 Procedencia | SHA-256, licencias, bundles y commits locales de instantáneas | PASS de fuentes locales, origen Git remoto sin acreditar |
| G1 Matemática y API | Cabeceras, contratos H01–H10, hipótesis, unidades y negativos | Documentado y probado en casos declarados |
| G2 Oráculos | Python H03, H04 y ocho familias; oráculos R entregados | PASS Python Linux; R pendiente para 0.3.0 |
| G3 Motor nativo | Compilación directa, C23, ASan/UBSan y consumidor compartido directo | PASS directo Linux; CMake/CTest e instalación pendientes |
| G4 Regresión | Pruebas H03–H10, locks, documentación y hashes | PASS directo Linux; aceptación de plataforma pendiente |

Se ejecutaron los controles registrados en evidence/h11-*. La detección de fugas se desactivó en los sanitizadores Linux. La validación H04 comunicada en macOS corresponde a 0.2.0. No acredita la versión 0.3.0. Consulte H11_PLATAFORMAS.csv.

## Aceptación local de destino

Ejecute scripts/validar_h11.sh desde la raíz. El script conserva los registros de cada control en build-acceptance/evidence/. Los oráculos y la instalación deben finalizar correctamente. Revise los registros, los límites de H11_NEGATIVOS.md y las diferencias numéricas antes de declarar la aceptación en el equipo de destino.

La carpeta fuente no contiene resultados fabricados de macOS ni un tag de release. El investigador conserva la decisión de versionado final y publicación remota. Se recomienda mantener fuera del commit de fuentes los directorios build-acceptance y build-directo, que ya están ignorados.

## Coordinación

Solo vMAR y vMAR.Hybrid participan como proveedores numéricos. Las fuentes se conservan intactas y se fijan por contenido y commit de instantánea. Los demás motores no se enlazan. La validación con proveedores instalados externos requiere verificar sus identidades originales y repetir los controles del consumidor.

## Medición y repetición

evidence/h11-benchmark.log registra una medición de CPU de 100000 llamadas RK4 para n=1, con 14 doubles de workspace. La medición corresponde al host Linux y al compilador indicados en h11-entorno.log. El tiempo depende del equipo. Se compararon dos salidas CSV del banco de ocho casos. La matriz H11_INTEROPERABILIDAD.csv vincula familia, caso, transformación, propietario, contrato y oráculo.
