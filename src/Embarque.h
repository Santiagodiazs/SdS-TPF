#pragma once

#include <cstdint>
#include <ostream>
#include <random>
#include <string>
#include <vector>

// Asiento: fila 1 = la más cercana a la puerta. lado 0 = izquierdo (A B C), 1 = derecho (D E F).
// columna 1 = pasillo, 2 = medio, 3 = ventanilla.
struct Asiento {
    int fila;
    int lado;
    int columna;
};

// Letra del asiento (A..F) a partir del lado y la columna.
char letra(const Asiento& asiento);

struct Parametros {
    int filas = 30;
    double mediaSalto = 0.3;     // s, media del salto exponencial entre nodos
    double probValija = 0.8;
    double valijaMin = 3.0;      // s
    double valijaMax = 8.0;      // s
    double tiempoLevantarse = 5.0; // s, por cada pasajero sentado que da paso
};

struct ResultadoPasajero {
    Asiento asiento;
    bool valija;
    double tEntrada;  // entra al nodo puerta
    double tSentado;
    double ti;        // tiempo perdido por interferencia
    double tf;        // (tSentado - tEntrada) / (fila * mediaSalto)
};

struct Resultado {
    double tb;  // instante en que se sienta el último (el primero entra en t = 0)
    std::vector<ResultadoPasajero> pasajeros;  // en orden de cola
};

enum class Estrategia { Aleatoria, AtrasAdelante, Steffen };

// Arma la cola de embarque: elige n asientos al azar y los ordena según la estrategia.
// grupos solo se usa en AtrasAdelante (1 a filas).
std::vector<Asiento> armarCola(Estrategia estrategia, int n, int grupos, const Parametros& p, std::mt19937_64& rng);

// Simula el embarque de la cola dada. Si log no es nulo, escribe un evento por línea: "t id evento nodo".
Resultado simular(const std::vector<Asiento>& cola, const Parametros& p, std::mt19937_64& rng, std::ostream* log);
