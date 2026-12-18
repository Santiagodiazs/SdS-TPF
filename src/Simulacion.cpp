#include "Embarque.h"

#include <array>
#include <cassert>
#include <functional>
#include <queue>

// Simulación dirigida por eventos. Nodos: 0 = puerta P, k = pasillo de la fila k.
// Cada pasajero tiene a lo sumo un evento pendiente, así que nunca hay eventos que invalidar.
namespace {

enum class Estado { EnCola, Saltando, Bloqueado, GuardandoValija, Acomodandose, Sentado };
enum class TipoEvento { FinSalto, FinValija, FinAcomodarse };

struct Pasajero {
    Asiento asiento;
    bool valija = false;
    double tValija = 0.0;
    Estado estado = Estado::EnCola;
    int nodo = -1;
    double tEntrada = 0.0;
    double tSentado = 0.0;
    double ti = 0.0;
    double bloqueadoDesde = 0.0;
};

struct Evento {
    double t;
    long orden;  // desempate determinista entre eventos simultáneos
    int pasajero;
    TipoEvento tipo;
    bool operator>(const Evento& o) const { return t != o.t ? t > o.t : orden > o.orden; }
};

}  // namespace

Resultado simular(const std::vector<Asiento>& cola, const Parametros& p, std::mt19937_64& rng, std::ostream* log) {
    std::exponential_distribution<double> salto(1.0 / p.mediaSalto);
    std::uniform_real_distribution<double> duracionValija(p.valijaMin, p.valijaMax);
    std::bernoulli_distribution llevaValija(p.probValija);

    const int n = static_cast<int>(cola.size());
    std::vector<Pasajero> pax(n);
    for (int i = 0; i < n; ++i) {
        pax[i].asiento = cola[i];
        pax[i].valija = llevaValija(rng);
        pax[i].tValija = pax[i].valija ? duracionValija(rng) : 0.0;
    }

    std::vector<int> ocupante(p.filas + 1, -1);  // pasajero en cada nodo, -1 si está libre
    // sentados[fila][lado][columna]
    std::vector<std::array<std::array<bool, 4>, 2>> sentados(p.filas + 1, {{{false}, {false}}});
    std::priority_queue<Evento, std::vector<Evento>, std::greater<Evento>> agenda;
    long contador = 0;
    int siguiente = 0;
    int cantidadSentados = 0;

    auto registrar = [&](double t, int i, const char* evento) {
        if (log) *log << t << ' ' << i << ' ' << evento << ' ' << pax[i].nodo << '\n';
    };
    auto programar = [&](double t, int i, TipoEvento tipo) { agenda.push({t, contador++, i, tipo}); };

    // Intenta avanzar al pasajero i un nodo hacia su fila; si el nodo de adelante está ocupado, queda bloqueado.
    auto intentarAvanzar = [&](double t, int i) {
        Pasajero& q = pax[i];
        if (ocupante[q.nodo + 1] == -1) {
            if (q.estado == Estado::Bloqueado) q.ti += t - q.bloqueadoDesde;
            q.estado = Estado::Saltando;
            registrar(t, i, "SALTA");
            programar(t + salto(rng), i, TipoEvento::FinSalto);
        } else if (q.estado != Estado::Bloqueado) {
            q.estado = Estado::Bloqueado;
            q.bloqueadoDesde = t;
            registrar(t, i, "BLOQUEADO");
        }
    };

    auto intentarEntrar = [&](double t) {
        if (siguiente == n || ocupante[0] != -1) return;
        const int i = siguiente++;
        ocupante[0] = i;
        pax[i].nodo = 0;
        pax[i].tEntrada = t;
        registrar(t, i, "ENTRA");
        intentarAvanzar(t, i);
    };

    // Al liberarse un nodo, puede avanzar quien estaba bloqueado justo detrás (o entrar el siguiente de la cola).
    auto liberar = [&](double t, int nodo) {
        ocupante[nodo] = -1;
        if (nodo == 0) {
            intentarEntrar(t);
            return;
        }
        const int atras = ocupante[nodo - 1];
        if (atras != -1 && pax[atras].estado == Estado::Bloqueado) intentarAvanzar(t, atras);
    };

    auto empezarAcomodarse = [&](double t, int i) {
        Pasajero& q = pax[i];
        int bloqueadores = 0;
        for (int c = 1; c < q.asiento.columna; ++c) bloqueadores += sentados[q.asiento.fila][q.asiento.lado][c];
        const double espera = bloqueadores * p.tiempoLevantarse;
        q.ti += espera;
        q.estado = Estado::Acomodandose;
        registrar(t, i, "ACOMODANDOSE");
        programar(t + espera, i, TipoEvento::FinAcomodarse);
    };

    intentarEntrar(0.0);
    while (!agenda.empty()) {
        const Evento e = agenda.top();
        agenda.pop();
        Pasajero& q = pax[e.pasajero];
        switch (e.tipo) {
            case TipoEvento::FinSalto: {
                const int origen = q.nodo;
                assert(ocupante[origen + 1] == -1 && "exclusión violada");
                ocupante[origen + 1] = e.pasajero;
                q.nodo = origen + 1;
                registrar(e.t, e.pasajero, "LLEGA");
                liberar(e.t, origen);
                if (q.nodo < q.asiento.fila) {
                    intentarAvanzar(e.t, e.pasajero);
                } else if (q.valija) {
                    q.estado = Estado::GuardandoValija;
                    registrar(e.t, e.pasajero, "VALIJA");
                    programar(e.t + q.tValija, e.pasajero, TipoEvento::FinValija);
                } else {
                    empezarAcomodarse(e.t, e.pasajero);
                }
                break;
            }
            case TipoEvento::FinValija:
                empezarAcomodarse(e.t, e.pasajero);
                break;
            case TipoEvento::FinAcomodarse:
                sentados[q.asiento.fila][q.asiento.lado][q.asiento.columna] = true;
                q.estado = Estado::Sentado;
                q.tSentado = e.t;
                ++cantidadSentados;
                registrar(e.t, e.pasajero, "SENTADO");
                liberar(e.t, q.nodo);
                break;
        }
    }
    assert(cantidadSentados == n && "quedaron pasajeros sin sentarse");

    Resultado r{0.0, {}};
    r.pasajeros.reserve(n);
    for (const Pasajero& q : pax) {
        const double tIdeal = q.asiento.fila * p.mediaSalto;
        r.pasajeros.push_back({q.asiento, q.valija, q.tEntrada, q.tSentado, q.ti, (q.tSentado - q.tEntrada) / tIdeal});
        r.tb = std::max(r.tb, q.tSentado);
    }
    return r;
}
