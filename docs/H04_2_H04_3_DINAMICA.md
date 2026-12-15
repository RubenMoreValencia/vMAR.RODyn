# H04.2–H04.3 · Recursos y ley dinámica

Se define s=b−Ax y se agrupan las disponibilidades y cantidades como z=(x,s) ≥ 0. Para una dirección d, el cambio de z por unidad de intercambio es D=(d,−Ad). Se incluyen las direcciones unitarias, las diferencias entre pares y las direcciones adicionales del consumidor. Cada dirección se orienta para que g=cᵀd>0. Si la ganancia es cero, se omite.

Para cada dirección orientada se calcula L(d,z)=min(Lmax, min_{D_l<0} z_l/(-D_l)). El mínimo sobre un conjunto vacío no limita Lmax. La tasa es ρ=v·g/(g+g₀)·L, con v>0, g₀>0 y Lmax>0. La ley de evolución es dx/dτ=Σρd. Se utilizan las partes positivas de z al evaluar una etapa numérica fuera del dominio. Esta extensión no cambia el campo dentro de la región factible.

## Invariancia y aumento del objetivo

En aritmética exacta, s=b−Ax implica ds/dτ=−A dx/dτ entre eventos. Si z_l=0, cualquier dirección que consuma esa componente tiene L=0. Las restantes contribuciones tienen componente no negativa. Además, cada dirección consumidora cumple ρ(−D_l)≤v z_l. Con K direcciones, dz_l/dτ≥−Kv z_l. Por comparación, z_l(τ)≥z_l(0)e^(−Kvτ), para una condición inicial factible. El campo con mínimos y partes positivas es localmente Lipschitz para coeficientes fijos y finitos.

La derivada de cᵀx es Σgρ≥0. El término ascent_rate mide esta derivada instantánea. El resultado puede tener derivada pequeña porque se agotan recursos o porque faltan direcciones útiles. Las direcciones y sus escalas afectan el recorrido y la velocidad. La condición ascent_rate pequeña es un diagnóstico de estacionariedad direccional, sin certificado global automático.

## Unidades

x y d·ρ deben interpretarse en las unidades de producción declaradas. Lmax mide extensión de intercambio, g la ganancia por unidad de extensión, g₀ una escala compatible y v una tasa por unidad de τ. Los arreglos consumption y release informan Σρ max(±Ad,0) por recurso y unidad de τ. Son flujos de consumo y liberación, con signo separado. Su diferencia determina la variación de uso. No se interpretan como precios sombra.

## Discretización

vMAR integra el campo con Euler o RK4. RODyn limita cada subpaso a min(max_step, 0.5/(Kv)). Se rechaza y reduce un subpaso si el extremo excede la tolerancia de factibilidad o si el objetivo disminuye más allá del margen de redondeo. El límite de intentos evita ciclos sin progreso. La factibilidad numérica se comprueba en extremos aceptados. Las etapas internas pueden salir del dominio y usan la extensión indicada. El recibo informa la máxima violación de los extremos aceptados, incluida la condición inicial.

Para un producto, A=b=c=1, x(0)=0, v=g₀=Lmax=1, la ley se reduce a x'=0.5(1−x). Por tanto x(τ)=1−e^(−τ/2). Las pruebas contrastan el error al reducir el paso de RK4.
