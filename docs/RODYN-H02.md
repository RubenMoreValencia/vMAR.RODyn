# RODYN-H02 — Auditoría de contratos

## Composición mínima

| Necesidad | Propietario | Contrato consumido | Evidencia y estado |
|---|---|---|---|
| Integración | vMAR | vmar_step, vmar_workspace_required; Euler y RK4 | Fuentes de 14-vMAR.zip, candidato 0.2.0; compilación directa y pruebas C |
| Eventos | vMAR.Hybrid | vmar_hybrid_advance, modos, guarda y reinicio | Fuentes de 18-vMAR.Hybrid.zip, candidato 0.1.0; caso de frontera y oráculo |
| Proyección del semiespacio fijo | RODyn | Fórmula de H01 aplicada en el reinicio | Operación algebraica del modelo; no se declara un proyector general |
| Álgebra general | vMAR.NumAlg | Adaptador futuro por contrato público | Sin enlace en H03 |
| Geometría | vMAR.GeoAlgSpa | Adaptador futuro cuando el modelo lo requiera | Sin enlace en H03 |
| Campos y estados | vMAR.EQUDIF | Adaptador futuro de campos | Sin enlace en H03 |
| Contacto físico | vMAR.Contact | Solo modelos físicos compatibles | Sin enlace en H03 |
| Comparación opcional | vMAR.Opt | Experimentos comparativos independientes | Sin enlace ni uso de su optimizador |

vMAR.CinEstArt, DinDifMBody, CtrlMov y PlanTray quedan reservados para modelos físicos pertinentes. EstObs, Signal e IdentSys podrán intervenir en observación e identificación. ML, MLP, MLP.RL, ADTR, Prototypes e Image conservan sus responsabilidades especializadas. Cada incorporación exige un contrato público, una revisión fijada y una prueba del consumidor. No se presupone compatibilidad binaria entre candidatos.

## Memoria y errores

El consumidor entrega el espacio de trabajo en doubles y conserva su propiedad. La API no reserva memoria en el heap. Las entradas y salidas deben cumplir las reglas de alias de la cabecera. Los pasos escriben estado y recibo al concluir satisfactoriamente. El espacio de trabajo puede cambiar ante un error. En una ejecución de varios pasos se conserva el prefijo confirmado y se informa el punto de parada. Los callbacks deben ser deterministas, llenar la derivada y respetar las entradas. Las estructuras y recibos deben residir en memoria independiente de los arreglos de datos.

Los errores de proveedor se traducen a estados propios. La API no promete recuperación de fallos de memoria causados por punteros inválidos. El contrato de evento usa una guarda creciente y un reinicio sobre el plano. El proveedor detecta cruces dentro de las condiciones de su contrato. El modelo H03 tiene un único cruce posible bajo las hipótesis de H01.

## Identidad de dependencias

El modo predeterminado compila copias sin modificaciones de los archivos mínimos de los ZIP entregados. Los hashes de archivo están en dependencies/SHA256SUMS y se verifican en la configuración CMake. dependencies.lock registra las fuentes archivadas. La opción de proveedores instalados exige versiones exactas y targets públicos. Su identidad de commit debe acreditarse por separado antes de aprobar una distribución con proveedores externos. No se obtuvo un commit Git verificable a partir de los ZIP.

## Brechas

Antes de ampliar a LP se necesita especificar factibilidad para múltiples restricciones, resolver la política de proyección y validar eventos simultáneos. Antes de distribución se requiere la aceptación CMake y macOS, la verificación de los commits de los proveedores instalados cuando se utilicen y la revisión del expediente de validación.
