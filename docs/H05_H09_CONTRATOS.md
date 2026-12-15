# H05–H09 · Contratos matemáticos y alcance

## H05 · Cuadrática y no lineal

El consumidor proporciona J(x), ∇J(x) y, opcionalmente, H(x)p para una dirección de prueba p. El estado es [x,v]. El flujo de primer orden es x' = −∇J, v'=0 y exige v=0 al inicio. El flujo inercial es x'=v, v'=−γv−∇J, γ>0. Para una función autónoma suave, E=J+||v||²/2 satisface E'=−γ||v||² en el flujo inercial. En primer orden, J'=−||∇J||². Se informa el cambio energético numérico, la norma del gradiente y pᵀH(x)p cuando existe el callback.

Una caja opcional delimita el dominio permitido. Se rechaza un paso que evalúe fuera de la caja o aumente la energía por encima de la tolerancia. No se implementa una reacción de frontera para la caja. La norma de gradiente y una sola curvatura no certifican un mínimo general. El consumidor reduce el paso si un paso resulta rechazado. El banco incluye un cuadrático y el doble pozo J=(x²−1)²/4. En x=0 el gradiente es cero y la curvatura es −1. Las trayectorias desde ±0.5 se ensayan por separado.

## H06 · Red cerrada de inventarios

Cada arco e=(i,j) transporta f_e=min(capacidad_e, k_e max(z_i,0)). El campo suma −f_e al origen y +f_e al destino. En aritmética exacta la suma de inventarios se conserva. Para z_i=0 el flujo de salida es cero. Se acota el paso por 0.5/Σk_e cuando la suma es positiva. El motor verifica inventarios no negativos y balance en el extremo aceptado. Una capacidad cero bloquea el arco. Los cambios se aplican en fronteras de pasos elegidas por el consumidor. Para un evento conocido se divide el intervalo exactamente en ese instante. El flujo representa una política dada y no calcula rutas óptimas. Se ensaya una transferencia de dos nodos con solución exponencial y un arco bloqueado.

## H07 · Modos binarios

Cada fila contiene una configuración binaria y una tasa de beneficio. Se permite un cambio cuando el tiempo de permanencia cumple el mínimo y (beneficio_destino−beneficio_actual)·horizonte−costo_de_cambio−histéresis > 0. Se toma el primer candidato admisible en el orden declarado. Se devuelve un máximo de un cambio por observación, su costo y el margen de la guarda. El consumidor conserva el modo y el instante del último cambio. El costo y la histéresis tienen unidades de beneficio y el tiempo de permanencia tiene unidades de tiempo. La regla no certifica una solución entera global.

## H08 · Política de horizonte finito

La política π(t,z) elige una acción y el callback de transición devuelve z_(t+1) y ℓ_t. Se suman los costos de etapa y el costo terminal φ(z_H). La API conserva estados, acciones y costos de cada etapa. Un fallo deja un prefijo confirmado con el número de etapas completas. Se evalúa una política proporcionada. La API no calcula la recursión de Bellman. El caso de inventario usa demanda 2, reposición 1 y costo de etapa 2·acción+inventario siguiente.

## H09 · Escenarios explícitos

Se reciben probabilidades no negativas que suman uno dentro de una tolerancia declarada, pérdidas y tiempos de recuperación. Un tiempo −1 identifica un escenario sin recuperación. Se calculan media, varianza poblacional ponderada, peor pérdida de probabilidad positiva, probabilidad de pérdida estrictamente superior al umbral y probabilidad de recuperación. El tiempo medio de recuperación es condicional a recuperar. Se normalizan las probabilidades solo dentro de la tolerancia. La generación de escenarios y la definición de recuperación corresponden al consumidor. No se resuelve un programa estocástico de recurso.
