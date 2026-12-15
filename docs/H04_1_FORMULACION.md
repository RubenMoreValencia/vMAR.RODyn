# H04.1 · Formulación y alcance

Se estudian decisiones de producción x ∈ ℝⁿ, beneficios unitarios c ∈ ℝⁿ, consumos A ∈ ℝᵐˣⁿ y disponibilidades b ∈ ℝᵐ. El modelo es maximizar cᵀx sujeto a Ax ≤ b y x ≥ 0. Esta implementación admite A ≥ 0, b ≥ 0 y al menos un consumo positivo por columna. Las cotas superiores individuales se pueden representar como filas de A. Las unidades de cada fila deben ser compatibles con su disponibilidad. Los coeficientes de c pueden tener signo.

El tiempo τ representa evolución computacional. Una disponibilidad puede cambiar en instantes programados. Entre cambios, A, b y c permanecen constantes. El modelo admite cambios sucesivos mediante llamadas sucesivas. El caso con b(τ) continuamente variable requiere otra ley de factibilidad y queda fuera de este hito.

El objetivo de investigación es construir trayectorias factibles de intercambio de producción. El conjunto de direcciones incluidas determina las posibilidades de movimiento. La estacionariedad de estas direcciones puede coexistir con una brecha respecto del óptimo global.

## Caso manufacturero

Dos productos, beneficios c=(3,2), recursos A=[[1,1],[2,1]], b=(4,6). La intersección x=(2,2) es factible y cᵀx=10. El vector y=(1,1) cumple y≥0 y Aᵀy=c. Para cualquier x factible, cᵀx≤bᵀy=10, lo que certifica el valor del ejemplo por dualidad débil.

Tras el cambio b'=(3,4), x'=(1,2) es factible y alcanza cᵀx'=7=b'ᵀy. El salto de estado usa una política de contracción proporcional. Desde (2,2), la escala es min(3/4,4/6)=2/3 y el estado inmediato es (4/3,4/3). La evolución posterior redistribuye producción hacia (1,2). La contracción puede reducir el objetivo y se registra en el recibo.

## Caso de tres productos

A=[[1,0,1],[0,1,1]], b=(1,1), c=(1,1,1.5). Desde (0,0,1), los movimientos unitarios y los intercambios de un producto por otro no ofrecen una mejora factible. El estado tiene valor 1.5. La dirección adicional (1,1,-1) libera una unidad del tercer producto y crea una de cada uno de los dos primeros. Su ganancia es 0.5 y conduce a (1,1,0), con valor 2. La cota y=(1,1) proporciona bᵀy=2 y Aᵀy≥c. El ejemplo muestra la dependencia del resultado respecto de las direcciones incluidas.
