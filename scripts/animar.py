"""Anima un embarque a partir de eventos.txt y pasajeros.txt (los escribe ./build/embarque).

Vista desde arriba: la puerta a la izquierda, el pasillo horizontal y las filas 1..30 hacia la derecha.
Colores de los pasajeros:
  azul                      camina hacia su fila
  naranja                   guarda la valija
  rojo                      bloqueado en el pasillo por un pasajero de adelante
  rojo titilando            en su fila, esperando que los sentados le abran paso
  gris                      sentado
  gris transparente         sentado, abriendo paso a otro de su fila

Ejemplos:
  python3 scripts/animar.py output/steffen                          (abre una ventana)
  python3 scripts/animar.py output/steffen --guardar steffen.mp4
  python3 scripts/animar.py output/steffen --foto 60 --guardar steffen_60s.png
"""

import argparse
from bisect import bisect_right
from pathlib import Path

import matplotlib
import numpy as np

CAMINANDO = "tab:blue"
VALIJA = "tab:orange"
ESPERANDO = "tab:red"
SENTADO = "0.35"
ALFA_ABRIENDO_PASO = 0.25

Y_ASIENTO = {"A": 3, "B": 2, "C": 1, "D": -1, "E": -2, "F": -3}  # pasillo en y = 0
COLUMNA = {"A": 3, "B": 2, "C": 1, "D": 1, "E": 2, "F": 3}       # 1 pasillo, 3 ventanilla
LADO = {"A": 0, "B": 0, "C": 0, "D": 1, "E": 1, "F": 1}


def leer(carpeta):
    carpeta = Path(carpeta)
    pasajeros = {}
    for linea in (carpeta / "pasajeros.txt").open():
        if linea.startswith("#") or not linea.strip():
            continue
        id_, fila, asiento, _valija, _te, t_sentado, _ti, _tf = linea.split()
        pasajeros[int(id_)] = (int(fila), asiento, float(t_sentado))

    eventos = {i: ([], [], []) for i in pasajeros}  # tiempos, nombres, nodos (en orden de archivo)
    for linea in (carpeta / "eventos.txt").open():
        if linea.startswith("#") or not linea.strip():
            continue
        t, id_, nombre, nodo = linea.split()
        tiempos, nombres, nodos = eventos[int(id_)]
        tiempos.append(float(t))
        nombres.append(nombre)
        nodos.append(int(nodo))
    return pasajeros, eventos


def intervalos_abriendo_paso(pasajeros, eventos):
    """Para cada pasajero sentado, los intervalos en que se levanta para que pase otro de su fila."""
    cediendo = {i: [] for i in pasajeros}
    for i, (fila, asiento, t_sentado) in pasajeros.items():
        tiempos, nombres, _ = eventos[i]
        t_inicio = tiempos[nombres.index("ACOMODANDOSE")]
        if t_sentado <= t_inicio:
            continue
        for j, (fila_j, asiento_j, t_sentado_j) in pasajeros.items():
            if (fila_j == fila and LADO[asiento_j] == LADO[asiento]
                    and COLUMNA[asiento_j] < COLUMNA[asiento] and t_sentado_j <= t_inicio):
                cediendo[j].append((t_inicio, t_sentado))
    return cediendo


def estado(i, t, pasajeros, eventos, cediendo, encendido):
    """Posición (x, y), color y opacidad del pasajero i en el instante t, o None si todavía no entró."""
    fila, asiento, _ = pasajeros[i]
    tiempos, nombres, nodos = eventos[i]
    k = bisect_right(tiempos, t) - 1
    if k < 0:
        return None
    nombre, nodo = nombres[k], nodos[k]
    if nombre == "SENTADO":
        abriendo = any(a <= t < b for a, b in cediendo[i])
        return fila, Y_ASIENTO[asiento], SENTADO, ALFA_ABRIENDO_PASO if abriendo else 1.0
    if nombre == "SALTA":
        avance = (t - tiempos[k]) / (tiempos[k + 1] - tiempos[k])
        return nodo + avance, 0, CAMINANDO, 1.0
    if nombre == "BLOQUEADO":
        return nodo, 0, ESPERANDO, 1.0
    if nombre == "VALIJA":
        return nodo, 0, VALIJA, 1.0
    if nombre == "ACOMODANDOSE":
        return nodo, 0, ESPERANDO, 1.0 if encendido else ALFA_ABRIENDO_PASO
    return nodo, 0, CAMINANDO, 1.0  # ENTRA o LLEGA: instantes de paso


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("carpeta", help="carpeta con eventos.txt y pasajeros.txt")
    parser.add_argument("--dt", type=float, default=0.5, help="segundos simulados entre cuadros (0.5)")
    parser.add_argument("--fps", type=int, default=20, help="cuadros por segundo del video (20)")
    parser.add_argument("--guardar", help="archivo de salida: .mp4 (ffmpeg), .gif o, con --foto, .png")
    parser.add_argument("--foto", type=float, help="instante a guardar como imagen fija (s)")
    args = parser.parse_args()

    if args.guardar:
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.animation import FFMpegWriter, FuncAnimation, PillowWriter
    from matplotlib.lines import Line2D

    pasajeros, eventos = leer(args.carpeta)
    cediendo = intervalos_abriendo_paso(pasajeros, eventos)
    n = len(pasajeros)
    filas = max(f for f, _, _ in pasajeros.values()) if n else 30
    filas = max(filas, 30)
    tb = max(t for _, _, t in pasajeros.values())

    fig, ax = plt.subplots(figsize=(14, 4.2))
    ax.add_patch(plt.Rectangle((0.5, -0.4), filas, 0.8, color="0.93", zorder=0))  # pasillo
    asientos_x = [f for f in range(1, filas + 1) for _ in Y_ASIENTO]
    asientos_y = [y for _ in range(1, filas + 1) for y in Y_ASIENTO.values()]
    ax.scatter(asientos_x, asientos_y, marker="s", s=150, facecolors="none", edgecolors="0.75", zorder=1)
    ax.plot([-0.6], [0], marker=">", color="0.3", markersize=12)
    ax.text(-1.1, 0, "puerta", ha="right", va="center", fontsize=10)
    ax.set_xlim(-3.5, filas + 1)
    ax.set_ylim(-3.8, 3.8)
    ax.set_aspect("equal")
    ax.set_xticks([1] + list(range(5, filas + 1, 5)))
    ax.set_xlabel("Fila")
    ax.set_yticks(list(Y_ASIENTO.values()), list(Y_ASIENTO.keys()))
    for lado in ("top", "right", "left"):
        ax.spines[lado].set_visible(False)
    ax.tick_params(left=False)
    puntos = ax.scatter([], [], s=70, zorder=2)
    titulo = ax.set_title("", loc="left", fontsize=12)

    leyenda = [
        Line2D([], [], marker="o", ls="", color=CAMINANDO, label="Camina a su fila"),
        Line2D([], [], marker="o", ls="", color=VALIJA, label="Guarda la valija"),
        Line2D([], [], marker="o", ls="", color=ESPERANDO, label="Bloqueado (titila: espera que le abran paso)"),
        Line2D([], [], marker="o", ls="", color=SENTADO, label="Sentado"),
        Line2D([], [], marker="o", ls="", color=SENTADO, alpha=ALFA_ABRIENDO_PASO, label="Abre paso"),
    ]
    ax.legend(handles=leyenda, loc="upper center", bbox_to_anchor=(0.5, -0.22), ncol=5, frameon=False, fontsize=10)
    fig.subplots_adjust(left=0.04, right=0.99, top=0.9, bottom=0.25)

    def dibujar(cuadro, t):
        encendido = (cuadro // 3) % 2 == 0  # titila cada 3 cuadros
        xs, ys, colores = [], [], []
        sentados = 0
        for i in pasajeros:
            e = estado(i, t, pasajeros, eventos, cediendo, encendido)
            if e is None:
                continue
            x, y, color, alfa = e
            xs.append(x)
            ys.append(y)
            colores.append(matplotlib.colors.to_rgba(color, alfa))
            sentados += eventos[i][1][bisect_right(eventos[i][0], t) - 1] == "SENTADO"
        puntos.set_offsets(np.column_stack([xs, ys]) if xs else np.empty((0, 2)))
        puntos.set_facecolors(colores)
        titulo.set_text(f"t = {t:6.1f} s     sentados {sentados}/{n}")
        return puntos, titulo

    if args.foto is not None:
        dibujar(0, args.foto)
        if args.guardar:
            fig.savefig(args.guardar, dpi=150)
        else:
            plt.show()
        return

    instantes = np.append(np.arange(0.0, tb, args.dt), tb)
    animacion = FuncAnimation(fig, lambda c: dibujar(c, instantes[c]), frames=len(instantes),
                              interval=1000 / args.fps, blit=False, repeat=False)
    if args.guardar:
        writer = PillowWriter(fps=args.fps) if args.guardar.endswith(".gif") else FFMpegWriter(fps=args.fps)
        animacion.save(args.guardar, writer=writer, dpi=110)
    else:
        plt.show()


if __name__ == "__main__":
    main()
