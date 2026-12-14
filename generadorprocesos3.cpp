
#include <iostream>
#include <ctime>
#include <vector>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <conio.h>
using namespace std;

#define MIN_SPLIT 32

class Proceso {
public:
    int id, tam, cuanto, cuantoInicial, llegada;

    Proceso(int i = 0, int t = 0, int c = 0) {
        id = i;
        tam = t;
        cuanto = c;
        cuantoInicial = c;
        llegada = 0;
    }

    void imprimir() const {
        cout << "[" << id << "," << tam << "," << cuanto << "]";
    }
};

struct Bloque {
    int inicio, tam;
    bool libre;
    Proceso prcs;
};

class Estadisticas {
private:
    int procesosGenerados;

public:
    Estadisticas() {
        procesosGenerados = 0;
    }

    void registrarGenerado() {
        procesosGenerados++;
    }

    void mostrar(int terminados, int ocupada, int total) {
        float porcentaje = (ocupada * 100.0) / total;

        cout << "\n///////// ESTADISTICAS /////////\n";
        cout << "PROCESOS GENERADOS: " << procesosGenerados << endl;
        cout << "PROCESOS TERMINADOS: " << terminados << endl;
        cout << "MEMORIA OCUPADA: " << ocupada << " KB" << endl;
        cout << "PORCENTAJE DE OCUPACION: " << porcentaje << "%" << endl;
    }
};

class Memoria {
    int total, modo;
    vector<Bloque> b;

public:
    Memoria(int t, int m) {
        total = t;
        modo = m;
        Bloque hueco = {0, t, true, Proceso()};
        b.push_back(hueco);
    }

    bool asignar(Proceso p) {
        int idx = -1;

        for (int i = 0; i < b.size(); i++) {
            if (!b[i].libre || b[i].tam < p.tam) continue;

            if (modo == 1) {
                idx = i;
                break;
            }

            if (idx == -1 || b[i].tam > b[idx].tam)
                idx = i;
        }

        if (idx == -1) return false;

        int sobra = b[idx].tam - p.tam;

        if (sobra >= MIN_SPLIT) {
            Bloque resto = {
                b[idx].inicio + p.tam,
                sobra,
                true,
                Proceso()
            };

            b[idx].tam = p.tam;
            b.insert(b.begin() + idx + 1, resto);
        }

        b[idx].libre = false;
        b[idx].prcs = p;

        return true;
    }

    Proceso* buscar(int id) {
        for (int i = 0; i < b.size(); i++) {
            if (!b[i].libre && b[i].prcs.id == id)
                return &b[i].prcs;
        }

        return nullptr;
    }

    void liberar(int id) {
        for (int i = 0; i < b.size(); i++) {
            if (!b[i].libre && b[i].prcs.id == id)
                b[i].libre = true;
        }
    }

    bool condensar() {
        bool unio = false;

        for (int i = 0; i + 1 < b.size();) {
            if (b[i].libre && b[i + 1].libre) {
                b[i].tam += b[i + 1].tam;
                b.erase(b.begin() + i + 1);
                unio = true;
            } else {
                i++;
            }
        }

        return unio;
    }

    int memoriaOcupada() const {
        int ocupada = 0;

        for (int i = 0; i < b.size(); i++) {
            if (!b[i].libre)
                ocupada += b[i].tam;
        }

        return ocupada;
    }

    int getTotal() const {
        return total;
    }

    void imprimirEstado() const {
        cout << "Memoria:\n";

        for (int i = 0; i < b.size(); i++) {
            if (b[i].libre) {
                cout << "[0, " << b[i].tam << ", 0]";
            } else {
                b[i].prcs.imprimir();
            }

            if (i + 1 < b.size())
                cout << " -> ";
        }

        cout << "\n";
    }
};

class ListaRR {
    vector<int> cola;
    int terminados;

public:
    ListaRR() : terminados(0) {}

    int getTerminados() const {
        return terminados;
    }

    void encolarLista(int id) {
        cola.push_back(id);
    }

    bool estaVacia() const {
        return cola.empty();
    }

    void atenderProceso(Memoria& mem, int cuantoSis) {
        if (cola.empty()) {
            cout << "CPU ociosa\n";
            return;
        }

        int id = cola[0];
        cola.erase(cola.begin());

        Proceso* p = mem.buscar(id);

        if (!p) {
            cout << "Error: Proceso con id: " << id
                 << " no encontrado en la memoria\n";
            return;
        }

        cout << "Atendiendo proceso ";
        p->imprimir();
        cout << "\n";

        int uso = (p->cuanto < cuantoSis) ? p->cuanto : cuantoSis;
        p->cuanto -= uso;

        if (p->cuanto > 0)
            cola.push_back(id);

        if (p->cuanto == 0) {
            terminados++;

            cout << "\nDescargando proceso ["
                 << p->id << "," << p->tam << ",0]\n";

            mem.liberar(id);

            if (mem.condensar())
                cout << "\nCondensando huecos\n";
        }
    }

    void imprimirCola(Memoria& mem) const {
        cout << "Cola Round Robin:\n";

        if (cola.empty()) {
            cout << "Cola vacia\n";
            return;
        }

        for (int i = 0; i < cola.size(); i++) {
            Proceso* p = mem.buscar(cola[i]);

            if (p) {
                p->imprimir();
            } else {
                cout << "[?,?,?]";
            }

            if (i + 1 < cola.size())
                cout << " -> ";
        }

        cout << "\n";
    }
};

class Simulador {
private:
    Memoria mem;
    ListaRR cola;
    Estadisticas& estadisticas;

    int siguienteId, modo, tamMem, cuantoMax;
    int cuantoSis, tamProceso, ciclos;

    Proceso pendiente;

    Proceso generar() {
        Proceso p(
            siguienteId,
            rand() % tamProceso + 1,
            rand() % cuantoMax + 1
        );

        siguienteId++;
        estadisticas.registrarGenerado();

        return p;
    }

public:
    Simulador(int tM, int modo, int cM, int cS,
              int tP, Estadisticas& est)
        : mem(tM, modo), estadisticas(est) {

        siguienteId = 1;
        cuantoMax = cM;
        cuantoSis = cS;
        tamMem = tM;
        tamProceso = tP;
        ciclos = 0;

        pendiente = generar();
    }

    void ciclo() {
        ciclos++;

        cout << "Ciclos: " << ciclos << "\n";

        if (mem.asignar(pendiente)) {
            cola.encolarLista(pendiente.id);

            cout << "Entro: ";
            pendiente.imprimir();
            cout << "\n";

            pendiente = generar();
        } else {
            cout << "Proceso: ";
            pendiente.imprimir();
            cout << " NO cupo en la memoria, espera\n";
        }

        mem.imprimirEstado();

        if (cola.estaVacia()) {
            cout << "CPU vacia\n";
        } else {
            cola.atenderProceso(mem, cuantoSis);
            cola.imprimirCola(mem);
            mem.imprimirEstado();
            cout << "\n";
        }
    }

    void mostrarEstadisticas() {
        estadisticas.mostrar(
            cola.getTerminados(),
            mem.memoriaOcupada(),
            mem.getTotal()
        );
    }
};

int main() {
    srand(time(NULL));

    cout << "Simulador de memoria y planificador Round Robin\n";

    Estadisticas estadisticas;

    int tamMemoria, modo, cuantoSis, cuantoPrcs, tamPrcs;

    do {
        cout << "Ingrese el tamano de la memoria:\n";
        cout << "1. 1 MB\n";
        cout << "2. 4 MB\n";
        cout << "3. 8 MB\n";

        cin >> tamMemoria;

        if (tamMemoria < 1 || tamMemoria > 3)
            cout << "Opcion invalida\n";

    } while (tamMemoria < 1 || tamMemoria > 3);

    tamMemoria = (tamMemoria == 1) ? 1024 :
                 (tamMemoria == 2) ? 4096 : 8192;

    do {
        cout << "Ingrese el algoritmo de colocacion:\n";
        cout << "1. Primer Ajuste\n";
        cout << "2. Peor Ajuste\n";

        cin >> modo;

        if (modo < 1 || modo > 2)
            cout << "Opcion invalida\n";

    } while (modo < 1 || modo > 2);

    do {
        cout << "Ingrese el cuanto del sistema: ";
        cin >> cuantoSis;

        if (cuantoSis < 1)
            cout << "Opcion invalida\n";

    } while (cuantoSis < 1);

    do {
        cout << "Ingrese el cuanto maximo de los procesos: ";
        cin >> cuantoPrcs;

        if (cuantoPrcs < 1)
            cout << "Opcion invalida\n";

    } while (cuantoPrcs < 1);

    do {
        cout << "Ingrese el tamano maximo de los procesos (KB): ";
        cin >> tamPrcs;

        if (tamPrcs < 1 || tamPrcs > tamMemoria)
            cout << "Opcion invalida\n";

    } while (tamPrcs < 1 || tamPrcs > tamMemoria);

    Simulador sim(
        tamMemoria,
        modo,
        cuantoPrcs,
        cuantoSis,
        tamPrcs,
        estadisticas
    );

    bool pausado = false;
    bool salir = false;
    int vel = 1000;

    cout << "Controles: [P] pausar/reanudar | [S] salir\n\n";

    while (!salir) {
        if (!pausado)
            sim.ciclo();

        for (int t = 0; t < vel; t += 50) {
            if (_kbhit()) {
                char tecla = _getch();

                if (tecla == 'p' || tecla == 'P') {
                    pausado = !pausado;

                    cout << (pausado ?
                        "---PAUSADO--- Pulsa [p] para reanudar\n" :
                        "---REANUDADO---\n");

                } else if (tecla == 's' || tecla == 'S') {
                    salir = true;
                    break;

                } else if (tecla == '+') {
                    if (vel > 100)
                        vel -= 100;

                    cout << "Velocidad: " << vel << " ms por ciclo\n";

                } else if (tecla == '-') {
                    vel += 100;

                    cout << "Velocidad: " << vel << " ms por ciclo\n";
                }
            }

            this_thread::sleep_for(chrono::milliseconds(50));
        }
    }

    sim.mostrarEstadisticas();

    return 0;
}
