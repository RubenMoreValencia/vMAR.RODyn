# H04.4–H04.5 · Saturación, liberación y cambios temporales

La observación devuelve holguras, consumo y liberación instantáneos por recurso. Se considera saturado un recurso con s_j ≤ saturation_tol. Los cruces de ese umbral entre extremos de subpasos aceptados se cuentan como saturaciones o liberaciones. El primer tiempo informado es el extremo del subpaso correspondiente. Su precisión temporal depende del paso y del umbral. La ley continua puede aproximarse asintóticamente a la frontera. No se localizan raíces exactas de saturación.

Un cambio programado en τ_e dentro del intervalo divide la integración en dos tramos. Si b cambia a b', se aplica x⁺=αx⁻, con α=min(1,min_{j:(Ax⁻)_j>0} b'_j/(Ax⁻)_j). La política conserva no negatividad y satisface las nuevas capacidades para A≥0 y b'≥0. Si aumenta la capacidad, α puede ser 1. El recibo del salto conserva escala, desplazamiento, objetivo antes y después y cambios de estado de saturación. El consumidor adopta b' después de una llamada exitosa.

La operación programada admite el evento al inicio o al final del intervalo. El tiempo de cambio se proporciona explícitamente. Los recibos de los tramos ausentes se identifican mediante has_before y has_after. Los estados de salida y recibos se confirman al finalizar con éxito. El espacio de trabajo puede cambiar ante un error.

En el caso manufacturero la reducción de (4,6) a (3,4) produce contracción y posterior redistribución. La prueba del oráculo comprueba factibilidad, objetivo, monotonía entre saltos y las cotas analíticas antes y después del cambio.
