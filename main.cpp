#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_color.h>

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include <algorithm>

using namespace std;

// Aquí están todos los colores de la interfaz en hexadecimal para cambiarlos fácil
struct ConfigColores {
    // Fondo degradado de la ventana
    const char* fondoSuperior = "#02061b";
    const char* fondoInferior = "#24274b";

    // Paneles, tarjetas y bordes
    const char* panelLateral = "#141820";
    const char* tarjetaFondo = "#1E2430";
    const char* tarjetaHover = "#262E3D";
    const char* bordeSutil = "#2E3748";
    const char* bordeActivo = "#58A6FF";

    // Colores para botones, barras y alertas
    const char* acentoPrincipal = "#4DA3FF";
    const char* acentoSecundario = "#2B6CB0";
    const char* peligroRojo = "#EF4444";
    const char* peligroHover = "#DC2626";
    const char* exitoVerde = "#22C55E";
    const char* avisoAmbar = "#F59E0B";

    // Textos
    const char* textoBlanco = "#FFFFFF";
    const char* textoNormal = "#CBD5E1";
    const char* textoAtenuado = "#7C8798";
    const char* textoInfo = "#64748B";

    // Cuadros flotantes de información
    const char* tooltipFondo = "#0F131A";
    const char* tooltipBorde = "#4DA3FF";

    // Los 6 colores que se van rotando para cada proceso nuevo
    const char* arcoiris[6] = {
        "#EF4444", // Rojo
        "#F97316", // Naranja
        "#EAB308", // Amarillo
        "#22C55E", // Verde
        "#1D4ED8", // Azul rey
        "#9333EA"  // Morado
    };
} TEMA;

// Tamaño fijo de la ventana, cuadros por segundo y tamaño mínimo de hueco al dividir memoria
const int ANCHO_VENTANA = 1280;
const int ALTO_VENTANA = 720;
const double FPS = 60.0;
#define MIN_SPLIT 32

// Guarda las fuentes tipográficas en distintos tamaños y pesos
struct RecursosGraficos {
    ALLEGRO_FONT* tituloGrande = nullptr;
    ALLEGRO_FONT* tituloMedio = nullptr;
    ALLEGRO_FONT* subtitulo = nullptr;
    ALLEGRO_FONT* textoRegular = nullptr;
    ALLEGRO_FONT* textoBold = nullptr;
    ALLEGRO_FONT* textoPequeno = nullptr;
    ALLEGRO_FONT* textoMini = nullptr;
    ALLEGRO_FONT* fallbackFont = nullptr;
    bool usandoOpenSans = false;

    // Busca OpenSans en la carpeta del ejecutable o en fonts y si no está usa la fuente por defecto de Allegro
    void cargar() {
        fallbackFont = al_create_builtin_font();

        const char* rutasReg[] = { "OpenSans-Regular.ttf", "fonts/OpenSans-Regular.ttf" };
        const char* rutasBold[] = { "OpenSans-Bold.ttf", "fonts/OpenSans-Bold.ttf" };

        const char* regPath = nullptr;
        const char* boldPath = nullptr;

        for (int i = 0; i < 2; i++) {
            ALLEGRO_FONT* test = al_load_ttf_font(rutasReg[i], 16, 0);
            if (test) {
                al_destroy_font(test);
                regPath = rutasReg[i];
                break;
            }
        }
        for (int i = 0; i < 2; i++) {
            ALLEGRO_FONT* test = al_load_ttf_font(rutasBold[i], 16, 0);
            if (test) {
                al_destroy_font(test);
                boldPath = rutasBold[i];
                break;
            }
        }

        if (regPath != nullptr) {
            usandoOpenSans = true;
            const char* bPath = (boldPath != nullptr) ? boldPath : regPath;
            tituloGrande = al_load_ttf_font(bPath, 84, 0);
            tituloMedio = al_load_ttf_font(bPath, 28, 0);
            subtitulo = al_load_ttf_font(regPath, 22, 0);
            textoRegular = al_load_ttf_font(regPath, 17, 0);
            textoBold = al_load_ttf_font(bPath, 17, 0);
            textoPequeno = al_load_ttf_font(regPath, 14, 0);
            textoMini = al_load_ttf_font(regPath, 12, 0);
        }
        else {
            tituloGrande = fallbackFont;
            tituloMedio = fallbackFont;
            subtitulo = fallbackFont;
            textoRegular = fallbackFont;
            textoBold = fallbackFont;
            textoPequeno = fallbackFont;
            textoMini = fallbackFont;
        }
    }

    // Libera la memoria de las fuentes al cerrar el programa
    void liberar() {
        if (usandoOpenSans) {
            if (tituloGrande) al_destroy_font(tituloGrande);
            if (tituloMedio) al_destroy_font(tituloMedio);
            if (subtitulo) al_destroy_font(subtitulo);
            if (textoRegular) al_destroy_font(textoRegular);
            if (textoBold) al_destroy_font(textoBold);
            if (textoPequeno) al_destroy_font(textoPequeno);
            if (textoMini) al_destroy_font(textoMini);
        }
        if (fallbackFont) al_destroy_font(fallbackFont);
    }
};

// Representa cada proceso con su identificador, memoria que pide y quantums
class Proceso {
public:
    int id;
    int tam;
    int cuanto;
    int cuantoInicial;
    int llegada;

    Proceso(int i = 0, int t = 0, int c = 0, int lleg = 0) {
        this->id = i;
        this->tam = t;
        this->cuanto = c;
        this->cuantoInicial = c;
        this->llegada = lleg;
    }

    // Devuelve uno de los 6 colores del arcoíris según el id del proceso
    ALLEGRO_COLOR obtenerColor() const {
        if (this->id <= 0) return al_color_html(TEMA.bordeSutil);
        int idx = (this->id - 1) % 6;
        return al_color_html(TEMA.arcoiris[idx]);
    }

    // Calcula entre 0 y 1 cuánto lleva ejecutado el proceso para llenar su barra y onda
    float obtenerProgreso() const {
        if (this->cuantoInicial <= 0) return 0.0f;
        float ejecutado = static_cast<float>(this->cuantoInicial - this->cuanto);
        return std::max(0.0f, std::min(1.0f, ejecutado / static_cast<float>(this->cuantoInicial)));
    }
};

// Cada partición o hueco dentro de la memoria principal
struct Bloque {
    int inicio; 
    int tam;
    bool libre;
    Proceso prcs;
};

// Guarda la posición y color de un proceso que acaba de terminar para soltar partículas
struct EventoPop {
    int inicioMem;
    int tamMem;
    ALLEGRO_COLOR color;
};

// Lleva el conteo de procesos creados y el acumulado de ciclos que tardaron en atenderse
class Estadisticas {
private:
    int procesosGenerados;
    long long sumaCiclosAtencion;

public:
    Estadisticas() {
        this->procesosGenerados = 0;
        this->sumaCiclosAtencion = 0;
    }

    void reiniciar() {
        this->procesosGenerados = 0;
        this->sumaCiclosAtencion = 0;
    }

    void registrarGenerado() {
        this->procesosGenerados++;
    }

    void registrarAtencion(int ciclosTranscurridos) {
        if (ciclosTranscurridos < 1) ciclosTranscurridos = 1;
        this->sumaCiclosAtencion += ciclosTranscurridos;
    }

    int getProcesosGenerados() const {
        return this->procesosGenerados;
    }

    double obtenerTiempoMedioAtencion(int terminados) const {
        if (terminados <= 0) return 0.0;
        return static_cast<double>(this->sumaCiclosAtencion) / static_cast<double>(terminados);
    }
};

// Administra los bloques de memoria, asignación, liberación y unión de huecos
class Memoria {
private:
    int total;
    int modo; // 1 es Primer Ajuste y 2 es Peor Ajuste
    vector<Bloque> b;

public:
    Memoria(int t, int m) {
        this->total = t;
        this->modo = m;
        Bloque hueco = { 0, t, true, Proceso() };
        this->b.push_back(hueco);
    }

    // Busca un hueco disponible según el algoritmo elegido y mete el proceso
    bool asignar(Proceso p) {
        int idx = -1;

        for (int i = 0; i < static_cast<int>(this->b.size()); i++) {
            if (!this->b[i].libre || this->b[i].tam < p.tam) continue;

            if (this->modo == 1) {
                idx = i;
                break;
            }

            if (idx == -1 || this->b[i].tam > this->b[idx].tam) {
                idx = i;
            }
        }

        if (idx == -1) return false;

        int sobra = this->b[idx].tam - p.tam;

        // Si sobra suficiente espacio se parte el bloque en dos, si no el proceso absorbe el sobrante
        if (sobra >= MIN_SPLIT) {
            Bloque resto = {
                this->b[idx].inicio + p.tam,
                sobra,
                true,
                Proceso()
            };
            this->b[idx].tam = p.tam;
            this->b.insert(this->b.begin() + idx + 1, resto);
        }

        this->b[idx].libre = false;
        this->b[idx].prcs = p;
        return true;
    }

    // Busca un proceso activo por su id y regresa su puntero
    Proceso* buscar(int id) {
        for (int i = 0; i < static_cast<int>(this->b.size()); i++) {
            if (!this->b[i].libre && this->b[i].prcs.id == id) {
                return &this->b[i].prcs;
            }
        }
        return nullptr;
    }

    // Busca el bloque completo que contiene al proceso con ese id
    Bloque* buscarBloque(int id) {
        for (int i = 0; i < static_cast<int>(this->b.size()); i++) {
            if (!this->b[i].libre && this->b[i].prcs.id == id) {
                return &this->b[i];
            }
        }
        return nullptr;
    }

    // Marca como libre el bloque del proceso que ya terminó
    void liberar(int id) {
        for (int i = 0; i < static_cast<int>(this->b.size()); i++) {
            if (!this->b[i].libre && this->b[i].prcs.id == id) {
                this->b[i].libre = true;
            }
        }
    }

    // Junta dos o más huecos libres que estén pegados
    bool condensar() {
        bool unio = false;
        for (int i = 0; i + 1 < static_cast<int>(this->b.size());) {
            if (this->b[i].libre && this->b[i + 1].libre) {
                this->b[i].tam += this->b[i + 1].tam;
                this->b.erase(this->b.begin() + i + 1);
                unio = true;
            }
            else {
                i++;
            }
        }
        return unio;
    }

    int memoriaOcupada() const {
        int ocupada = 0;
        for (int i = 0; i < static_cast<int>(this->b.size()); i++) {
            if (!this->b[i].libre) {
                ocupada += this->b[i].tam;
            }
        }
        return ocupada;
    }

    int memoriaDisponible() const {
        return this->total - this->memoriaOcupada();
    }

    int getTotal() const {
        return this->total;
    }

    const vector<Bloque>& getBloques() const {
        return this->b;
    }

    int contarProcesosEnMemoria() const {
        int cont = 0;
        for (const auto& blk : this->b) {
            if (!blk.libre) cont++;
        }
        return cont;
    }

    // Calcula cuántos huecos libres hay y el tamaño del menor y del mayor
    void obtenerEstadisticasHuecos(int& numHuecos, int& masPequeno, int& masGrande) const {
        numHuecos = 0;
        masPequeno = -1;
        masGrande = 0;
        for (const auto& blk : this->b) {
            if (blk.libre) {
                numHuecos++;
                if (masPequeno == -1 || blk.tam < masPequeno) masPequeno = blk.tam;
                if (blk.tam > masGrande) masGrande = blk.tam;
            }
        }
        if (masPequeno == -1) masPequeno = 0;
    }
};

// Controla la cola de ejecución por turnos con Round Robin
class ListaRR {
private:
    vector<int> cola;
    int terminados;
    int ultimoIdAtendido;
    int tiempoUsadoUltimoTurno;

public:
    ListaRR() {
        this->terminados = 0;
        this->ultimoIdAtendido = -1;
        this->tiempoUsadoUltimoTurno = 0;
    }

    int getTerminados() const { return this->terminados; }
    const vector<int>& getCola() const { return this->cola; }
    int getUltimoIdAtendido() const { return this->ultimoIdAtendido; }
    int getTiempoUsadoUltimoTurno() const { return this->tiempoUsadoUltimoTurno; }

    void encolarLista(int id) {
        this->cola.push_back(id);
    }

    bool estaVacia() const {
        return this->cola.empty();
    }

    // Saca el primer proceso de la cola, le descuenta el quantum del sistema y lo reencola o libera
    void atenderProceso(Memoria& mem, int cuantoSis, vector<EventoPop>& pops,
        Estadisticas& est, int cicloActual) {
        if (this->cola.empty()) {
            this->ultimoIdAtendido = -1;
            this->tiempoUsadoUltimoTurno = 0;
            return;
        }

        int id = this->cola[0];
        this->cola.erase(this->cola.begin());

        Proceso* p = mem.buscar(id);
        Bloque* blk = mem.buscarBloque(id);

        if (!p || !blk) {
            this->ultimoIdAtendido = -1;
            this->tiempoUsadoUltimoTurno = 0;
            return;
        }

        this->ultimoIdAtendido = id;
        int uso = (p->cuanto < cuantoSis) ? p->cuanto : cuantoSis;
        this->tiempoUsadoUltimoTurno = uso;
        p->cuanto -= uso;

        if (p->cuanto > 0) {
            this->cola.push_back(id);
        }
        else {
            this->terminados++;
            est.registrarAtencion(cicloActual - p->llegada + 1);
            pops.push_back({ blk->inicio, blk->tam, p->obtenerColor() });
            mem.liberar(id);
            mem.condensar();
        }
    }
};

// Coordina la creación de procesos, el ingreso a memoria y el avance de ciclos
class Simulador {
private:
    Memoria mem;
    ListaRR cola;
    Estadisticas estadisticas;

    int siguienteId;
    int modo;
    int tamMem;
    int cuantoMax;
    int cuantoSis;
    int tamProceso;
    int ciclos;

    Proceso pendiente;
    Proceso ultimoEjecutadoSnapshot;
    bool huboEjecucionEnCiclo;
    bool pendienteEnEspera;

    // Crea un proceso con tamaño y quantums aleatorios dentro de los límites elegidos
    Proceso generar() {
        Proceso p(
            this->siguienteId,
            rand() % this->tamProceso + 1,
            rand() % this->cuantoMax + 1,
            this->ciclos
        );
        this->siguienteId++;
        this->estadisticas.registrarGenerado();
        return p;
    }

public:
    Simulador(int tM, int m, int cM, int cS, int tP)
        : mem(tM, m) {
        this->siguienteId = 1;
        this->modo = m;
        this->tamMem = tM;
        this->cuantoMax = cM;
        this->cuantoSis = cS;
        this->tamProceso = tP;
        this->ciclos = 0;
        this->huboEjecucionEnCiclo = false;
        this->pendienteEnEspera = false;
        this->pendiente = generar();
    }

    // Ejecuta un ciclo completo de la simulación
    void ciclo(vector<EventoPop>& pops) {
        this->ciclos++;

        // Intenta meter el proceso pendiente a memoria, si no cabe se queda esperando
        this->pendiente.llegada = this->ciclos;
        if (this->mem.asignar(this->pendiente)) {
            this->cola.encolarLista(this->pendiente.id);
            this->pendiente = generar();
            this->pendienteEnEspera = false;
        }
        else {
            this->pendienteEnEspera = true;
        }

        // Guarda los datos del proceso que va a pasar a CPU para mostrarlos en el panel izquierdo
        if (!this->cola.estaVacia()) {
            int idFrente = this->cola.getCola()[0];
            Proceso* p = this->mem.buscar(idFrente);
            if (p != nullptr) {
                this->ultimoEjecutadoSnapshot = *p;
                this->huboEjecucionEnCiclo = true;
            }
            else {
                this->huboEjecucionEnCiclo = false;
            }
        }
        else {
            this->huboEjecucionEnCiclo = false;
        }

        // Atiende el turno en Round Robin
        this->cola.atenderProceso(this->mem, this->cuantoSis, pops, this->estadisticas, this->ciclos);

        // Actualiza el cuanto restante en la vista después de ser atendido
        if (this->huboEjecucionEnCiclo) {
            Proceso* pPost = this->mem.buscar(this->ultimoEjecutadoSnapshot.id);
            if (pPost != nullptr) {
                this->ultimoEjecutadoSnapshot.cuanto = pPost->cuanto;
            }
            else {
                this->ultimoEjecutadoSnapshot.cuanto = 0;
            }
        }
    }

    const Memoria& getMemoria() const { return this->mem; }
    Memoria& getMemoriaMut() { return this->mem; }
    const ListaRR& getColaRR() const { return this->cola; }
    const Estadisticas& getEstadisticas() const { return this->estadisticas; }
    int getCiclos() const { return this->ciclos; }
    int getCuantoSis() const { return this->cuantoSis; }
    const Proceso& getPendiente() const { return this->pendiente; }
    bool hayEjecucionActiva() const { return this->huboEjecucionEnCiclo; }
    const Proceso& getUltimoEjecutado() const { return this->ultimoEjecutadoSnapshot; }
    bool estaPendienteEnEspera() const { return this->pendienteEnEspera; }
};

// Partícula individual para la animación de explosión cuando termina un proceso
struct Particula {
    float x, y;
    float vx, vy;
    float vida;
    float vidaMax;
    float radio;
    ALLEGRO_COLOR color;
};

// Administra todas las partículas activas en pantalla
class SistemaParticulas {
private:
    vector<Particula> lista;

public:
    // Genera 26 partículas del color del proceso que acaba de salir de memoria
    void emitirPop(float xInicio, float ancho, float yCentro, ALLEGRO_COLOR color) {
        int cantidad = 26;
        for (int i = 0; i < cantidad; i++) {
            float px = xInicio + static_cast<float>(rand() % std::max(1, static_cast<int>(ancho)));
            float py = yCentro + static_cast<float>((rand() % 60) - 30);
            float angulo = (static_cast<float>(rand() % 360)) * 3.14159265f / 180.0f;
            float rapidez = 60.0f + static_cast<float>(rand() % 180);

            Particula pt;
            pt.x = px;
            pt.y = py;
            pt.vx = cos(angulo) * rapidez;
            pt.vy = sin(angulo) * rapidez - 70.0f;
            pt.vidaMax = 0.55f + static_cast<float>(rand() % 35) / 100.0f;
            pt.vida = pt.vidaMax;
            pt.radio = 2.5f + static_cast<float>(rand() % 4);
            pt.color = color;
            this->lista.push_back(pt);
        }
    }

    // Mueve las partículas con gravedad y las borra cuando se desvanecen
    void actualizar(float dt) {
        for (int i = 0; i < static_cast<int>(this->lista.size());) {
            this->lista[i].x += this->lista[i].vx * dt;
            this->lista[i].y += this->lista[i].vy * dt;
            this->lista[i].vy += 260.0f * dt;
            this->lista[i].vida -= dt;

            if (this->lista[i].vida <= 0.0f) {
                this->lista.erase(this->lista.begin() + i);
            }
            else {
                i++;
            }
        }
    }

    void dibujar() const {
        for (const auto& pt : this->lista) {
            float alpha = std::max(0.0f, pt.vida / pt.vidaMax);
            unsigned char r, g, b;
            al_unmap_rgb(pt.color, &r, &g, &b);
            ALLEGRO_COLOR colFade = al_map_rgba(r, g, b, static_cast<unsigned char>(alpha * 255));
            al_draw_filled_circle(pt.x, pt.y, pt.radio * alpha + 1.0f, colFade);
        }
    }

    void limpiar() {
        this->lista.clear();
    }
};

// Pantallas disponibles en el flujo de la aplicación
enum class PantallaActual {
    INICIO,
    CONFIGURACION,
    SIMULACION,
    INFO_MEMORIA,
    FINALIZADO
};

// Datos del cuadro flotante de ayuda que aparece al pasar el mouse sobre un elemento
struct TooltipActivo {
    bool visible = false;
    float x = 0.0f;
    float y = 0.0f;
    string titulo;
    vector<string> lineas;
};

// Datos finales capturados al detener la simulación
struct ResumenFinal {
    int procesosGenerados = 0;
    int procesosTerminados = 0;
    double tiempoEjecucionSeg = 0.0;
    int ciclosTotales = 0;
    double tiempoMedioCiclos = 0.0;
    float porcentajeOcupacion = 0.0f;
    int memoriaOcupadaKB = 0;
    int memoriaTotalKB = 0;
};

// Tipos de advertencia en la pantalla de configuración
enum class TipoAvisoConfig {
    NINGUNO,
    TAMANO_MUY_PEQUENO,
    TAMANO_MAYOR_MEMORIA
};

// Revisa si el puntero del ratón está dentro de un rectángulo
static bool puntoEnRect(float px, float py, float x1, float y1, float x2, float y2) {
    return (px >= x1 && px <= x2 && py >= y1 && py <= y2);
}

// Dibuja el degradado vertical de fondo usando los dos colores del tema
static void dibujarFondoGradiente() {
    ALLEGRO_COLOR cTop = al_color_html(TEMA.fondoSuperior);
    ALLEGRO_COLOR cBot = al_color_html(TEMA.fondoInferior);

    ALLEGRO_VERTEX v[4];
    v[0] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, cTop };
    v[1] = { static_cast<float>(ANCHO_VENTANA), 0.0f, 0.0f, 0.0f, 0.0f, cTop };
    v[2] = { static_cast<float>(ANCHO_VENTANA), static_cast<float>(ALTO_VENTANA), 0.0f, 0.0f, 0.0f, cBot };
    v[3] = { 0.0f, static_cast<float>(ALTO_VENTANA), 0.0f, 0.0f, 0.0f, cBot };

    al_draw_prim(v, nullptr, nullptr, 0, 4, ALLEGRO_PRIM_TRIANGLE_FAN);
}

// Dibuja un contenedor con esquinas redondeadas y borde opcional
static void dibujarTarjetaRedondeada(float x1, float y1, float x2, float y2,
    ALLEGRO_COLOR relleno, ALLEGRO_COLOR borde,
    float radio = 10.0f, float grosorBorde = 1.5f) {
    al_draw_filled_rounded_rectangle(x1, y1, x2, y2, radio, radio, relleno);
    if (grosorBorde > 0.0f) {
        al_draw_rounded_rectangle(x1, y1, x2, y2, radio, radio, borde, grosorBorde);
    }
}

// Dibuja una opción de selección única tipo radio button con efecto hover
static void dibujarRadioButton(const RecursosGraficos& rec, float x, float y,
    const string& etiqueta, bool seleccionado,
    float mouseX, float mouseY, float& outAnchoTotal) {
    float radioExt = 8.0f;
    float cx = x + radioExt;
    float cy = y + 10.0f;

    float anchoTexto = al_get_text_width(rec.textoRegular, etiqueta.c_str());
    outAnchoTotal = (radioExt * 2.0f) + 10.0f + anchoTexto;

    bool hover = puntoEnRect(mouseX, mouseY, x - 4.0f, y - 4.0f, x + outAnchoTotal + 6.0f, y + 24.0f);

    ALLEGRO_COLOR colCirculo = seleccionado
        ? al_color_html(TEMA.acentoPrincipal)
        : (hover ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.textoAtenuado));

    ALLEGRO_COLOR colTexto = seleccionado
        ? al_color_html(TEMA.textoBlanco)
        : (hover ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.textoNormal));

    al_draw_circle(cx, cy, radioExt, colCirculo, 1.8f);
    if (seleccionado) {
        al_draw_filled_circle(cx, cy, 4.2f, al_color_html(TEMA.acentoPrincipal));
    }

    ALLEGRO_FONT* fuente = seleccionado ? rec.textoBold : rec.textoRegular;
    al_draw_text(fuente, colTexto, x + (radioExt * 2.0f) + 10.0f, y, 0, etiqueta.c_str());
}

// Dibuja un campo numérico editable con cursor parpadeante cuando tiene foco
static void dibujarCampoNumerico(const RecursosGraficos& rec,
    float x1, float y1, float x2, float y2,
    const string& valor, const string& sufijo,
    bool enfocado, bool tieneError,
    float mouseX, float mouseY, double tiempoGlobal) {
    bool hover = puntoEnRect(mouseX, mouseY, x1, y1, x2, y2);

    ALLEGRO_COLOR colBorde = tieneError
        ? al_color_html(TEMA.peligroRojo)
        : (enfocado ? al_color_html(TEMA.acentoPrincipal)
            : (hover ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.bordeSutil)));

    ALLEGRO_COLOR colFondo = enfocado
        ? al_color_html(TEMA.tarjetaHover)
        : al_color_html(TEMA.tarjetaFondo);

    dibujarTarjetaRedondeada(x1, y1, x2, y2, colFondo, colBorde, 8.0f, enfocado || tieneError ? 2.0f : 1.2f);

    float textoY = y1 + (y2 - y1) * 0.5f - 9.0f;
    string mostrar = valor;
    ALLEGRO_COLOR colTxt = al_color_html(TEMA.textoBlanco);

    if (valor.empty()) {
        mostrar = "0";
        colTxt = al_color_html(TEMA.textoAtenuado);
    }

    al_draw_text(rec.textoBold, colTxt, x1 + 14.0f, textoY, 0, mostrar.c_str());

    // Dibuja el cursor vertical parpadeando si el campo está activo
    if (enfocado) {
        int fase = static_cast<int>(tiempoGlobal * 2.2);
        if (fase % 2 == 0) {
            float anchoActual = valor.empty() ? 0.0f : al_get_text_width(rec.textoBold, valor.c_str());
            float cx = x1 + 15.0f + anchoActual;
            al_draw_line(cx, y1 + 8.0f, cx, y2 - 8.0f, al_color_html(TEMA.acentoPrincipal), 2.0f);
        }
    }

    // Unidad o etiqueta a la derecha dentro de la caja
    if (!sufijo.empty()) {
        al_draw_text(rec.textoPequeno, al_color_html(TEMA.textoAtenuado),
            x2 - 12.0f, y1 + (y2 - y1) * 0.5f - 7.0f, ALLEGRO_ALIGN_RIGHT, sufijo.c_str());
    }
}

// Dibuja el texto ( i ) centrado en cx, cy y detecta cuando el cursor pasa encima
static bool dibujarIconoInfo(const RecursosGraficos& rec, float cx, float cy,
    float mouseX, float mouseY) {
    const char* texto = "( i )";
    float ancho = al_get_text_width(rec.textoRegular, texto);
    float alto = al_get_font_line_height(rec.textoRegular);

    bool hover = puntoEnRect(mouseX, mouseY,
        cx - ancho * 0.5f - 4.0f, cy - alto * 0.5f - 4.0f,
        cx + ancho * 0.5f + 4.0f, cy + alto * 0.5f + 4.0f);

    ALLEGRO_COLOR col = hover ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.textoInfo);
    al_draw_text(rec.textoRegular, col, cx, cy - alto * 0.5f, ALLEGRO_ALIGN_CENTER, texto);
    return hover;
}

// Dibuja el cuadro flotante con título y líneas de texto ajustado para no salirse de la ventana
static void dibujarTooltipFlotante(const RecursosGraficos& rec, const TooltipActivo& tip) {
    if (!tip.visible) return;

    float padding = 14.0f;
    float altoLinea = 20.0f;
    float maxAncho = al_get_text_width(rec.textoBold, tip.titulo.c_str());

    for (const auto& l : tip.lineas) {
        float w = al_get_text_width(rec.textoPequeno, l.c_str());
        if (w > maxAncho) maxAncho = w;
    }

    float anchoBox = maxAncho + padding * 2.0f;
    float altoBox = padding * 2.0f + 24.0f + (tip.lineas.size() * altoLinea);

    float bx = tip.x + 16.0f;
    float by = tip.y - altoBox * 0.35f;
    if (bx + anchoBox > ANCHO_VENTANA - 16.0f) bx = tip.x - anchoBox - 16.0f;
    if (bx < 16.0f) bx = 16.0f;
    if (by < 16.0f) by = 16.0f;
    if (by + altoBox > ALTO_VENTANA - 16.0f) by = ALTO_VENTANA - altoBox - 16.0f;

    dibujarTarjetaRedondeada(
        bx, by, bx + anchoBox, by + altoBox,
        al_color_html(TEMA.tooltipFondo),
        al_color_html(TEMA.tooltipBorde),
        8.0f, 1.5f
    );

    al_draw_text(rec.textoBold, al_color_html(TEMA.acentoPrincipal),
        bx + padding, by + padding, 0, tip.titulo.c_str());

    float curY = by + padding + 26.0f;
    for (const auto& l : tip.lineas) {
        al_draw_text(rec.textoPequeno, al_color_html(TEMA.textoNormal),
            bx + padding, curY, 0, l.c_str());
        curY += altoLinea;
    }
}

// Dibuja un bloque ocupado en memoria con su relleno líquido ondulado según el avance del proceso
static void dibujarBloqueMemoriaConOnda(const RecursosGraficos& rec,
    float x1, float y1, float x2, float y2,
    const Bloque& blk, double tiempoAnim) {
    float ancho = x2 - x1;
    float alto = y2 - y1;
    if (ancho < 2.0f) return;

    ALLEGRO_COLOR colBase = blk.prcs.obtenerColor();

    // Fondo interno oscuro del tanque
    al_draw_filled_rectangle(x1, y1, x2, y2, al_color_html(TEMA.fondoInferior));

    // Calcula la altura del líquido según cuántos quantums lleva ejecutados
    float progreso = blk.prcs.obtenerProgreso();
    float nivelVisual = 0.08f + progreso * 0.92f;
    float yNivelBase = y2 - (alto * nivelVisual);

    // Dibuja franjas verticales con una onda senoidal en la superficie
    int pasos = std::max(8, static_cast<int>(ancho / 3.0f));
    float dx = ancho / static_cast<float>(pasos);
    float amplitud = std::min(7.0f, alto * 0.03f);
    if (progreso >= 0.99f) amplitud = 0.0f;

    for (int i = 0; i < pasos; i++) {
        float sx1 = x1 + i * dx;
        float sx2 = (i == pasos - 1) ? x2 : (sx1 + dx + 0.5f);

        float fase1 = (sx1 * 0.045f) + static_cast<float>(tiempoAnim * 4.2) + (blk.prcs.id * 1.3f);
        float sy1 = yNivelBase + sin(fase1) * amplitud;
        sy1 = std::max(y1 + 2.0f, std::min(y2, sy1));

        al_draw_filled_rectangle(sx1, sy1, sx2, y2, colBase);
    }

    // Borde del color del proceso
    al_draw_rectangle(x1 + 1.5f, y1 + 1.5f, x2 - 1.5f, y2 - 1.5f, colBase, 3.0f);

    // Muestra el nombre del proceso y su tamaño si hay espacio suficiente
    if (ancho >= 28.0f) {
        string etiqueta = "P" + to_string(blk.prcs.id);
        float cx = (x1 + x2) * 0.5f;
        float cy = (y1 + y2) * 0.5f;

        al_draw_text(rec.textoBold, al_map_rgba(0, 0, 0, 190), cx + 1.5f, cy - 9.0f,
            ALLEGRO_ALIGN_CENTER, etiqueta.c_str());
        al_draw_text(rec.textoBold, al_color_html(TEMA.textoBlanco), cx, cy - 10.5f,
            ALLEGRO_ALIGN_CENTER, etiqueta.c_str());

        if (ancho >= 68.0f) {
            string sub = to_string(blk.tam) + " KB";
            al_draw_text(rec.textoMini, al_map_rgba(0, 0, 0, 190), cx + 1.0f, cy + 11.0f,
                ALLEGRO_ALIGN_CENTER, sub.c_str());
            al_draw_text(rec.textoMini, al_color_html(TEMA.textoBlanco), cx, cy + 10.0f,
                ALLEGRO_ALIGN_CENTER, sub.c_str());
        }
    }
}

// Clase principal que maneja la ventana, eventos, pantallas y tiempos de Allegro
class AplicacionSiMP {
private:
    ALLEGRO_DISPLAY* display = nullptr;
    ALLEGRO_EVENT_QUEUE* colaEv = nullptr;
    ALLEGRO_TIMER* timerFPS = nullptr;
    RecursosGraficos rec;

    PantallaActual pantalla = PantallaActual::INICIO;
    bool ejecutando = true;
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    double tiempoGlobal = 0.0;

    // Radio buttons de la pantalla de configuración
    int idxTamMemoria = 1;    // 0 es 1MB, 1 es 4MB, 2 es 8MB
    int idxAlgoritmo = 0;     // 0 es Primer ajuste, 1 es Peor ajuste

    // Campos de texto numéricos de la pantalla de configuración
    string strQuantumSis = "2";
    string strQuantumMax = "8";
    string strTamMaxProceso = "512";
    int campoEnfocado = -1;   // -1 ninguno, 0 quantum sistema, 1 quantum proceso, 2 tamaño proceso
    int campoConError = -1;
    string mensajeErrorConfig = "";
    TipoAvisoConfig avisoConfig = TipoAvisoConfig::NINGUNO;
    int tamProcesoAjustadoFinal = 0;

    // Variables de control durante la simulación
    Simulador* simulador = nullptr;
    SistemaParticulas particulas;
    bool pausado = false;
    bool modalDetener = false;
    double tiempoSimulacionSeg = 0.0;
    double acumuladorTick = 0.0;
    int intervaloCicloMs = 800;

    // Desplazamiento vertical en la pantalla de vista textual de memoria
    float scrollInfoMemoria = 0.0f;

    // Resumen guardado al finalizar la simulación
    ResumenFinal resumenFinal;

    int obtenerValorTamMemoria() const {
        const int valores[3] = { 1024, 4096, 8192 };
        return valores[this->idxTamMemoria];
    }

    int obtenerValorAlgoritmo() const {
        return this->idxAlgoritmo + 1;
    }

    int convertirEnteroSeguro(const string& texto) const {
        if (texto.empty()) return 0;
        long long val = 0;
        for (char c : texto) {
            if (c >= '0' && c <= '9') {
                val = val * 10 + (c - '0');
                if (val > 100000000) break;
            }
        }
        return static_cast<int>(val);
    }

    // Valida los 3 campos numéricos y abre advertencias si el tamaño es muy chico o mayor a la RAM
    void intentarIniciarDesdeConfig() {
        this->campoConError = -1;
        this->mensajeErrorConfig = "";

        int qSis = convertirEnteroSeguro(this->strQuantumSis);
        int qMax = convertirEnteroSeguro(this->strQuantumMax);
        int tProc = convertirEnteroSeguro(this->strTamMaxProceso);
        int tMem = obtenerValorTamMemoria();

        if (this->strQuantumSis.empty() || qSis <= 0) {
            this->campoConError = 0;
            this->campoEnfocado = 0;
            this->mensajeErrorConfig = "Error: El quantum por tick debe ser un número entero mayor a 0.";
            return;
        }
        if (this->strQuantumMax.empty() || qMax <= 0) {
            this->campoConError = 1;
            this->campoEnfocado = 1;
            this->mensajeErrorConfig = "Error: El quantum máximo por proceso debe ser un número entero mayor a 0.";
            return;
        }
        if (this->strTamMaxProceso.empty() || tProc <= 0) {
            this->campoConError = 2;
            this->campoEnfocado = 2;
            this->mensajeErrorConfig = "Error: El tamaño máximo de proceso debe ser un número entero mayor a 0.";
            return;
        }

        // Verifica si el tamaño máximo es inferior al 0.75% de la memoria total
        double umbralMinimo = static_cast<double>(tMem) * 0.0075;
        if (static_cast<double>(tProc) < umbralMinimo) {
            this->tamProcesoAjustadoFinal = tProc;
            this->avisoConfig = TipoAvisoConfig::TAMANO_MUY_PEQUENO;
            return;
        }

        // Verifica si el tamaño máximo supera la memoria total seleccionada
        if (tProc > tMem) {
            this->tamProcesoAjustadoFinal = tMem;
            this->avisoConfig = TipoAvisoConfig::TAMANO_MAYOR_MEMORIA;
            return;
        }

        this->tamProcesoAjustadoFinal = tProc;
        iniciarNuevaSimulacion();
    }

    // Crea una instancia nueva del simulador con los parámetros confirmados y abre la pantalla 3
    void iniciarNuevaSimulacion() {
        if (this->simulador != nullptr) {
            delete this->simulador;
            this->simulador = nullptr;
        }
        this->particulas.limpiar();

        int tMem = obtenerValorTamMemoria();
        int alg = obtenerValorAlgoritmo();
        int qMax = convertirEnteroSeguro(this->strQuantumMax);
        int qSis = convertirEnteroSeguro(this->strQuantumSis);
        int tProc = (this->tamProcesoAjustadoFinal > 0)
            ? this->tamProcesoAjustadoFinal
            : std::min(convertirEnteroSeguro(this->strTamMaxProceso), tMem);

        this->simulador = new Simulador(tMem, alg, qMax, qSis, tProc);
        this->pausado = false;
        this->modalDetener = false;
        this->avisoConfig = TipoAvisoConfig::NINGUNO;
        this->tiempoSimulacionSeg = 0.0;
        this->acumuladorTick = 0.0;
        this->intervaloCicloMs = 800;
        this->scrollInfoMemoria = 0.0f;
        this->pantalla = PantallaActual::SIMULACION;
    }

    // Guarda las estadísticas finales, limpia el simulador y abre la pantalla de resumen
    void finalizarSimulacion() {
        if (this->simulador != nullptr) {
            const Memoria& mem = this->simulador->getMemoria();
            int terminados = this->simulador->getColaRR().getTerminados();
            int totalKB = mem.getTotal();
            int ocupadaKB = mem.memoriaOcupada();

            this->resumenFinal.procesosGenerados = this->simulador->getEstadisticas().getProcesosGenerados();
            this->resumenFinal.procesosTerminados = terminados;
            this->resumenFinal.tiempoEjecucionSeg = this->tiempoSimulacionSeg;
            this->resumenFinal.ciclosTotales = this->simulador->getCiclos();
            this->resumenFinal.tiempoMedioCiclos = this->simulador->getEstadisticas().obtenerTiempoMedioAtencion(terminados);
            this->resumenFinal.memoriaOcupadaKB = ocupadaKB;
            this->resumenFinal.memoriaTotalKB = totalKB;
            this->resumenFinal.porcentajeOcupacion = (totalKB > 0)
                ? (static_cast<float>(ocupadaKB) * 100.0f / static_cast<float>(totalKB))
                : 0.0f;

            delete this->simulador;
            this->simulador = nullptr;
        }
        this->particulas.limpiar();
        this->modalDetener = false;
        this->pausado = false;
        this->pantalla = PantallaActual::FINALIZADO;
    }

    // Detecta clics en Iniciar o Salir en la pantalla 1
    void manejarClicInicio() {
        if (puntoEnRect(this->mouseX, this->mouseY, 530.0f, 415.0f, 750.0f, 460.0f)) {
            this->campoEnfocado = -1;
            this->campoConError = -1;
            this->mensajeErrorConfig = "";
            this->avisoConfig = TipoAvisoConfig::NINGUNO;
            this->pantalla = PantallaActual::CONFIGURACION;
        }
        else if (puntoEnRect(this->mouseX, this->mouseY, 530.0f, 480.0f, 750.0f, 525.0f)) {
            this->ejecutando = false;
        }
    }

    // Dibuja la portada de SiMP con efecto hover en las opciones y el botón ( i )
    void dibujarPantallaInicio() {
        dibujarFondoGradiente();

        float cx = ANCHO_VENTANA * 0.5f;

        al_draw_text(this->rec.tituloGrande, al_color_html(TEMA.textoBlanco),
            cx, 175.0f, ALLEGRO_ALIGN_CENTER, "SiMP");
        al_draw_text(this->rec.subtitulo, al_color_html(TEMA.textoNormal),
            cx, 285.0f, ALLEGRO_ALIGN_CENTER, "Simulador de Memoria y Planeación");

        // Opción Iniciar
        bool hoverIniciar = puntoEnRect(this->mouseX, this->mouseY, 530.0f, 415.0f, 750.0f, 460.0f);
        ALLEGRO_COLOR colIniciar = hoverIniciar
            ? al_color_html(TEMA.textoBlanco)
            : al_color_html(TEMA.textoAtenuado);
        ALLEGRO_FONT* fntIniciar = hoverIniciar ? this->rec.textoBold : this->rec.textoRegular;
        al_draw_text(fntIniciar, colIniciar, cx, 428.0f, ALLEGRO_ALIGN_CENTER, "<   Iniciar   >");

        // Opción Salir
        bool hoverSalir = puntoEnRect(this->mouseX, this->mouseY, 530.0f, 480.0f, 750.0f, 525.0f);
        ALLEGRO_COLOR colSalir = hoverSalir
            ? al_color_html(TEMA.textoBlanco)
            : al_color_html(TEMA.textoAtenuado);
        ALLEGRO_FONT* fntSalir = hoverSalir ? this->rec.textoBold : this->rec.textoRegular;
        al_draw_text(fntSalir, colSalir, cx, 493.0f, ALLEGRO_ALIGN_CENTER, "<   Salir   >");

        // Ícono ( i ) en la esquina inferior izquierda
        TooltipActivo tip;
        if (dibujarIconoInfo(this->rec, 70.0f, ALTO_VENTANA - 55.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 70.0f;
            tip.y = ALTO_VENTANA - 75.0f;
            tip.titulo = "Acerca de SiMP";
            tip.lineas = {
                "Simulador visual de asignación dinámica de memoria",
                "(Primer y Peor Ajuste) y planificación Round Robin.",
                "Tipografía: Open Sans | Motor gráfico: Allegro 5"
            };
        }
        dibujarTooltipFlotante(this->rec, tip);
    }

    // Maneja clics en radio buttons, cajas de texto, advertencias y botón Iniciar de la pantalla 2
    void manejarClicConfiguracion() {
        // Si hay una advertencia abierta atiende únicamente Continuar o Editar
        if (this->avisoConfig != TipoAvisoConfig::NINGUNO) {
            float mw = 540.0f, mh = 235.0f;
            float mx1 = (ANCHO_VENTANA - mw) * 0.5f;
            float my1 = (ALTO_VENTANA - mh) * 0.5f;

            // Botón Continuar
            if (puntoEnRect(this->mouseX, this->mouseY, mx1 + 55.0f, my1 + 158.0f, mx1 + 245.0f, my1 + 205.0f)) {
                iniciarNuevaSimulacion();
            }
            // Botón Editar: cierra el aviso y le da foco directo al campo de tamaño de proceso
            else if (puntoEnRect(this->mouseX, this->mouseY, mx1 + 295.0f, my1 + 158.0f, mx1 + 485.0f, my1 + 205.0f)) {
                this->avisoConfig = TipoAvisoConfig::NINGUNO;
                this->campoEnfocado = 2;
            }
            return;
        }

        // Botón X superior derecho (regresa a Inicio)
        if (puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 8.0f, ANCHO_VENTANA - 10.0f, 48.0f)) {
            this->pantalla = PantallaActual::INICIO;
            return;
        }

        // Botón Iniciar (inferior derecho)
        if (puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 245.0f, ALTO_VENTANA - 82.0f,
            ANCHO_VENTANA - 38.0f, ALTO_VENTANA - 24.0f)) {
            intentarIniciarDesdeConfig();
            return;
        }

        // Radio buttons de tamaño de memoria
        float xOpts1[3] = { 72.0f, 260.0f, 450.0f };
        for (int i = 0; i < 3; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts1[i] - 8.0f, 118.0f, xOpts1[i] + 145.0f, 152.0f)) {
                this->idxTamMemoria = i;
            }
        }

        // Radio buttons de algoritmo de colocación
        float xOpts2[2] = { 72.0f, 340.0f };
        for (int i = 0; i < 2; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts2[i] - 8.0f, 238.0f, xOpts2[i] + 180.0f, 272.0f)) {
                this->idxAlgoritmo = i;
            }
        }

        // Detecta clic en alguno de los 3 campos de texto numéricos para darles foco
        this->campoEnfocado = -1;
        if (puntoEnRect(this->mouseX, this->mouseY, 72.0f, 356.0f, 310.0f, 396.0f)) {
            this->campoEnfocado = 0;
        }
        else if (puntoEnRect(this->mouseX, this->mouseY, 72.0f, 476.0f, 310.0f, 516.0f)) {
            this->campoEnfocado = 1;
        }
        else if (puntoEnRect(this->mouseX, this->mouseY, 72.0f, 596.0f, 310.0f, 636.0f)) {
            this->campoEnfocado = 2;
        }
    }

    // Procesa la entrada de teclado para los campos numéricos de la pantalla 2
    void manejarTecladoConfiguracion(const ALLEGRO_EVENT& ev) {
        if (this->avisoConfig != TipoAvisoConfig::NINGUNO) {
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                this->avisoConfig = TipoAvisoConfig::NINGUNO;
                this->campoEnfocado = 2;
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER || ev.keyboard.keycode == ALLEGRO_KEY_PAD_ENTER) {
                iniciarNuevaSimulacion();
            }
            return;
        }

        // Tecla Tab cambia el foco entre los 3 campos numéricos
        if (ev.keyboard.keycode == ALLEGRO_KEY_TAB) {
            if (this->campoEnfocado < 0 || this->campoEnfocado >= 2) this->campoEnfocado = 0;
            else this->campoEnfocado++;
            return;
        }

        if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER || ev.keyboard.keycode == ALLEGRO_KEY_PAD_ENTER) {
            intentarIniciarDesdeConfig();
            return;
        }

        if (this->campoEnfocado < 0 || this->campoEnfocado > 2) return;

        string* destino = nullptr;
        if (this->campoEnfocado == 0) destino = &this->strQuantumSis;
        else if (this->campoEnfocado == 1) destino = &this->strQuantumMax;
        else if (this->campoEnfocado == 2) destino = &this->strTamMaxProceso;

        if (!destino) return;

        // Borrar último dígito con Backspace
        if (ev.keyboard.keycode == ALLEGRO_KEY_BACKSPACE) {
            if (!destino->empty()) {
                destino->pop_back();
                this->campoConError = -1;
                this->mensajeErrorConfig = "";
            }
            return;
        }

        // Solo acepta dígitos del 0 al 9 (ignora letras, puntos decimales y símbolos)
        int uni = ev.keyboard.unichar;
        if (uni >= '0' && uni <= '9') {
            if (destino->size() < 6) {
                // Evita ceros a la izquierda innecesarios
                if (*destino == "0") {
                    destino->clear();
                }
                destino->push_back(static_cast<char>(uni));
                this->campoConError = -1;
                this->mensajeErrorConfig = "";
            }
        }
    }

    // Dibuja los radio buttons, los 3 campos numéricos, los íconos ( i ) y los modales de aviso
    void dibujarPantallaConfiguracion() {
        dibujarFondoGradiente();

        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            28.0f, 14.0f, 0, "Seleccione las propiedades de la memoria");

        bool hoverX = puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 8.0f, ANCHO_VENTANA - 10.0f, 48.0f);
        al_draw_text(this->rec.tituloMedio,
            hoverX ? al_color_html(TEMA.peligroRojo) : al_color_html(TEMA.textoAtenuado),
            ANCHO_VENTANA - 32.0f, 14.0f, ALLEGRO_ALIGN_CENTER, "X");

        al_draw_line(0.0f, 56.0f, ANCHO_VENTANA, 56.0f, al_color_html(TEMA.bordeSutil), 1.5f);

        TooltipActivo tip;
        float anchoDummy = 0.0f;

        // Sección 1: Tamaño de la memoria (Radio buttons)
        // Si quieren mover el ( i ) de esta fila cambien 445.0f (X) y 92.0f (Y)
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 76.0f, 0, "Tamaño de la memoria");
        if (dibujarIconoInfo(this->rec, 445.0f, 92.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 445.0f; tip.y = 92.0f;
            tip.titulo = "Capacidad Total de RAM";
            tip.lineas = {
                "Define el espacio total disponible (1024, 4096 u 8192 KB).",
                "Limita cuántos procesos simultáneos caben antes de",
                "que entren en espera por falta de espacio continuo."
            };
        }
        const char* lblMem[3] = { "1 MB (1024 KB)", "4 MB (4096 KB)", "8 MB (8192 KB)" };
        float xOpts1[3] = { 72.0f, 260.0f, 450.0f };
        for (int i = 0; i < 3; i++) {
            dibujarRadioButton(this->rec, xOpts1[i], 124.0f, lblMem[i], (this->idxTamMemoria == i),
                this->mouseX, this->mouseY, anchoDummy);
        }
        al_draw_line(0.0f, 174.0f, ANCHO_VENTANA, 174.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Sección 2: Algoritmo de colocación (Radio buttons)
        // Si quieren mover el ( i ) de esta fila cambien 460.0f (X) y 210.0f (Y)
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 194.0f, 0, "Algoritmo de colocación");
        if (dibujarIconoInfo(this->rec, 460.0f, 210.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 460.0f; tip.y = 210.0f;
            tip.titulo = "Estrategia de Asignación de Huecos";
            tip.lineas = {
                "Primer ajuste: asigna el primer hueco libre donde quepa.",
                "Peor ajuste: busca el hueco libre más grande disponible",
                "para dejar residuos reutilizables (MIN_SPLIT = 32 KB)."
            };
        }
        const char* lblAlg[2] = { "Primer ajuste", "Peor ajuste" };
        float xOpts2[2] = { 72.0f, 340.0f };
        for (int i = 0; i < 2; i++) {
            dibujarRadioButton(this->rec, xOpts2[i], 244.0f, lblAlg[i], (this->idxAlgoritmo == i),
                this->mouseX, this->mouseY, anchoDummy);
        }
        al_draw_line(0.0f, 294.0f, ANCHO_VENTANA, 294.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Sección 3: Quantum por tick (Campo numérico)
        // Si quieren mover el ( i ) de esta fila cambien 495.0f (X) y 330.0f (Y)
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 314.0f, 0, "Quantum por tick (Sistema)");
        if (dibujarIconoInfo(this->rec, 495.0f, 330.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 495.0f; tip.y = 330.0f;
            tip.titulo = "Quantum del Planificador Round Robin";
            tip.lineas = {
                "Escribe un número entero mayor a 0.",
                "Define cuántas unidades de tiempo otorga la CPU",
                "a cada proceso por turno antes de rotarlo."
            };
        }
        dibujarCampoNumerico(this->rec, 72.0f, 356.0f, 310.0f, 396.0f,
            this->strQuantumSis, "ticks",
            (this->campoEnfocado == 0), (this->campoConError == 0),
            this->mouseX, this->mouseY, this->tiempoGlobal);
        al_draw_line(0.0f, 414.0f, ANCHO_VENTANA, 414.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Sección 4: Quantum máximo por proceso (Campo numérico)
        // Si quieren mover el ( i ) de esta fila cambien 545.0f (X) y 450.0f (Y)
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 434.0f, 0, "Quantum máximo por proceso");
        if (dibujarIconoInfo(this->rec, 545.0f, 450.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 545.0f; tip.y = 450.0f;
            tip.titulo = "Duración Máxima de los Procesos";
            tip.lineas = {
                "Escribe un número entero mayor a 0.",
                "Límite superior de quantums requeridos al generar",
                "cada proceso aleatorio."
            };
        }
        dibujarCampoNumerico(this->rec, 72.0f, 476.0f, 310.0f, 516.0f,
            this->strQuantumMax, "quantums",
            (this->campoEnfocado == 1), (this->campoConError == 1),
            this->mouseX, this->mouseY, this->tiempoGlobal);
        al_draw_line(0.0f, 534.0f, ANCHO_VENTANA, 534.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Sección 5: Tamaño máximo por proceso (Campo numérico)
        // Si quieren mover el ( i ) de esta fila cambien 575.0f (X) y 570.0f (Y)
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 554.0f, 0, "Tamaño máximo de proceso (KB)");
        if (dibujarIconoInfo(this->rec, 575.0f, 570.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 575.0f; tip.y = 570.0f;
            tip.titulo = "Tamaño Máximo de Partición";
            tip.lineas = {
                "Escribe un número entero en KB mayor a 0.",
                "Si es menor al 0.75% de la RAM puede no verse en pantalla.",
                "Si supera la RAM total se ajustará al máximo disponible."
            };
        }
        dibujarCampoNumerico(this->rec, 72.0f, 596.0f, 310.0f, 636.0f,
            this->strTamMaxProceso, "KB",
            (this->campoEnfocado == 2), (this->campoConError == 2),
            this->mouseX, this->mouseY, this->tiempoGlobal);

        // Mensaje de error de validación (número 0 o campo vacío)
        if (!this->mensajeErrorConfig.empty()) {
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.peligroRojo),
                72.0f, 658.0f, 0, this->mensajeErrorConfig.c_str());
        }
        else {
            al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado),
                72.0f, 660.0f, 0, "Haz clic en cada recuadro para escribir solo números enteros positivos.");
        }

        // Botón Iniciar en la esquina inferior derecha
        float bx1 = ANCHO_VENTANA - 245.0f;
        float by1 = ALTO_VENTANA - 82.0f;
        float bx2 = ANCHO_VENTANA - 38.0f;
        float by2 = ALTO_VENTANA - 24.0f;
        bool hoverBtn = puntoEnRect(this->mouseX, this->mouseY, bx1, by1, bx2, by2);

        dibujarTarjetaRedondeada(
            bx1, by1, bx2, by2,
            hoverBtn ? al_color_html(TEMA.acentoPrincipal) : al_color_html(TEMA.tarjetaFondo),
            hoverBtn ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.bordeSutil),
            12.0f, 1.5f
        );
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            (bx1 + bx2) * 0.5f, by1 + 13.0f, ALLEGRO_ALIGN_CENTER, "Iniciar");

        if (this->avisoConfig == TipoAvisoConfig::NINGUNO) {
            dibujarTooltipFlotante(this->rec, tip);
        }

        // Modal de advertencia por tamaño muy pequeño (< 0.75% RAM) o mayor a la RAM
        if (this->avisoConfig != TipoAvisoConfig::NINGUNO) {
            al_draw_filled_rectangle(0.0f, 0.0f, ANCHO_VENTANA, ALTO_VENTANA, al_map_rgba(0, 0, 0, 185));

            float mw = 540.0f, mh = 235.0f;
            float mx1 = (ANCHO_VENTANA - mw) * 0.5f;
            float my1 = (ALTO_VENTANA - mh) * 0.5f;
            float mx2 = mx1 + mw;
            float my2 = my1 + mh;

            dibujarTarjetaRedondeada(mx1, my1, mx2, my2,
                al_color_html(TEMA.panelLateral),
                al_color_html(TEMA.avisoAmbar), 14.0f, 2.0f);

            if (this->avisoConfig == TipoAvisoConfig::TAMANO_MUY_PEQUENO) {
                al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.avisoAmbar),
                    (mx1 + mx2) * 0.5f, my1 + 22.0f, ALLEGRO_ALIGN_CENTER, "Advertencia de tamaño");
                al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoNormal),
                    (mx1 + mx2) * 0.5f, my1 + 68.0f, ALLEGRO_ALIGN_CENTER,
                    "El tamaño máximo de proceso es muy pequeño,");
                al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoNormal),
                    (mx1 + mx2) * 0.5f, my1 + 94.0f, ALLEGRO_ALIGN_CENTER,
                    "puede ser que los procesos no aparezcan visualmente en pantalla.");
            }
            else {
                string msgAjuste = "Se tomará el tamaño máximo de la memoria (" +
                    to_string(obtenerValorTamMemoria()) + " KB) en su lugar.";
                al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.avisoAmbar),
                    (mx1 + mx2) * 0.5f, my1 + 22.0f, ALLEGRO_ALIGN_CENTER, "Tamaño excede la memoria");
                al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoNormal),
                    (mx1 + mx2) * 0.5f, my1 + 68.0f, ALLEGRO_ALIGN_CENTER,
                    "El tamaño ingresado es mayor que la memoria total.");
                al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoNormal),
                    (mx1 + mx2) * 0.5f, my1 + 94.0f, ALLEGRO_ALIGN_CENTER,
                    msgAjuste.c_str());
            }

            // Botón Continuar
            bool hoverCont = puntoEnRect(this->mouseX, this->mouseY, mx1 + 55.0f, my1 + 158.0f, mx1 + 245.0f, my1 + 205.0f);
            dibujarTarjetaRedondeada(mx1 + 55.0f, my1 + 158.0f, mx1 + 245.0f, my1 + 205.0f,
                hoverCont ? al_color_html(TEMA.acentoPrincipal) : al_color_html(TEMA.acentoSecundario),
                al_color_html(TEMA.textoBlanco), 8.0f, 1.0f);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
                mx1 + 150.0f, my1 + 172.0f, ALLEGRO_ALIGN_CENTER, "Continuar");

            // Botón Editar
            bool hoverEdit = puntoEnRect(this->mouseX, this->mouseY, mx1 + 295.0f, my1 + 158.0f, mx1 + 485.0f, my1 + 205.0f);
            dibujarTarjetaRedondeada(mx1 + 295.0f, my1 + 158.0f, mx1 + 485.0f, my1 + 205.0f,
                hoverEdit ? al_color_html(TEMA.tarjetaHover) : al_color_html(TEMA.tarjetaFondo),
                al_color_html(TEMA.bordeSutil), 8.0f, 1.0f);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
                mx1 + 390.0f, my1 + 172.0f, ALLEGRO_ALIGN_CENTER, "Editar");
        }
    }

    // Maneja los clics en Pausar, Detener, +Información, el cuadro de confirmación y velocidad
    void manejarClicSimulacion() {
        if (this->simulador == nullptr) return;

        // Si el aviso de confirmación está abierto bloquea todo lo demás hasta elegir Sí o No
        if (this->modalDetener) {
            float mw = 460.0f, mh = 210.0f;
            float mx1 = (ANCHO_VENTANA - mw) * 0.5f;
            float my1 = (ALTO_VENTANA - mh) * 0.5f;

            if (puntoEnRect(this->mouseX, this->mouseY, mx1 + 45.0f, my1 + 135.0f, mx1 + 210.0f, my1 + 182.0f)) {
                finalizarSimulacion();
            }
            else if (puntoEnRect(this->mouseX, this->mouseY, mx1 + 250.0f, my1 + 135.0f, mx1 + 415.0f, my1 + 182.0f)) {
                this->modalDetener = false;
            }
            return;
        }

        // Botón +Información junto al encabezado de Memoria
        if (puntoEnRect(this->mouseX, this->mouseY, 415.0f, 62.0f, 575.0f, 96.0f)) {
            this->pausado = true;
            this->scrollInfoMemoria = 0.0f;
            this->pantalla = PantallaActual::INFO_MEMORIA;
            return;
        }

        // Botón X superior derecho
        if (puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 6.0f, ANCHO_VENTANA - 10.0f, 44.0f)) {
            this->pausado = true;
            this->modalDetener = true;
            return;
        }

        // Botón Pausar o Continuar
        float bxPausa1 = 766.0f, byPausa1 = 415.0f, bxPausa2 = 1002.0f, byPausa2 = 486.0f;
        if (puntoEnRect(this->mouseX, this->mouseY, bxPausa1, byPausa1, bxPausa2, byPausa2)) {
            this->pausado = !this->pausado;
            return;
        }

        // Botón Detener
        float bxDet1 = 1018.0f, byDet1 = 415.0f, bxDet2 = 1254.0f, byDet2 = 486.0f;
        if (puntoEnRect(this->mouseX, this->mouseY, bxDet1, byDet1, bxDet2, byDet2)) {
            this->pausado = true;
            this->modalDetener = true;
            return;
        }

        // Botones menos y más para ajustar la velocidad de los ciclos
        if (puntoEnRect(this->mouseX, this->mouseY, 695.0f, 556.0f, 718.0f, 578.0f)) {
            if (this->intervaloCicloMs < 2500) this->intervaloCicloMs += 150;
        }
        else if (puntoEnRect(this->mouseX, this->mouseY, 722.0f, 556.0f, 745.0f, 578.0f)) {
            if (this->intervaloCicloMs > 150) this->intervaloCicloMs -= 150;
        }
    }

    // Avanza el reloj y ejecuta ciclos de simulación cuando no está en pausa
    void actualizarSimulacion(float dt) {
        if (this->simulador == nullptr) return;

        this->particulas.actualizar(dt);

        if (!this->pausado && !this->modalDetener) {
            this->tiempoSimulacionSeg += dt;
            this->acumuladorTick += (dt * 1000.0);

            if (this->acumuladorTick >= static_cast<double>(this->intervaloCicloMs)) {
                this->acumuladorTick = 0.0;

                vector<EventoPop> pops;
                this->simulador->ciclo(pops);

                // Dispara partículas en la posición exacta del proceso que terminó
                float memX1 = 262.0f;
                float memAncho = 992.0f;
                float memYCentro = 225.0f;
                float totalMem = static_cast<float>(this->simulador->getMemoria().getTotal());

                for (const auto& pop : pops) {
                    float px = memX1 + (static_cast<float>(pop.inicioMem) / totalMem) * memAncho;
                    float pw = (static_cast<float>(pop.tamMem) / totalMem) * memAncho;
                    this->particulas.emitirPop(px, pw, memYCentro, pop.color);
                }
            }
        }
    }

    // Dibuja toda la interfaz principal de simulación con Round Robin, Memoria y Estadísticas
    void dibujarPantallaSimulacion() {
        dibujarFondoGradiente();
        if (this->simulador == nullptr) return;

        // Barra superior
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 38.0f, 10.0f, 0, "SiMP");
        bool hoverX = puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 6.0f, ANCHO_VENTANA - 10.0f, 44.0f);
        al_draw_text(this->rec.tituloMedio,
            hoverX ? al_color_html(TEMA.peligroRojo) : al_color_html(TEMA.textoAtenuado),
            ANCHO_VENTANA - 32.0f, 10.0f, ALLEGRO_ALIGN_CENTER, "X");
        al_draw_line(0.0f, 48.0f, ANCHO_VENTANA, 48.0f, al_color_html(TEMA.bordeSutil), 1.5f);

        // Panel izquierdo de Round Robin
        float panelIzqAncho = 236.0f;
        al_draw_filled_rectangle(0.0f, 49.0f, panelIzqAncho, ALTO_VENTANA, al_color_html(TEMA.panelLateral));
        al_draw_line(panelIzqAncho, 48.0f, panelIzqAncho, ALTO_VENTANA, al_color_html(TEMA.bordeSutil), 1.5f);

        al_draw_text(this->rec.subtitulo, al_color_html(TEMA.textoBlanco), 18.0f, 66.0f, 0, "Round Robin");

        // Proceso actualmente en ejecución
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            18.0f, 105.0f, 0, "En ejecución:");
        dibujarTarjetaRedondeada(18.0f, 128.0f, 218.0f, 166.0f,
            al_color_html(TEMA.tarjetaFondo),
            al_color_html(TEMA.bordeSutil), 10.0f, 1.0f);

        ALLEGRO_COLOR colActivo = al_color_html(TEMA.acentoPrincipal);
        string txtEjecucion = "CPU Ociosa";
        string txtQuantumFrac = "0 / 0";
        float fracQuantum = 0.0f;

        if (this->simulador->hayEjecucionActiva()) {
            const Proceso& pAct = this->simulador->getUltimoEjecutado();
            colActivo = pAct.obtenerColor();
            int ejecutado = pAct.cuantoInicial - pAct.cuanto;
            txtEjecucion = "Proceso P" + to_string(pAct.id) + " (" + to_string(pAct.tam) + " KB)";
            txtQuantumFrac = to_string(ejecutado) + " / " + to_string(pAct.cuantoInicial);
            fracQuantum = pAct.obtenerProgreso();

            al_draw_filled_circle(34.0f, 147.0f, 6.0f, colActivo);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 48.0f, 138.0f, 0, txtEjecucion.c_str());
        }
        else {
            al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoAtenuado), 30.0f, 138.0f, 0, txtEjecucion.c_str());
        }

        // Barra de progreso de quantums del proceso activo
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal), 18.0f, 178.0f, 0, "Quantum:");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoBlanco), 218.0f, 178.0f,
            ALLEGRO_ALIGN_RIGHT, txtQuantumFrac.c_str());

        float qx1 = 18.0f, qy1 = 200.0f, qx2 = 218.0f, qy2 = 214.0f;
        al_draw_rounded_rectangle(qx1, qy1, qx2, qy2, 7.0f, 7.0f, al_color_html(TEMA.bordeSutil), 1.5f);
        if (fracQuantum > 0.0f) {
            float fillX = qx1 + 2.0f + (qx2 - qx1 - 4.0f) * fracQuantum;
            al_draw_filled_rounded_rectangle(qx1 + 2.0f, qy1 + 2.0f, std::max(qx1 + 10.0f, fillX), qy2 - 2.0f,
                5.0f, 5.0f, colActivo);
        }

        string txtTurno = "Tiempo usado en este turno: " +
            to_string(this->simulador->getColaRR().getTiempoUsadoUltimoTurno());
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal), 18.0f, 228.0f, 0, txtTurno.c_str());

        al_draw_line(18.0f, 265.0f, 218.0f, 265.0f, al_color_html(TEMA.bordeSutil), 1.2f);

        // Lista visual de los siguientes 5 procesos en la cola de ejecución
        const vector<int>& colaIds = this->simulador->getColaRR().getCola();
        string tituloCola = "Cola de ejecución (" + to_string(colaIds.size()) + "):";
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 18.0f, 282.0f, 0, tituloCola.c_str());

        float slotY = 312.0f;
        float slotAlto = 64.0f;
        float slotGap = 12.0f;

        for (int i = 0; i < 5; i++) {
            float sy1 = slotY + i * (slotAlto + slotGap);
            float sy2 = sy1 + slotAlto;

            if (i < static_cast<int>(colaIds.size())) {
                Proceso* pCola = this->simulador->getMemoriaMut().buscar(colaIds[i]);
                ALLEGRO_COLOR colItem = pCola ? pCola->obtenerColor() : al_color_html(TEMA.acentoPrincipal);

                dibujarTarjetaRedondeada(18.0f, sy1, 218.0f, sy2,
                    al_color_html(TEMA.tarjetaFondo), colItem, 10.0f, 1.8f);
                al_draw_filled_rounded_rectangle(18.0f, sy1, 28.0f, sy2, 4.0f, 4.0f, colItem);

                if (pCola) {
                    string l1 = "P" + to_string(pCola->id) + "  (" + to_string(pCola->tam) + " KB)";
                    string l2 = "Restante: " + to_string(pCola->cuanto) + " / " + to_string(pCola->cuantoInicial) + " q";
                    al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 38.0f, sy1 + 11.0f, 0, l1.c_str());
                    al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal), 38.0f, sy1 + 35.0f, 0, l2.c_str());
                }
            }
            else {
                dibujarTarjetaRedondeada(18.0f, sy1, 218.0f, sy2,
                    al_color_html(TEMA.tarjetaFondo),
                    al_color_html(TEMA.bordeSutil), 10.0f, 0.8f);
            }
        }

        // Área superior derecha: Mapa gráfico de la memoria
        const Memoria& mem = this->simulador->getMemoria();
        int totalMemKB = mem.getTotal();
        int ocupadaKB = mem.memoriaOcupada();
        int dispKB = mem.memoriaDisponible();
        float pctUso = (totalMemKB > 0) ? (static_cast<float>(ocupadaKB) * 100.0f / static_cast<float>(totalMemKB)) : 0.0f;

        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 262.0f, 64.0f, 0, "Memoria");

        // Botón +Información al lado del título Memoria
        bool hoverMasInfo = puntoEnRect(this->mouseX, this->mouseY, 415.0f, 62.0f, 575.0f, 96.0f);
        dibujarTarjetaRedondeada(415.0f, 62.0f, 575.0f, 96.0f,
            hoverMasInfo ? al_color_html(TEMA.acentoPrincipal) : al_color_html(TEMA.tarjetaFondo),
            hoverMasInfo ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.bordeActivo),
            8.0f, 1.4f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
            495.0f, 69.0f, ALLEGRO_ALIGN_CENTER, "+Información");

        string strCapacidad = to_string(totalMemKB / 1024) + "MB (" + to_string(totalMemKB) + " KB)";
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            1254.0f, 64.0f, ALLEGRO_ALIGN_RIGHT, strCapacidad.c_str());

        float memX1 = 262.0f, memY1 = 104.0f, memX2 = 1254.0f, memY2 = 345.0f;
        float memAncho = memX2 - memX1;
        al_draw_filled_rectangle(memX1, memY1, memX2, memY2, al_color_html(TEMA.panelLateral));
        al_draw_rectangle(memX1, memY1, memX2, memY2, al_color_html(TEMA.textoAtenuado), 1.5f);

        // Dibuja cada bloque proporcional a su tamaño y prepara el tooltip si el cursor está encima
        TooltipActivo tipProceso;
        const vector<Bloque>& bloques = mem.getBloques();

        for (const auto& blk : bloques) {
            float bx1 = memX1 + (static_cast<float>(blk.inicio) / static_cast<float>(totalMemKB)) * memAncho;
            float bx2 = memX1 + (static_cast<float>(blk.inicio + blk.tam) / static_cast<float>(totalMemKB)) * memAncho;

            if (!blk.libre) {
                dibujarBloqueMemoriaConOnda(this->rec, bx1 + 2.0f, memY1 + 3.0f, bx2 - 2.0f, memY2 - 3.0f,
                    blk, this->tiempoGlobal);

                // Si el ratón pasa sobre el proceso muestra su ficha con id, tamaño y quantums
                if (!this->modalDetener && puntoEnRect(this->mouseX, this->mouseY, bx1, memY1, bx2, memY2)) {
                    al_draw_rectangle(bx1 + 1.5f, memY1 + 1.5f, bx2 - 1.5f, memY2 - 1.5f,
                        al_color_html(TEMA.textoBlanco), 2.5f);

                    int qEjecutado = blk.prcs.cuantoInicial - blk.prcs.cuanto;
                    tipProceso.visible = true;
                    tipProceso.x = this->mouseX;
                    tipProceso.y = this->mouseY;
                    tipProceso.titulo = "Proceso P" + to_string(blk.prcs.id);
                    tipProceso.lineas = {
                        "Tamaño: " + to_string(blk.prcs.tam) + " KB (Bloque: " + to_string(blk.tam) + " KB)",
                        "Quantums restantes: " + to_string(blk.prcs.cuanto) + " de " + to_string(blk.prcs.cuantoInicial),
                        "Avance: " + to_string(qEjecutado) + "/" + to_string(blk.prcs.cuantoInicial) +
                        " (" + to_string(static_cast<int>(blk.prcs.obtenerProgreso() * 100.0f)) + "%)"
                    };
                }
            }
            else {
                float wHueco = bx2 - bx1;
                if (wHueco >= 75.0f) {
                    string txtHueco = to_string(blk.tam) + " KB";
                    al_draw_text(this->rec.textoMini, al_color_html(TEMA.textoInfo),
                        (bx1 + bx2) * 0.5f, (memY1 + memY2) * 0.5f - 6.0f,
                        ALLEGRO_ALIGN_CENTER, txtHueco.c_str());
                }
            }
        }

        // Dibuja las partículas de los procesos que acaban de terminar
        this->particulas.dibujar();

        // Barra horizontal de porcentaje de memoria ocupada
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 262.0f, 358.0f, 0, "Memoria en uso");
        char bufPct[32];
        snprintf(bufPct, sizeof(bufPct), "%.1f%%", pctUso);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 1254.0f, 358.0f, ALLEGRO_ALIGN_RIGHT, bufPct);

        float barY1 = 382.0f, barY2 = 398.0f;
        al_draw_rectangle(memX1, barY1, memX2, barY2, al_color_html(TEMA.textoAtenuado), 1.5f);
        if (pctUso > 0.0f) {
            float fillAncho = (memX2 - memX1 - 4.0f) * (pctUso / 100.0f);
            al_draw_filled_rectangle(memX1 + 2.0f, barY1 + 2.0f, memX1 + 2.0f + fillAncho, barY2 - 2.0f,
                al_color_html(TEMA.acentoPrincipal));
        }

        // Fila 1 de controles: Tiempo, Ciclo, Pausar y Detener
        dibujarTarjetaRedondeada(262.0f, 415.0f, 498.0f, 486.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 424.0f, 0, "Tiempo de simulación");
        int mins = static_cast<int>(this->tiempoSimulacionSeg) / 60;
        double segs = fmod(this->tiempoSimulacionSeg, 60.0);
        char bufTiempo[32];
        snprintf(bufTiempo, sizeof(bufTiempo), "%02d:%05.2f s", mins, segs);
        al_draw_text(this->rec.subtitulo, al_color_html(TEMA.acentoPrincipal), 278.0f, 450.0f, 0, bufTiempo);

        dibujarTarjetaRedondeada(514.0f, 415.0f, 750.0f, 486.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 530.0f, 424.0f, 0, "Ciclo Actual");
        string strCiclo = "#" + to_string(this->simulador->getCiclos());
        al_draw_text(this->rec.subtitulo, al_color_html(TEMA.textoBlanco), 530.0f, 450.0f, 0, strCiclo.c_str());

        bool hoverPausa = puntoEnRect(this->mouseX, this->mouseY, 766.0f, 415.0f, 1002.0f, 486.0f);
        dibujarTarjetaRedondeada(766.0f, 415.0f, 1002.0f, 486.0f,
            hoverPausa ? al_color_html(TEMA.tarjetaHover) : al_color_html(TEMA.tarjetaFondo),
            this->pausado ? al_color_html(TEMA.exitoVerde) : al_color_html(TEMA.bordeSutil),
            12.0f, 1.5f);
        if (!this->pausado) {
            al_draw_filled_rectangle(792.0f, 431.0f, 804.0f, 470.0f, al_color_html(TEMA.textoNormal));
            al_draw_filled_rectangle(812.0f, 431.0f, 824.0f, 470.0f, al_color_html(TEMA.textoNormal));
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 845.0f, 441.0f, 0, "Pausar");
        }
        else {
            al_draw_filled_triangle(794.0f, 430.0f, 794.0f, 471.0f, 826.0f, 450.5f, al_color_html(TEMA.exitoVerde));
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.exitoVerde), 845.0f, 441.0f, 0, "Continuar");
        }

        bool hoverDetener = puntoEnRect(this->mouseX, this->mouseY, 1018.0f, 415.0f, 1254.0f, 486.0f);
        dibujarTarjetaRedondeada(1018.0f, 415.0f, 1254.0f, 486.0f,
            hoverDetener ? al_color_html(TEMA.tarjetaHover) : al_color_html(TEMA.tarjetaFondo),
            hoverDetener ? al_color_html(TEMA.peligroRojo) : al_color_html(TEMA.bordeSutil),
            12.0f, 1.5f);
        al_draw_filled_rounded_rectangle(1042.0f, 431.0f, 1082.0f, 470.0f, 5.0f, 5.0f, al_color_html(TEMA.peligroRojo));
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 1100.0f, 441.0f, 0, "Detener");

        // Tarjeta de estadísticas de Memoria y botones de velocidad
        dibujarTarjetaRedondeada(262.0f, 502.0f, 750.0f, 594.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 512.0f, 0, "Memoria");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 278.0f, 536.0f, 0, "En uso");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 445.0f, 536.0f, 0, "Disponible");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 610.0f, 536.0f, 0, "Velocidad");

        string strEnUso = to_string(ocupadaKB) + " KB";
        string strDisp = to_string(dispKB) + " KB";
        string strVel = to_string(this->intervaloCicloMs) + " ms";
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.acentoPrincipal), 278.0f, 560.0f, 0, strEnUso.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 445.0f, 560.0f, 0, strDisp.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 610.0f, 560.0f, 0, strVel.c_str());

        dibujarTarjetaRedondeada(695.0f, 556.0f, 718.0f, 578.0f, al_color_html(TEMA.panelLateral), al_color_html(TEMA.bordeSutil), 4.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 706.5f, 557.0f, ALLEGRO_ALIGN_CENTER, "-");
        dibujarTarjetaRedondeada(722.0f, 556.0f, 745.0f, 578.0f, al_color_html(TEMA.panelLateral), al_color_html(TEMA.bordeSutil), 4.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 733.5f, 557.0f, ALLEGRO_ALIGN_CENTER, "+");

        // Tarjeta de estadísticas de Procesos
        dibujarTarjetaRedondeada(766.0f, 502.0f, 1254.0f, 594.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 782.0f, 512.0f, 0, "Procesos");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 782.0f, 536.0f, 0, "Generados");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 948.0f, 536.0f, 0, "En memoria");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 1115.0f, 536.0f, 0, "Terminados");

        string strGen = to_string(this->simulador->getEstadisticas().getProcesosGenerados());
        string strEnM = to_string(mem.contarProcesosEnMemoria());
        string strTerm = to_string(this->simulador->getColaRR().getTerminados());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 782.0f, 560.0f, 0, strGen.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.acentoPrincipal), 948.0f, 560.0f, 0, strEnM.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.exitoVerde), 1115.0f, 560.0f, 0, strTerm.c_str());

        // Tarjeta de estadísticas de Huecos libres
        int numHuecos = 0, huecoPeq = 0, huecoGde = 0;
        mem.obtenerEstadisticasHuecos(numHuecos, huecoPeq, huecoGde);

        dibujarTarjetaRedondeada(262.0f, 608.0f, 750.0f, 700.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 618.0f, 0, "Huecos");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 278.0f, 642.0f, 0, "Disponibles");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 445.0f, 642.0f, 0, "+Pequeño");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 610.0f, 642.0f, 0, "+Grande");

        string strHDisp = to_string(numHuecos);
        string strHPeq = to_string(huecoPeq) + " KB";
        string strHGde = to_string(huecoGde) + " KB";
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 666.0f, 0, strHDisp.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 445.0f, 666.0f, 0, strHPeq.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 610.0f, 666.0f, 0, strHGde.c_str());

        // Tarjeta del proceso que está esperando entrar a memoria
        const Proceso& pend = this->simulador->getPendiente();
        bool enEspera = this->simulador->estaPendienteEnEspera();

        dibujarTarjetaRedondeada(766.0f, 608.0f, 1254.0f, 700.0f,
            al_color_html(TEMA.tarjetaFondo),
            enEspera ? al_color_html(TEMA.peligroRojo) : al_color_html(TEMA.bordeSutil),
            12.0f, enEspera ? 1.5f : 1.0f);

        al_draw_text(this->rec.textoBold,
            enEspera ? al_color_html(TEMA.peligroRojo) : al_color_html(TEMA.textoBlanco),
            782.0f, 618.0f, 0,
            enEspera ? "Proceso en Espera (NO cupo en memoria)" : "Proceso en Espera (Siguiente)");

        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 782.0f, 642.0f, 0, "Identificador");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 948.0f, 642.0f, 0, "Tamaño req.");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 1115.0f, 642.0f, 0, "Quantum req.");

        string strPendId = "P" + to_string(pend.id);
        string strPendTam = to_string(pend.tam) + " KB";
        string strPendQ = to_string(pend.cuantoInicial) + " ticks";
        al_draw_text(this->rec.textoBold, pend.obtenerColor(), 782.0f, 666.0f, 0, strPendId.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 948.0f, 666.0f, 0, strPendTam.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 1115.0f, 666.0f, 0, strPendQ.c_str());

        // Dibuja el tooltip del proceso en memoria por encima de las tarjetas
        dibujarTooltipFlotante(this->rec, tipProceso);

        // Ventana de confirmación cuando se pulsa Detener o la X
        if (this->modalDetener) {
            al_draw_filled_rectangle(0.0f, 0.0f, ANCHO_VENTANA, ALTO_VENTANA, al_map_rgba(0, 0, 0, 175));

            float mw = 460.0f, mh = 210.0f;
            float mx1 = (ANCHO_VENTANA - mw) * 0.5f;
            float my1 = (ALTO_VENTANA - mh) * 0.5f;
            float mx2 = mx1 + mw;
            float my2 = my1 + mh;

            dibujarTarjetaRedondeada(mx1, my1, mx2, my2,
                al_color_html(TEMA.panelLateral),
                al_color_html(TEMA.peligroRojo), 14.0f, 2.0f);

            al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
                (mx1 + mx2) * 0.5f, my1 + 26.0f, ALLEGRO_ALIGN_CENTER, "Detener simulación");
            al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoNormal),
                (mx1 + mx2) * 0.5f, my1 + 74.0f, ALLEGRO_ALIGN_CENTER,
                "¿Realmente quieres terminar el proceso?");

            bool hoverSi = puntoEnRect(this->mouseX, this->mouseY, mx1 + 45.0f, my1 + 135.0f, mx1 + 210.0f, my1 + 182.0f);
            dibujarTarjetaRedondeada(mx1 + 45.0f, my1 + 135.0f, mx1 + 210.0f, my1 + 182.0f,
                hoverSi ? al_color_html(TEMA.peligroHover) : al_color_html(TEMA.peligroRojo),
                al_color_html(TEMA.textoBlanco), 8.0f, 1.0f);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
                mx1 + 127.5f, my1 + 149.0f, ALLEGRO_ALIGN_CENTER, "Sí, terminar");

            bool hoverNo = puntoEnRect(this->mouseX, this->mouseY, mx1 + 250.0f, my1 + 135.0f, mx1 + 415.0f, my1 + 182.0f);
            dibujarTarjetaRedondeada(mx1 + 250.0f, my1 + 135.0f, mx1 + 415.0f, my1 + 182.0f,
                hoverNo ? al_color_html(TEMA.tarjetaHover) : al_color_html(TEMA.tarjetaFondo),
                al_color_html(TEMA.bordeSutil), 8.0f, 1.0f);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
                mx1 + 332.5f, my1 + 149.0f, ALLEGRO_ALIGN_CENTER, "No, volver");
        }
    }

    // Maneja el botón Cerrar de la pantalla +Información para regresar a la simulación
    void manejarClicInfoMemoria() {
        float bx1 = ANCHO_VENTANA - 245.0f;
        float by1 = ALTO_VENTANA - 82.0f;
        float bx2 = ANCHO_VENTANA - 38.0f;
        float by2 = ALTO_VENTANA - 24.0f;

        if (puntoEnRect(this->mouseX, this->mouseY, bx1, by1, bx2, by2) ||
            puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 8.0f, ANCHO_VENTANA - 10.0f, 48.0f)) {
            this->pantalla = PantallaActual::SIMULACION;
        }
    }

    // Dibuja la pantalla de lista enlazada textual de memoria con formato [Id, Tamaño, Quantums]
    void dibujarPantallaInfoMemoria() {
        dibujarFondoGradiente();
        if (this->simulador == nullptr) return;

        // Barra superior
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            38.0f, 12.0f, 0, "Detalle de Memoria (Vista Textual)");

        bool hoverX = puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 8.0f, ANCHO_VENTANA - 10.0f, 48.0f);
        al_draw_text(this->rec.tituloMedio,
            hoverX ? al_color_html(TEMA.peligroRojo) : al_color_html(TEMA.textoAtenuado),
            ANCHO_VENTANA - 32.0f, 12.0f, ALLEGRO_ALIGN_CENTER, "X");
        al_draw_line(0.0f, 54.0f, ANCHO_VENTANA, 54.0f, al_color_html(TEMA.bordeSutil), 1.5f);

        // Encabezado con el formato de lectura y estado pausado
        dibujarTarjetaRedondeada(42.0f, 72.0f, ANCHO_VENTANA - 42.0f, 134.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeActivo), 10.0f, 1.2f);

        al_draw_text(this->rec.textoBold, al_color_html(TEMA.acentoPrincipal),
            64.0f, 84.0f, 0, "Formato:  [Id, Tamaño, Quantums ejecutados/totales]  ->  [Hueco, Tamaño]");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            64.0f, 108.0f, 0, "Simulación en pausa mientras inspeccionas. Usa la rueda del ratón si hay muchos bloques.");

        // Contenedor principal donde se acomodan los nodos de memoria en secuencia
        float areaX1 = 42.0f, areaY1 = 150.0f, areaX2 = ANCHO_VENTANA - 42.0f, areaY2 = ALTO_VENTANA - 102.0f;
        dibujarTarjetaRedondeada(areaX1, areaY1, areaX2, areaY2,
            al_color_html(TEMA.panelLateral), al_color_html(TEMA.bordeSutil), 12.0f, 1.5f);

        // Recorta el dibujo al interior del contenedor para soportar desplazamiento limpio
        al_set_clipping_rectangle(
            static_cast<int>(areaX1 + 4), static_cast<int>(areaY1 + 4),
            static_cast<int>(areaX2 - areaX1 - 8), static_cast<int>(areaY2 - areaY1 - 8)
        );

        const vector<Bloque>& bloques = this->simulador->getMemoria().getBloques();
        float curX = areaX1 + 22.0f;
        float curY = areaY1 + 22.0f - this->scrollInfoMemoria;
        float altoNodo = 42.0f;
        float saltoFila = 56.0f;

        for (size_t i = 0; i < bloques.size(); i++) {
            const Bloque& blk = bloques[i];
            string textoNodo;
            ALLEGRO_COLOR colBorde;
            ALLEGRO_COLOR colTexto;

            if (blk.libre) {
                textoNodo = "[Hueco, " + to_string(blk.tam) + "kb]";
                colBorde = al_color_html(TEMA.bordeSutil);
                colTexto = al_color_html(TEMA.textoAtenuado);
            }
            else {
                int qEjec = blk.prcs.cuantoInicial - blk.prcs.cuanto;
                textoNodo = "[P" + to_string(blk.prcs.id) + ", " +
                    to_string(blk.tam) + "kb, " +
                    to_string(qEjec) + "/" + to_string(blk.prcs.cuantoInicial) + "]";
                colBorde = blk.prcs.obtenerColor();
                colTexto = al_color_html(TEMA.textoBlanco);
            }

            float anchoNodo = al_get_text_width(this->rec.textoBold, textoNodo.c_str()) + 28.0f;
            float anchoFlecha = (i + 1 < bloques.size()) ? 34.0f : 0.0f;

            // Salto de línea automático si el nodo ya no cabe en la fila actual
            if (curX + anchoNodo + anchoFlecha > areaX2 - 20.0f && curX > areaX1 + 24.0f) {
                curX = areaX1 + 22.0f;
                curY += saltoFila;
            }

            dibujarTarjetaRedondeada(curX, curY, curX + anchoNodo, curY + altoNodo,
                al_color_html(TEMA.tarjetaFondo), colBorde, 8.0f, 1.8f);

            if (!blk.libre) {
                al_draw_filled_rounded_rectangle(curX, curY, curX + 7.0f, curY + altoNodo, 3.0f, 3.0f, colBorde);
            }

            al_draw_text(this->rec.textoBold, colTexto,
                curX + anchoNodo * 0.5f + 2.0f, curY + 12.0f, ALLEGRO_ALIGN_CENTER, textoNodo.c_str());

            curX += anchoNodo;

            // Dibuja la flecha -> hacia el siguiente bloque
            if (i + 1 < bloques.size()) {
                al_draw_text(this->rec.textoBold, al_color_html(TEMA.acentoPrincipal),
                    curX + 17.0f, curY + 12.0f, ALLEGRO_ALIGN_CENTER, "->");
                curX += anchoFlecha;
            }
        }

        al_reset_clipping_rectangle();

        // Botón Cerrar en la esquina inferior derecha
        float bx1 = ANCHO_VENTANA - 245.0f;
        float by1 = ALTO_VENTANA - 82.0f;
        float bx2 = ANCHO_VENTANA - 38.0f;
        float by2 = ALTO_VENTANA - 24.0f;
        bool hoverCerrar = puntoEnRect(this->mouseX, this->mouseY, bx1, by1, bx2, by2);

        dibujarTarjetaRedondeada(
            bx1, by1, bx2, by2,
            hoverCerrar ? al_color_html(TEMA.acentoPrincipal) : al_color_html(TEMA.tarjetaFondo),
            hoverCerrar ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.bordeSutil),
            12.0f, 1.5f
        );
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            (bx1 + bx2) * 0.5f, by1 + 13.0f, ALLEGRO_ALIGN_CENTER, "Cerrar");
    }

    // Maneja el botón Cerrar de la pantalla de estadísticas finales
    void manejarClicFinalizado() {
        float bx1 = ANCHO_VENTANA - 245.0f;
        float by1 = ALTO_VENTANA - 82.0f;
        float bx2 = ANCHO_VENTANA - 38.0f;
        float by2 = ALTO_VENTANA - 24.0f;

        if (puntoEnRect(this->mouseX, this->mouseY, bx1, by1, bx2, by2)) {
            this->pantalla = PantallaActual::INICIO;
        }
    }

    // Dibuja la pantalla final con las 4 estadísticas solicitadas y el botón Cerrar abajo a la derecha
    void dibujarPantallaFinalizado() {
        dibujarFondoGradiente();

        float cx = ANCHO_VENTANA * 0.5f;

        // Encabezado
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            38.0f, 14.0f, 0, "SiMP");
        al_draw_line(0.0f, 52.0f, ANCHO_VENTANA, 52.0f, al_color_html(TEMA.bordeSutil), 1.5f);

        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            cx, 84.0f, ALLEGRO_ALIGN_CENTER, "Simulación Finalizada");
        al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoAtenuado),
            cx, 124.0f, ALLEGRO_ALIGN_CENTER, "Estadísticas finales de ejecución y uso de memoria");

        // Cuadrícula 2x2 para mostrar las 4 estadísticas finales
        float anchoCard = 440.0f;
        float altoCard = 160.0f;
        float gapX = 36.0f;
        float gapY = 28.0f;
        float startX = (ANCHO_VENTANA - (anchoCard * 2.0f + gapX)) * 0.5f;
        float startY = 180.0f;

        // 1. Cantidad de procesos generados
        float c1x1 = startX, c1y1 = startY;
        dibujarTarjetaRedondeada(c1x1, c1y1, c1x1 + anchoCard, c1y1 + altoCard,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 14.0f, 1.5f);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado),
            c1x1 + 26.0f, c1y1 + 24.0f, 0, "CANTIDAD DE PROCESOS GENERADOS");
        string txtGen = to_string(this->resumenFinal.procesosGenerados);
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.acentoPrincipal),
            c1x1 + 26.0f, c1y1 + 64.0f, 0, txtGen.c_str());
        string txtSubGen = "Procesos terminados: " + to_string(this->resumenFinal.procesosTerminados);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            c1x1 + 26.0f, c1y1 + 116.0f, 0, txtSubGen.c_str());

        // 2. Tiempo de ejecución final
        float c2x1 = startX + anchoCard + gapX, c2y1 = startY;
        dibujarTarjetaRedondeada(c2x1, c2y1, c2x1 + anchoCard, c2y1 + altoCard,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 14.0f, 1.5f);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado),
            c2x1 + 26.0f, c2y1 + 24.0f, 0, "TIEMPO DE EJECUCIÓN FINAL");
        int mins = static_cast<int>(this->resumenFinal.tiempoEjecucionSeg) / 60;
        double segs = fmod(this->resumenFinal.tiempoEjecucionSeg, 60.0);
        char bufTiempo[48];
        snprintf(bufTiempo, sizeof(bufTiempo), "%02d:%05.2f s", mins, segs);
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            c2x1 + 26.0f, c2y1 + 64.0f, 0, bufTiempo);
        string txtCiclos = "Ciclos totales ejecutados: #" + to_string(this->resumenFinal.ciclosTotales);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            c2x1 + 26.0f, c2y1 + 116.0f, 0, txtCiclos.c_str());

        // 3. Tiempo medio de atención a procesos
        float c3x1 = startX, c3y1 = startY + altoCard + gapY;
        dibujarTarjetaRedondeada(c3x1, c3y1, c3x1 + anchoCard, c3y1 + altoCard,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 14.0f, 1.5f);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado),
            c3x1 + 26.0f, c3y1 + 24.0f, 0, "TIEMPO MEDIO DE ATENCIÓN A PROCESOS");
        char bufMedio[48];
        if (this->resumenFinal.procesosTerminados > 0) {
            snprintf(bufMedio, sizeof(bufMedio), "%.2f ciclos", this->resumenFinal.tiempoMedioCiclos);
        }
        else {
            snprintf(bufMedio, sizeof(bufMedio), "0.00 ciclos");
        }
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.exitoVerde),
            c3x1 + 26.0f, c3y1 + 64.0f, 0, bufMedio);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            c3x1 + 26.0f, c3y1 + 116.0f, 0, "Promedio desde ingreso a memoria hasta salida");

        // 4. Porcentaje de ocupación de memoria
        float c4x1 = startX + anchoCard + gapX, c4y1 = startY + altoCard + gapY;
        dibujarTarjetaRedondeada(c4x1, c4y1, c4x1 + anchoCard, c4y1 + altoCard,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 14.0f, 1.5f);
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado),
            c4x1 + 26.0f, c4y1 + 24.0f, 0, "PORCENTAJE DE OCUPACIÓN DE MEMORIA");
        char bufOcup[32];
        snprintf(bufOcup, sizeof(bufOcup), "%.1f%%", this->resumenFinal.porcentajeOcupacion);
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.acentoPrincipal),
            c4x1 + 26.0f, c4y1 + 64.0f, 0, bufOcup);
        string txtMemDetalle = to_string(this->resumenFinal.memoriaOcupadaKB) + " KB ocupados de " +
            to_string(this->resumenFinal.memoriaTotalKB) + " KB";
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            c4x1 + 26.0f, c4y1 + 116.0f, 0, txtMemDetalle.c_str());

        // Botón Cerrar en la esquina inferior derecha
        float bx1 = ANCHO_VENTANA - 245.0f;
        float by1 = ALTO_VENTANA - 82.0f;
        float bx2 = ANCHO_VENTANA - 38.0f;
        float by2 = ALTO_VENTANA - 24.0f;
        bool hoverCerrar = puntoEnRect(this->mouseX, this->mouseY, bx1, by1, bx2, by2);

        dibujarTarjetaRedondeada(
            bx1, by1, bx2, by2,
            hoverCerrar ? al_color_html(TEMA.acentoPrincipal) : al_color_html(TEMA.tarjetaFondo),
            hoverCerrar ? al_color_html(TEMA.textoBlanco) : al_color_html(TEMA.bordeSutil),
            12.0f, 1.5f
        );
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            (bx1 + bx2) * 0.5f, by1 + 13.0f, ALLEGRO_ALIGN_CENTER, "Cerrar");
    }

public:
    // Arranca Allegro, sus complementos, la ventana y los eventos de ratón y teclado
    bool inicializar() {
        if (!al_init()) return false;
        al_init_primitives_addon();
        al_init_font_addon();
        al_init_ttf_addon();
        al_install_mouse();
        al_install_keyboard();

        al_set_new_display_flags(ALLEGRO_WINDOWED);
        al_set_new_display_option(ALLEGRO_SAMPLE_BUFFERS, 1, ALLEGRO_SUGGEST);
        al_set_new_display_option(ALLEGRO_SAMPLES, 4, ALLEGRO_SUGGEST);

        this->display = al_create_display(ANCHO_VENTANA, ALTO_VENTANA);
        if (!this->display) return false;
        al_set_window_title(this->display, "SiMP - Simulador de Memoria y Planeación");

        this->colaEv = al_create_event_queue();
        this->timerFPS = al_create_timer(1.0 / FPS);

        this->rec.cargar();

        al_register_event_source(this->colaEv, al_get_display_event_source(this->display));
        al_register_event_source(this->colaEv, al_get_timer_event_source(this->timerFPS));
        al_register_event_source(this->colaEv, al_get_mouse_event_source());
        al_register_event_source(this->colaEv, al_get_keyboard_event_source());

        al_start_timer(this->timerFPS);
        return true;
    }

    // Bucle principal de la aplicación a 60 cuadros por segundo
    void ejecutar() {
        bool redibujar = true;
        float dt = 1.0f / static_cast<float>(FPS);

        while (this->ejecutando) {
            ALLEGRO_EVENT ev;
            al_wait_for_event(this->colaEv, &ev);

            if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
                this->ejecutando = false;
            }
            else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES) {
                this->mouseX = static_cast<float>(ev.mouse.x);
                this->mouseY = static_cast<float>(ev.mouse.y);

                // Desplazamiento con rueda del ratón en la vista textual de memoria
                if (this->pantalla == PantallaActual::INFO_MEMORIA && ev.mouse.dz != 0) {
                    this->scrollInfoMemoria -= static_cast<float>(ev.mouse.dz) * 36.0f;
                    if (this->scrollInfoMemoria < 0.0f) this->scrollInfoMemoria = 0.0f;
                }
            }
            else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1) {
                if (this->pantalla == PantallaActual::INICIO) {
                    manejarClicInicio();
                }
                else if (this->pantalla == PantallaActual::CONFIGURACION) {
                    manejarClicConfiguracion();
                }
                else if (this->pantalla == PantallaActual::SIMULACION) {
                    manejarClicSimulacion();
                }
                else if (this->pantalla == PantallaActual::INFO_MEMORIA) {
                    manejarClicInfoMemoria();
                }
                else if (this->pantalla == PantallaActual::FINALIZADO) {
                    manejarClicFinalizado();
                }
            }
            else if (ev.type == ALLEGRO_EVENT_KEY_CHAR) {
                if (this->pantalla == PantallaActual::CONFIGURACION) {
                    manejarTecladoConfiguracion(ev);
                }
            }
            else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
                if (this->pantalla == PantallaActual::SIMULACION && !this->modalDetener) {
                    if (ev.keyboard.keycode == ALLEGRO_KEY_P || ev.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                        this->pausado = !this->pausado;
                    }
                    else if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        this->pausado = true;
                        this->modalDetener = true;
                    }
                    else if (ev.keyboard.keycode == ALLEGRO_KEY_PAD_PLUS || ev.keyboard.keycode == ALLEGRO_KEY_EQUALS) {
                        if (this->intervaloCicloMs > 150) this->intervaloCicloMs -= 150;
                    }
                    else if (ev.keyboard.keycode == ALLEGRO_KEY_PAD_MINUS || ev.keyboard.keycode == ALLEGRO_KEY_MINUS) {
                        if (this->intervaloCicloMs < 2500) this->intervaloCicloMs += 150;
                    }
                }
                else if (this->pantalla == PantallaActual::INFO_MEMORIA) {
                    if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        this->pantalla = PantallaActual::SIMULACION;
                    }
                }
            }
            else if (ev.type == ALLEGRO_EVENT_TIMER) {
                this->tiempoGlobal += dt;
                if (this->pantalla == PantallaActual::SIMULACION) {
                    actualizarSimulacion(dt);
                }
                redibujar = true;
            }

            if (redibujar && al_is_event_queue_empty(this->colaEv)) {
                redibujar = false;

                if (this->pantalla == PantallaActual::INICIO) {
                    dibujarPantallaInicio();
                }
                else if (this->pantalla == PantallaActual::CONFIGURACION) {
                    dibujarPantallaConfiguracion();
                }
                else if (this->pantalla == PantallaActual::SIMULACION) {
                    dibujarPantallaSimulacion();
                }
                else if (this->pantalla == PantallaActual::INFO_MEMORIA) {
                    dibujarPantallaInfoMemoria();
                }
                else if (this->pantalla == PantallaActual::FINALIZADO) {
                    dibujarPantallaFinalizado();
                }

                al_flip_display();
            }
        }
    }

    // Libera todos los recursos de Allegro antes de cerrar
    void limpiar() {
        if (this->simulador != nullptr) {
            delete this->simulador;
            this->simulador = nullptr;
        }
        this->rec.liberar();
        if (this->timerFPS) al_destroy_timer(this->timerFPS);
        if (this->colaEv) al_destroy_event_queue(this->colaEv);
        if (this->display) al_destroy_display(this->display);
    }
};

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    AplicacionSiMP app;
    if (!app.inicializar()) {
        cerr << "Error al inicializar Allegro 5." << endl;
        return -1;
    }

    app.ejecutar();
    app.limpiar();
    return 0;
}