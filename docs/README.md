# Guía científica de los experimentos RD-ID

## Propósito

Documentar la relación entre la infraestructura matemática
de vMAR.RODyn y los experimentos científicos desarrollados
mediante cuadernos interactivos.

## Fundamento dinámico

Un experimento representa la evolución de un estado mediante

s(t+1) = f(s(t), a(t), w(t))

donde s es el estado, a la decisión y w la perturbación.

Cada decisión puede modificar el costo presente,
los recursos disponibles y las condiciones futuras.

## Componentes experimentales

- Formulación matemática.
- Hipótesis y restricciones.
- Condiciones iniciales.
- Políticas de decisión.
- Trayectorias dinámicas.
- Indicadores de desempeño.
- Análisis de sensibilidad.
- Evaluación y limitaciones.

## Relación con la investigación

Los cuadernos permiten formular preguntas científicas,
comparar políticas y documentar resultados reproducibles.

Las propuestas de artículo deben identificar el problema,
la brecha bibliográfica, las proposiciones contrastables,
el diseño experimental y las posibilidades de validación.

## Validación

Las pruebas de la biblioteca C23 conservan su propio contrato.

Los experimentos de los cuadernos documentan sus condiciones
y resultados de manera independiente.

La aprobación de un cuaderno requiere comprobar su ejecución,
sus indicadores y la coherencia de sus resultados.
