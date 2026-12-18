#include "Embarque.h"

#include <algorithm>
#include <tuple>

char letra(const Asiento& a) {
    // Izquierdo: ventanilla A, medio B, pasillo C. Derecho: pasillo D, medio E, ventanilla F.
    return a.lado == 0 ? static_cast<char>('A' + 3 - a.columna) : static_cast<char>('C' + a.columna);
}

std::vector<Asiento> armarCola(Estrategia estrategia, int n, int grupos, const Parametros& p, std::mt19937_64& rng) {
    std::vector<Asiento> cola;
    for (int fila = 1; fila <= p.filas; ++fila) {
        for (int lado = 0; lado < 2; ++lado) {
            for (int columna = 1; columna <= 3; ++columna) {
                cola.push_back({fila, lado, columna});
            }
        }
    }
    // El orden aleatorio elige los asientos ocupados y es el orden dentro de cada grupo.
    std::shuffle(cola.begin(), cola.end(), rng);
    cola.resize(n);

    if (estrategia == Estrategia::AtrasAdelante) {
        // Grupo 0 = filas de adelante. Los tamaños difieren en a lo sumo una fila.
        auto grupo = [&](const Asiento& a) { return (a.fila - 1) * grupos / p.filas; };
        std::stable_sort(cola.begin(), cola.end(),
                         [&](const Asiento& a, const Asiento& b) { return grupo(a) > grupo(b); });
    } else if (estrategia == Estrategia::Steffen) {
        // Steffen (2008): ventanillas, después medios, después pasillos. Dentro de cada columna:
        // filas alternadas del lado izquierdo desde el fondo (30, 28, ...), las mismas del derecho,
        // después las restantes (29, 27, ...) del izquierdo y del derecho.
        auto clave = [&](const Asiento& a) {
            return std::make_tuple(-a.columna, (p.filas - a.fila) % 2, a.lado, -a.fila);
        };
        std::sort(cola.begin(), cola.end(),
                  [&](const Asiento& a, const Asiento& b) { return clave(a) < clave(b); });
    }
    return cola;
}
