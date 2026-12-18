#include "Embarque.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

void uso() {
    std::cerr << "Uso: embarque [estrategia] [N] [semilla] [carpeta] [--grupos K] [--sin-eventos]\n"
                 "  estrategia: aleatoria | atras | steffen (por defecto aleatoria)\n"
                 "  N: pasajeros, 1 a 180 (por defecto 180)\n"
                 "  semilla: entero (por defecto 1)\n"
                 "  carpeta: salida (por defecto output)\n"
                 "  --grupos K: grupos de atras hacia adelante, 1 a 30 (por defecto 3)\n"
                 "  --sin-eventos: no escribe eventos.txt (para barridos)\n";
}

Estrategia leerEstrategia(const std::string& s) {
    if (s == "aleatoria") return Estrategia::Aleatoria;
    if (s == "atras") return Estrategia::AtrasAdelante;
    if (s == "steffen") return Estrategia::Steffen;
    throw std::invalid_argument("estrategia desconocida: " + s);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::string estrategia = "aleatoria", carpeta = "output";
        int n = 180, grupos = 3;
        std::uint64_t semilla = 1;
        bool conEventos = true;
        int posicional = 0;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--grupos" && i + 1 < argc) grupos = std::stoi(argv[++i]);
            else if (a == "--sin-eventos") conEventos = false;
            else if (a == "--help" || a == "-h") { uso(); return 0; }
            else if (posicional == 0) { estrategia = a; ++posicional; }
            else if (posicional == 1) { n = std::stoi(a); ++posicional; }
            else if (posicional == 2) { semilla = std::stoull(a); ++posicional; }
            else if (posicional == 3) { carpeta = a; ++posicional; }
            else throw std::invalid_argument("argumento de más: " + a);
        }

        const Parametros p;
        if (n < 1 || n > 6 * p.filas) throw std::invalid_argument("N debe estar entre 1 y 180");
        if (grupos < 1 || grupos > p.filas) throw std::invalid_argument("K debe estar entre 1 y 30");

        std::filesystem::create_directories(carpeta);
        std::mt19937_64 rng(semilla);
        const std::vector<Asiento> cola = armarCola(leerEstrategia(estrategia), n, grupos, p, rng);

        std::ofstream eventos;
        if (conEventos) {
            eventos.open(carpeta + "/eventos.txt");
            eventos.precision(std::numeric_limits<double>::max_digits10);
            eventos << "# t id evento nodo   (nodo 0 = puerta, k = pasillo de la fila k)\n";
        }
        const Resultado r = simular(cola, p, rng, conEventos ? &eventos : nullptr);

        std::ofstream salida(carpeta + "/pasajeros.txt");
        salida.precision(std::numeric_limits<double>::max_digits10);
        salida << "# id fila asiento valija t_entrada t_sentado Ti Tf\n";
        double sumaTi = 0.0, sumaTf = 0.0;
        for (std::size_t i = 0; i < r.pasajeros.size(); ++i) {
            const ResultadoPasajero& q = r.pasajeros[i];
            salida << i << ' ' << q.asiento.fila << ' ' << letra(q.asiento) << ' ' << q.valija << ' '
                   << q.tEntrada << ' ' << q.tSentado << ' ' << q.ti << ' ' << q.tf << '\n';
            sumaTi += q.ti;
            sumaTf += q.tf;
        }
        std::cout << "Tb " << r.tb << " Ti " << sumaTi / n << " Tf " << sumaTf / n << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        uso();
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
