# TP Final — Simulación de Sistemas: Embarque de un avión

Trabajo final de la materia Simulación de Sistemas (2026 Q2). En el TP final el grupo define
el sistema, los observables y las variables; esta carpeta es el repo del proyecto.

## Fuentes de verdad
- Consigna acordada con el profesor: `TP Final SdS — Consigna Embarque de un avión con autómatas celulares.pdf`
  (versión editable: https://claude.ai/artifact/QPNjypWa1Z9GhjB3QHU8hf). Ante dudas, manda la consigna.
- Plan de desarrollo anterior (desactualizado: usaba CPM; sirve como referencia de estrategias reales y bibliografía):
  https://claude.ai/artifact/NZyduj7uBbENPiKeKvxhSE
- TPs anteriores en `../SdS-TP2` (autómata off-lattice Vicsek, CIM), `../SdS-TP3` (dinámica molecular por eventos),
  `../SdS-TP4` (paso temporal, Verlet), `../SdS-TP5` (CPM, evacuación). Teoría: `../SdS-TP5/teoria_simulacion_multitudes.md`.
  Reutilizar estructura y estilo de esos proyectos antes de escribir algo nuevo.

## Modelo (versión acordada con el profesor)
- Avión de pasillo único: 30 filas × 6 asientos (A B C | pasillo | D E F), una puerta adelante. Fila 1 = la más cercana a la puerta.
- Autómata celular sobre un grafo: puerta P → A_1 → … → A_30 (un nodo de pasillo por fila) → S_{k,j} (asientos de la fila k).
  El grafo es un árbol: el camino de cada pasajero es único. Para llegar a ventanilla se pasa por pasillo y medio.
- Exclusión: un pasajero por nodo de pasillo, nadie adelanta (es un TASEP en tiempo continuo sin valijas).
- Entrada: el siguiente pasajero de la cola entra a P apenas P se libera (sin intervalo mínimo).
- Saltos P → A_1 y A_m → A_{m+1}: τ ~ Exp(media 0,3 s), sorteado cuando el nodo de adelante queda libre.
- Paso de A_k al asiento: instantáneo (después de la valija y de la interferencia de asiento).
- Valija con probabilidad 0,8; guardado t_v ~ U[3 s, 8 s], ocupando el nodo A_k.
- Interferencia de asiento: los ya sentados entre el pasillo y el asiento tienen que levantarse; cada uno agrega 5 s
  (fijo, definido con el profesor). El que llega ocupa A_k mientras tanto: t_seat = 5 s · n_b, con n_b ∈ {0, 1, 2}.
- Sugerencia (no figura en la consigna): simular por eventos con cola de prioridad (como TP3). Eventos: fin de salto, fin de guardado,
  fin de interferencia, entrada por la puerta.

## Variables
- Estrategia: aleatoria, atrás hacia adelante (K grupos de filas consecutivas, desde el fondo; aleatorio dentro del grupo),
  Steffen (ventanillas de un lado en filas alternadas desde el fondo, luego impares, luego el otro lado; después medios y pasillos).
- N pasajeros: 30 a 180 (con N < 180, asientos ocupados al azar; Steffen saltea los vacíos).
- K grupos: 1 a 30, solo para atrás hacia adelante; se barre (no hay un K fijo). K = 1 equivale a aleatoria,
  K = 30 es fila por fila. Aleatoria y Steffen no tienen K.

## Observables
- T_b: tiempo hasta que se sienta el último pasajero (de la curva de sentados n_s(t)).
- T_i: tiempo perdido por interferencia por pasajero (espera con el nodo de adelante ocupado + espera a que salgan los sentados).
  No incluye su propia valija ni sus propios saltos.
- T_f: frustración = t_real / t_ideal, con t_ideal = fila · 0,3 s (NO incluye el guardado de valija) y t_real desde que
  entra por la puerta hasta sentarse (sí incluye su valija). Consecuencia aceptada: un pasajero con valija tiene T_f > 1
  aunque nadie lo demore.
- Cada punto: ≥ 10 realizaciones, desvío estándar como error, cifras significativas según Teórica 0.

## Convenciones de la materia
- La simulación escribe archivos de texto; la animación y los gráficos se hacen aparte (Python), leyendo esos archivos.
- Motor en C++17 con CMake, como TP3–TP5. Postprocesamiento en Python (numpy, matplotlib).
- Entregables típicos: presentación PDF (animaciones como links a YouTube, no embebidas) y .zip con solo el código
  del motor (sin postprocesamiento, outputs ni figuras; del orden de pocos KB).
- Figuras sin título, ejes con nombre y unidades, notación científica con superíndice, fuente grande.
- Declarar en la presentación qué agente de IA se usó y cómo.
- Textos y comentarios en español.
