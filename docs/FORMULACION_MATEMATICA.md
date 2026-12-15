# RODYN-H01 — Contratos matemáticos por familia

## Convenciones

Se distinguen el tiempo del fenómeno t y el tiempo de evolución computacional τ. Una variable de decisión x(τ) puede parametrizar una decisión del fenómeno. El estado z(t), las entradas u(t), los parámetros θ y el modo q tienen significado y unidades propios. Un modelo declara J, el conjunto factible C, el horizonte, la información disponible y la escala de cada variable. La evolución debe conservar las restricciones declaradas o informar la violación. El resultado describe la trayectoria y sus diagnósticos.

Para una restricción g(x) ≤ 0 se usa la normal exterior ∇g. Una reacción λ ≥ 0 entra con signo negativo en el campo de descenso. En equilibrio, bajo una cualificación de restricciones apropiada, la condición ∇J + Σ λᵢ∇gᵢ + Σ νⱼ∇hⱼ = 0, junto con factibilidad y λᵢgᵢ = 0, permite evaluar estacionariedad. La interpretación económica de λ requiere unidades y sensibilidad del valor óptimo demostradas para el modelo.

## Ocho familias

| ID y tema | Formulación de entrada | Dinámica propuesta e hipótesis | Observables y límite |
|---|---|---|---|
| F1 Formulación general | min J(x;θ), g(x;θ) ≤ 0, h(x;θ)=0 | dx/dτ = F(x,τ,θ), con unidades, dominio y política de factibilidad declarados | J, residuos, escala y trayectoria. Un esquema común no garantiza que exista un campo adecuado. |
| F2 Programación lineal y mezcla | min cᵀx, Ax ≤ b, x ≥ 0 | Flujo proyectado candidato sobre el poliedro. Requiere definir proyección y factibilidad inicial; el caso implementado usa un único semiespacio cuadrático | Holguras, reacción, costo y eventos. El problema lineal general queda pendiente. Un paso discreto puede violar factibilidad. |
| F3 Decisiones secuenciales | zₖ₊₁ = fₖ(zₖ,uₖ), uₖ ∈ Uₖ, costo Σℓₖ + φ(zₙ) | Evolución de políticas y estados por etapas, con información disponible en cada etapa | Costo acumulado, transiciones y decisiones. Bellman exige la recursión Vₖ(z)=minᵤ[ℓₖ(z,u)+Vₖ₊₁(fₖ(z,u))]. Una simulación de políticas no ejecuta esa recursión. |
| F4 Redes, transporte y asignación | Bf = d, 0 ≤ f ≤ c | Inventario dz/dt = d − Bf con convención B de salida neta, capacidades y guardas. Los balances instantáneos requieren dz/dt = 0 | Inventarios, flujos, saturaciones y balance. Un transitorio con inventario variable puede incumplir el balance estático. |
| F5 Enteras y binarias | min J(x,y), y ∈ {0,1}ᵐ o ℤᵐ | Modos discretos y transiciones admisibles, guardas e histéresis explícitas. Se requiere una política para explorar modos | Costos, saltos y recibos. Una trayectoria puede quedar en un modo subóptimo; no acredita solución MILP. |
| F6 Convexa y cuadrática | min ½xᵀQx + cᵀx, x ∈ C, Q semidefinida positiva | Campo proyectado candidato. Para Q=I y C un semiespacio se dispone de prueba explícita. Un modelo de segundo orden requiere hipótesis adicionales | J, factibilidad y estacionariedad. La convexidad y la condición de equilibrio adecuada sustentan una conclusión global en el caso probado. |
| F7 No lineal | min J(x), g(x) ≤ 0, h(x)=0 | Campo suave local con restricciones y dominio definidos. Para una variante inercial, x′=v, v′=−γv−∇J más reacciones, con γ>0 | Residuos, energía y sensibilidad a inicialización. Un equilibrio puede ser máximo o silla. La energía ½||v||²+J decrece en el caso libre suave si γ>0. |
| F8 Incertidumbre | min E[J(x,ξ)] o costo esperado en dos etapas con decisiones de recurso | Trayectorias por escenarios con probabilidades y reglas de información explícitas. En dos etapas x se comparte entre escenarios antes de observar ξ | Media, dispersión, riesgo y violaciones por escenario. Comparar escenarios no demuestra una solución estocástica óptima. |

## Caso verificable H03

Se considera J(x)=½||x−r||², C={x : aᵀx ≤ b}, a ≠ 0 y r constante. Se define e=aᵀr−b. Si e≤0, la trayectoria libre desde un punto factible hacia r permanece factible por convexidad. Si e>0, se usa x′=r−x hasta alcanzar la frontera y x′=r−x−λa sobre ella, con λ=e/||a||². En la frontera aᵀx′=0. La solución es x*=r−max(0,e)a/||a||². La estricta convexidad de J y las condiciones de primer orden verifican que es el único mínimo de este modelo.

Para r=(4,4), a=(1,1), b=4 y x₀=(0,2), antes del contacto x(τ)=(4−4e^(−τ), 4−2e^(−τ)). La frontera se alcanza en τ*=ln(3/2), con x(τ*)=(4/3,8/3). Después, λ=2 y x(τ)=(2−d,2+d), donde d=(2/3)e^(−(τ−τ*)). Se obtiene J=4+d², J*=4 y residuo estacionario √2 d. En la frontera V=J−4=d² y V′=−2V. La aproximación numérica del evento y la discretización introducen error que se mide en el oráculo.

El caso libre con objetivo interior se verifica mediante x(τ)=r+(x₀−r)e^(−τ). En el límite e=0 la reacción es cero y no hace falta cambiar de modo. La normal nula se rechaza. El modelo implementado utiliza el tiempo de integración como tiempo de evolución y mantiene constantes r, a y b.

## Referencias orientadoras

Hillier y Lieberman, *Introduction to Operations Research*. Dantzig, *Linear Programming and Extensions*. Bellman, *Dynamic Programming*. Ahuja, Magnanti y Orlin, *Network Flows*. Wolsey, *Integer Programming*. Boyd y Vandenberghe, *Convex Optimization*. Nocedal y Wright, *Numerical Optimization*. Birge y Louveaux, *Introduction to Stochastic Programming*. Los títulos identifican las áreas de referencia. Las formulaciones anteriores son contratos de diseño de RODyn.
