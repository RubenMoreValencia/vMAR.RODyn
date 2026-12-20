# vMAR.RODyn

Research Operational Dynamics · Investigación de Operaciones Dinámica

**Versión 0.3.0 aceptada localmente.** Biblioteca C23 independiente del ecosistema vMAR. El expediente cubre casos acotados de las ocho familias del Plan Maestro H00–H11. Los resultados, hipótesis y límites figuran en docs/H10_BANCO_OCHO.md y docs/H11_NEGATIVOS.md. La aceptación local H11 en macOS está registrada en evidence/acceptance-macos/.

## Alcance

| Familia | Capacidad |
|---|---|
| Formulación | Integración de campos y recibos |
| Lineal | Intercambio de producción con recursos no negativos y cambios programados |
| Secuencial | Evaluación de una política de horizonte finito |
| Redes | Transferencia de inventario en red cerrada |
| Entera | Selección local de modos binarios con histéresis |
| Convexa | Flujo cuadrático y diagnóstico de curvatura |
| No lineal | Flujo suave de primer orden e inercial en dominio declarado |
| Incertidumbre | Métricas de escenarios con probabilidades explícitas |

Los campos se integran mediante vMAR. H03 conserva el uso de vMAR.Hybrid. Las dependencias incluidas se verifican por hash y commit de instantánea local. Los commits originales de los repositorios proveedores no están acreditados. No se incluyen motores externos de optimización. Los oráculos R y Python son independientes.

La biblioteca estudia trayectorias. Las direcciones de intercambio, políticas y escenarios son parte del modelo declarado. No se ofrece un solver global para LP, MILP, programación dinámica o estocástica general.

## Cuadernos científicos e interacción dinámica

vMAR.RODyn incorpora una colección de cuadernos científicos
interactivos desarrollados en Python y Google Colab.

Los cuadernos permiten estudiar la interacción entre decisiones,
estados, restricciones, perturbaciones y costos mediante modelos
dinámicos vinculados con la API de vMAR.RODyn.

La colección ofrece ejemplos reproducibles de investigación de
operaciones dinámica, con aplicaciones económicas, industriales,
energéticas y agrícolas.

### Características

- Formulación matemática de cada caso.
- Definiciones de interacción dinámica.
- Parámetros modificables desde la interfaz.
- Simulación de trayectorias y decisiones.
- Visualización de estados, costos e indicadores.
- Evaluación y discusión de resultados.
- Generación de informes analíticos en PDF.
- Exportación de evidencias experimentales, cuando corresponda.
- Bibliografía científica asociada a los casos.
- Propuestas de investigación derivadas de los experimentos.

### Ubicación

Los cuadernos se encuentran en `notebooks/colab/`.

Consulte [la guía de cuadernos](notebooks/colab/README.md)
para conocer las instrucciones de ejecución y los casos disponibles.

### Ejecución en Google Colab

Abra el cuaderno mediante su enlace Colab o cargue el archivo
`.ipynb` desde Google Colab.

Ejecute las celdas en orden y revise los requisitos declarados.
La compilación del motor C23 requiere las herramientas indicadas
en cada cuaderno.

Al finalizar, ajuste los parámetros, analice las gráficas
y utilice los botones de descarga disponibles.

### Alcance científico

Los cuadernos contienen experimentos delimitados.
La API proporciona operaciones matemáticas específicas.
Las políticas, enumeraciones y modelos adicionales pueden estar
implementados en Python como parte del diseño experimental.

Los resultados dependen de los supuestos y parámetros declarados.
Los casos sintéticos requieren validación externa antes de
generalizar sus resultados a sistemas reales.


## Validación local

Requisitos para H11: compilador C23, CMake 3.21 o posterior, Git, Python 3, Rscript y shasum. Desde la raíz del proyecto

```sh
shasum -a 256 -c SHA256SUMS
sh scripts/validar_h11.sh
```

La secuencia verifica locks, compila Release y sanitizadores, ejecuta CTest, instala la biblioteca, compila un consumidor independiente y contrasta los oráculos Python y R. Los registros quedan en build-acceptance/evidence/. Si Rscript no está en PATH, ejecute primero scripts/validar_cmake.sh y ejecute los oráculos R desde RStudio con las rutas indicadas abajo.

```r
raiz <- normalizePath(getwd())
Sys.setenv(
  RODYN_EXAMPLE = file.path(raiz, "build-acceptance/release/rodyn_example"),
  RODYN_RESOURCES_EXAMPLE = file.path(raiz, "build-acceptance/release/rodyn_resources_example"),
  RODYN_EIGHT_EXAMPLE = file.path(raiz, "build-acceptance/release/rodyn_eight_families")
)
source(file.path(raiz, "reference/run_in_RStudio_RODYN_H03.R"), encoding="UTF-8")
source(file.path(raiz, "reference/run_in_RStudio_RODYN_H04.R"), encoding="UTF-8")
source(file.path(raiz, "reference/run_in_RStudio_RODYN_H10.R"), encoding="UTF-8")
```

Para una comprobación sin CMake, ejecute sh scripts/validar_directo.sh. La aceptación de instalación requiere CMake.

## Uso y expediente

La API se encuentra en include/vmar_rodyn/. El target instalado es vmar::rodyn. Consulte docs/API_ABI.md, docs/H05_H09_CONTRATOS.md, docs/H10_BANCO_OCHO.md y docs/H11_ACEPTACION.md. Los documentos H00–H04 conservan la historia del desarrollo. CHANGELOG.md, CITATION.cff y RELEASE_ID.json identifican la versión candidata. README.en.md contiene la guía en inglés.

La carpeta se entrega para revisión y versionado local del investigador. La publicación remota queda bajo su responsabilidad.
