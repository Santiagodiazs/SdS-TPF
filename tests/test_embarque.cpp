// Verificaciones del motor. No forma parte de la entrega.
#undef NDEBUG
#include "Embarque.h"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    Parametros sinValija;
    sinValija.probValija = 0.0;

    // 1) Un pasajero solo, sin valija: t_real medio = fila * 0,3 s, así que <Tf> = 1.
    for (int fila : {1, 10, 30}) {
        std::mt19937_64 rng(7);
        const int corridas = 20000;
        double suma = 0.0;
        for (int k = 0; k < corridas; ++k) {
            const Resultado r = simular({{fila, 0, 3}}, sinValija, rng, nullptr);
            suma += r.pasajeros[0].tf;
            assert(r.pasajeros[0].ti == 0.0);
        }
        assert(std::abs(suma / corridas - 1.0) < 0.03);
    }

    // 2) Interferencia de asiento: el de pasillo se sienta antes que el de ventanilla de la misma fila.
    //    El de ventanilla espera 2 * 5 s si además está sentado el del medio.
    {
        std::mt19937_64 rng(1);
        const Resultado r = simular({{5, 0, 1}, {5, 0, 2}, {5, 0, 3}}, sinValija, rng, nullptr);
        assert(r.pasajeros[2].ti >= 10.0);
        assert(r.pasajeros[2].tSentado > r.pasajeros[1].tSentado);
    }

    // 3) Avión lleno con cada estrategia: todos se sientan y Ti >= 0 (la exclusión la verifica el motor).
    const Parametros p;
    for (Estrategia e : {Estrategia::Aleatoria, Estrategia::AtrasAdelante, Estrategia::Steffen}) {
        std::mt19937_64 rng(3);
        const std::vector<Asiento> cola = armarCola(e, 180, 3, p, rng);
        const Resultado r = simular(cola, p, rng, nullptr);
        assert(r.pasajeros.size() == 180 && r.tb > 0.0);
        for (const ResultadoPasajero& q : r.pasajeros) assert(q.ti >= 0.0 && q.tSentado >= q.tEntrada);
    }

    // 4) Steffen: 30A, 28A, ..., 2A, después 30F.
    {
        std::mt19937_64 rng(5);
        const std::vector<Asiento> cola = armarCola(Estrategia::Steffen, 180, 1, p, rng);
        assert(cola[0].fila == 30 && letra(cola[0]) == 'A');
        assert(cola[1].fila == 28 && letra(cola[1]) == 'A');
        assert(cola[15].fila == 30 && letra(cola[15]) == 'F');
        assert(cola[30].fila == 29 && letra(cola[30]) == 'A');
        assert(letra(cola[60]) == 'B' && letra(cola[179]) == 'D');
    }

    // 5) Atrás hacia adelante: con K = 3 los primeros 60 son de las filas 21 a 30; con K = 30, fila por fila.
    {
        std::mt19937_64 rng(5);
        const std::vector<Asiento> k3 = armarCola(Estrategia::AtrasAdelante, 180, 3, p, rng);
        for (int i = 0; i < 60; ++i) assert(k3[i].fila >= 21);
        const std::vector<Asiento> k30 = armarCola(Estrategia::AtrasAdelante, 180, 30, p, rng);
        for (int i = 1; i < 180; ++i) assert(k30[i].fila <= k30[i - 1].fila);
    }

    std::cout << "OK\n";
}
