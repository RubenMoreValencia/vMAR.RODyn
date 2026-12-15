# H10 · Banco de ocho familias

El ejecutable rodyn_eight_families produce ocho filas CSV. El oráculo Python y el oráculo R comparan métricas con referencias analíticas declaradas. Las pruebas de contrato adicionales se ejecutan con CTest.

| Familia | Caso y transformación | Contrato | Referencia y límite |
|---|---|---|---|
| F1 Formulación | Campo de estado x'=−x | vmar_rodyn_step | exp(−0.1), cuatro evaluaciones RK4; modelo de campo genérico |
| F2 Lineal | Mezcla con dos recursos | vmar_rodyn_resource_step | (2,2), beneficio 10; direcciones disponibles |
| F3 Secuencial | Inventario de tres etapas, política fija | rodyn_rollout_run | estado 0, costo 9; evaluación de política |
| F4 Redes | Transferencia entre dos nodos | rodyn_network_step | (10e^−0.2,10(1−e^−0.2)); conservación |
| F5 Enteros | Dos configuraciones binarias | rodyn_mode_decide | modo 1, costo 1, margen 2.5; regla local |
| F6 Convexa | Cuadrático de un estado | rodyn_smooth_step | solución analítica del flujo y curvatura 1 |
| F7 No lineal | Doble pozo en x=0 | rodyn_smooth_step | equilibrio de gradiente cero, J=0.25 y curvatura −1 |
| F8 Incertidumbre | Dos escenarios con pesos 0.25 y 0.75 | rodyn_scenario_measure | media 5, varianza 3 y probabilidad 0.75 |

Las transformaciones, diagnósticos y restricciones se detallan en FORMULACION_MATEMATICA.md, H04_1_FORMULACION.md y H05_H09_CONTRATOS.md. El banco cubre casos representativos de las ocho familias. Cada familia conserva sus hipótesis y sus límites.

El error absoluto del banco se acepta hasta 5e−7 para el paso RK4 de 0.1. El mayor error observado corresponde al objetivo cuadrático tras un paso. Las pruebas negativas incluyen fallos de callback, dominio, presupuesto, capacidad, probabilidades, modo inválido y estacionariedad sin mínimo.
