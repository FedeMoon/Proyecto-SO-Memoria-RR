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

// Aqui estan todos los colores de la interfaz en hexadecimal para cambiarlos facil
struct ConfigColores {
    // Fondo degradado de la ventana, si quieren muevanle pero con coerencia
    const char* fondoSuperior = "#11131b";
    const char* fondoInferior = "#272630";

    // paneles tarjetas y bordes
    const char* panelLateral = "#141820";
    const char* tarjetaFondo = "#1E2430";
    const char* tarjetaHover = "#262E3D";
    const char* bordeSutil = "#2E3748";
    const char* bordeActivo = "#58A6FF";

    // colores para botones, barras y alertas
    const char* acentoPrincipal = "#4DA3FF";
    const char* acentoSecundario = "#2B6CB0";
    const char* peligroRojo = "#EF4444";
    const char* peligroHover = "#DC2626";
    const char* exitoVerde = "#22C55E";

    //Texto
    const char* textoBlanco = "#FFFFFF";
    const char* textoNormal = "#CBD5E1";
    const char* textoAtenuado = "#7C8798";
    const char* textoInfo = "#64748B";

    // Cuadros de informacion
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

// Tamaño fijo de la ventana, cuadros por segundo y tamaño minimo de hueco al dividir memoria
const int ANCHO_VENTANA = 1280;
const int ALTO_VENTANA = 720;
const double FPS = 60.0;
#define MIN_SPLIT 32

//guarda las fuentes tipograficas en distintos tamaños y pesos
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

	//La funcion cargar() intenta cargar la fuente Open Sans desde dos rutas posibles, y si no la encuentra, usa la fuente predeterminada de Allegro que es un pixelart sencillo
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

// Representa cada proceso con su identificador, memoria que pide y quantums o cuantos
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

    // Devuelve uno de los 6 colores del arcoiris segun el id del proceso
    ALLEGRO_COLOR obtenerColor() const {
        if (this->id <= 0) return al_color_html(TEMA.bordeSutil);
        int idx = (this->id - 1) % 6;
        return al_color_html(TEMA.arcoiris[idx]);
    }

    // Calcula entre 0 y 1 cuanto lleva ejecutado el proceso para llenar su barra y onda
    float obtenerProgreso() const {
        if (this->cuantoInicial <= 0) return 0.0f;
        float ejecutado = static_cast<float>(this->cuantoInicial - this->cuanto);
        return std::max(0.0f, std::min(1.0f, ejecutado / static_cast<float>(this->cuantoInicial)));
    }
};

// Cada particion o hueco dentro de la memoria principal
struct Bloque {
    int inicio;
    int tam;
    bool libre;
    Proceso prcs;
};

//guarda la posicion y color de un proceso que acaba de terminar para soltar particulas
struct EventoPop {
    int inicioMem;
    int tamMem;
    ALLEGRO_COLOR color;
};

// Lleva el conteo de procesos creados durante la simulacion
class Estadisticas {
private:
    int procesosGenerados;

public:
    Estadisticas() {
        this->procesosGenerados = 0;
    }

    void reiniciar() {
        this->procesosGenerados = 0;
    }

    void registrarGenerado() {
        this->procesosGenerados++;
    }

    int getProcesosGenerados() const {
        return this->procesosGenerados;
    }
};

// Administra los bloques de memoria, asignacion, liberacion y union de huecos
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

    // Busca un hueco disponible segun el algoritmo elegido y mete el proceso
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

    // Marca como libre el bloque del proceso que ya termino
    void liberar(int id) {
        for (int i = 0; i < static_cast<int>(this->b.size()); i++) {
            if (!this->b[i].libre && this->b[i].prcs.id == id) {
                this->b[i].libre = true;
            }
        }
    }

    // Junta dos o mas huecos libres que esten pegados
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

    // Calcula cuantos huecos libres hay y el tamano del menor y del mayor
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

// Controla la cola de ejecucion por turnos con Round Robin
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
    void atenderProceso(Memoria& mem, int cuantoSis, vector<EventoPop>& pops) {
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
            pops.push_back({ blk->inicio, blk->tam, p->obtenerColor() });
            mem.liberar(id);
            mem.condensar();
        }
    }
};

// Coordina la creacion de procesos, el ingreso a memoria y el avance de ciclos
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

    // Crea un proceso con tamano y quantums aleatorios dentro de los limites elegidos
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

    // Ejecuta un ciclo completo de la simulacion
    void ciclo(vector<EventoPop>& pops) {
        this->ciclos++;

        // Intenta meter el proceso pendiente a memoria, si no cabe se queda esperando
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
        this->cola.atenderProceso(this->mem, this->cuantoSis, pops);

        // Actualiza el cuanto restante en la vista despues de ser atendido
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

// Particula individual para la animacion de explosion cuando termina un proceso
struct Particula {
    float x, y;
    float vx, vy;
    float vida;
    float vidaMax;
    float radio;
    ALLEGRO_COLOR color;
};

// Administra todas las particulas activas en pantalla
class SistemaParticulas {
private:
    vector<Particula> lista;

public:
    // Genera 26 particulas del color del proceso que acaba de salir de memoria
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

    // Mueve las particulas con gravedad y las borra cuando se desvanecen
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

// Pantallas disponibles en el flujo de la aplicacion
enum class PantallaActual {
    INICIO,
    CONFIGURACION,
    SIMULACION
};

// Datos del cuadro flotante de ayuda que aparece al pasar el mouse sobre un elemento
struct TooltipActivo {
    bool visible = false;
    float x = 0.0f;
    float y = 0.0f;
    string titulo;
    vector<string> lineas;
};

// Revisa si el puntero del raton esta dentro de un rectangulo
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

// Dibuja una opcion de seleccion unica tipo radio button con efecto hover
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

// Dibuja el icono ( i ) centrado en cx, cy y detecta cuando el cursor pasa encima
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

// Dibuja el cuadro flotante con titulo y lineas de texto ajustado para no salirse de la ventana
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

// Dibuja un bloque ocupado en memoria con su relleno liquido ondulado segun el avance del proceso
static void dibujarBloqueMemoriaConOnda(const RecursosGraficos& rec,
    float x1, float y1, float x2, float y2,
    const Bloque& blk, double tiempoAnim) {
    float ancho = x2 - x1;
    float alto = y2 - y1;
    if (ancho < 2.0f) return;

    ALLEGRO_COLOR colBase = blk.prcs.obtenerColor();

    // Fondo interno oscuro del tanque
    al_draw_filled_rectangle(x1, y1, x2, y2, al_color_html(TEMA.fondoInferior));

    // Calcula la altura del liquido segun cuantos quantums lleva ejecutados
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

    // Muestra el nombre del proceso y su tamano si hay espacio suficiente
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

    // Opciones elegidas en la pantalla de configuracion
    int idxTamMemoria = 2;    // 0 es 1MB, 1 es 4MB, 2 es 8MB
    int idxAlgoritmo = 0;     // 0 es Primer ajuste, 1 es Peor ajuste
    int idxQuantumSis = 0;    // 0 es 1, 1 es 2, 2 es 4
    int idxQuantumMax = 2;    // 0 es 2, 1 es 4, 2 es 8, 3 es 16
    int idxTamMaxProceso = 1; // 0 es 128KB, 1 es 256KB, 2 es 512KB, 3 es 1024KB

    // Variables de control durante la simulacion
    Simulador* simulador = nullptr;
    SistemaParticulas particulas;
    bool pausado = false;
    bool modalDetener = false;
    double tiempoSimulacionSeg = 0.0;
    double acumuladorTick = 0.0;
    int intervaloCicloMs = 800;

    int obtenerValorTamMemoria() const {
        const int valores[3] = { 1024, 4096, 8192 };
        return valores[this->idxTamMemoria];
    }

    int obtenerValorAlgoritmo() const {
        return this->idxAlgoritmo + 1;
    }

    int obtenerValorQuantumSis() const {
        const int valores[3] = { 1, 2, 4 };
        return valores[this->idxQuantumSis];
    }

    int obtenerValorQuantumMax() const {
        const int valores[4] = { 2, 4, 8, 16 };
        return valores[this->idxQuantumMax];
    }

    int obtenerValorTamMaxProceso() const {
        const int valores[4] = { 128, 256, 512, 1024 };
        int elegido = valores[this->idxTamMaxProceso];
        int totalMem = obtenerValorTamMemoria();
        return std::min(elegido, totalMem);
    }

    // Crea una instancia nueva del simulador con los parametros elegidos y abre la pantalla 3
    void iniciarNuevaSimulacion() {
        if (this->simulador != nullptr) {
            delete this->simulador;
            this->simulador = nullptr;
        }
        this->particulas.limpiar();
        this->simulador = new Simulador(
            obtenerValorTamMemoria(),
            obtenerValorAlgoritmo(),
            obtenerValorQuantumMax(),
            obtenerValorQuantumSis(),
            obtenerValorTamMaxProceso()
        );
        this->pausado = false;
        this->modalDetener = false;
        this->tiempoSimulacionSeg = 0.0;
        this->acumuladorTick = 0.0;
        this->intervaloCicloMs = 800;
        this->pantalla = PantallaActual::SIMULACION;
    }

    // Limpia la simulacion actual y regresa al menu principal
    void detenerYVolverInicio() {
        if (this->simulador != nullptr) {
            delete this->simulador;
            this->simulador = nullptr;
        }
        this->particulas.limpiar();
        this->modalDetener = false;
        this->pausado = false;
        this->pantalla = PantallaActual::INICIO;
    }

    // Detecta clics en Iniciar o Salir en la pantalla 1
    void manejarClicInicio() {
        if (puntoEnRect(this->mouseX, this->mouseY, 530.0f, 415.0f, 750.0f, 460.0f)) {
            this->pantalla = PantallaActual::CONFIGURACION;
        }
        else if (puntoEnRect(this->mouseX, this->mouseY, 530.0f, 480.0f, 750.0f, 525.0f)) {
            this->ejecutando = false;
        }
    }

    // Dibuja la portada de SiMP con efecto hover en las opciones y el boton ( i )
    void dibujarPantallaInicio() {
        dibujarFondoGradiente();

        float cx = ANCHO_VENTANA * 0.5f;

        al_draw_text(this->rec.tituloGrande, al_color_html(TEMA.textoBlanco),
            cx, 175.0f, ALLEGRO_ALIGN_CENTER, "SiMP");
        al_draw_text(this->rec.subtitulo, al_color_html(TEMA.textoNormal),
            cx, 285.0f, ALLEGRO_ALIGN_CENTER, "Simulador de Memoria y Planeacion");

        // Opcion Iniciar
        bool hoverIniciar = puntoEnRect(this->mouseX, this->mouseY, 530.0f, 415.0f, 750.0f, 460.0f);
        ALLEGRO_COLOR colIniciar = hoverIniciar
            ? al_color_html(TEMA.textoBlanco)
            : al_color_html(TEMA.textoAtenuado);
        ALLEGRO_FONT* fntIniciar = hoverIniciar ? this->rec.textoBold : this->rec.textoRegular;
        al_draw_text(fntIniciar, colIniciar, cx, 428.0f, ALLEGRO_ALIGN_CENTER, "<   Iniciar   >");

        // Opcion Salir
        bool hoverSalir = puntoEnRect(this->mouseX, this->mouseY, 530.0f, 480.0f, 750.0f, 525.0f);
        ALLEGRO_COLOR colSalir = hoverSalir
            ? al_color_html(TEMA.textoBlanco)
            : al_color_html(TEMA.textoAtenuado);
        ALLEGRO_FONT* fntSalir = hoverSalir ? this->rec.textoBold : this->rec.textoRegular;
        al_draw_text(fntSalir, colSalir, cx, 493.0f, ALLEGRO_ALIGN_CENTER, "<   Salir   >");

        // Icono ( i ) en la esquina inferior izquierda
        TooltipActivo tip;
        if (dibujarIconoInfo(this->rec, 70.0f, ALTO_VENTANA - 55.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 70.0f;
            tip.y = ALTO_VENTANA - 75.0f;
            tip.titulo = "Acerca de SiMP";
            tip.lineas = {
                "Este simulador fue desarollado con lagrimas y sudor",
                "metemos RR con primer y peor ajuste",
                "Para graficos usamos allegro 5"
                "Para tipografia Open Sans"
            };
        }
        dibujarTooltipFlotante(this->rec, tip);
    }

    // Detecta clics en los radio buttons, la X para regresar y el boton Iniciar de la pantalla 2
    void manejarClicConfiguracion() {
        if (puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 8.0f, ANCHO_VENTANA - 10.0f, 48.0f)) {
            this->pantalla = PantallaActual::INICIO;
            return;
        }

        if (puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 245.0f, ALTO_VENTANA - 82.0f,
            ANCHO_VENTANA - 38.0f, ALTO_VENTANA - 24.0f)) {
            iniciarNuevaSimulacion();
            return;
        }

        // Opciones de tamano de memoria
        float xOpts1[3] = { 72.0f, 250.0f, 430.0f };
        for (int i = 0; i < 3; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts1[i] - 8.0f, 118.0f, xOpts1[i] + 135.0f, 152.0f)) {
                this->idxTamMemoria = i;
            }
        }

        // Opciones de algoritmo de colocacion
        float xOpts2[2] = { 72.0f, 340.0f };
        for (int i = 0; i < 2; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts2[i] - 8.0f, 238.0f, xOpts2[i] + 180.0f, 272.0f)) {
                this->idxAlgoritmo = i;
            }
        }

        // Opciones de quantum del sistema
        float xOpts3[3] = { 72.0f, 190.0f, 308.0f };
        for (int i = 0; i < 3; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts3[i] - 8.0f, 358.0f, xOpts3[i] + 75.0f, 392.0f)) {
                this->idxQuantumSis = i;
            }
        }

        // Opciones de quantum maximo por proceso
        float xOpts4[4] = { 72.0f, 190.0f, 308.0f, 426.0f };
        for (int i = 0; i < 4; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts4[i] - 8.0f, 478.0f, xOpts4[i] + 75.0f, 512.0f)) {
                this->idxQuantumMax = i;
            }
        }

        // Opciones de tamano maximo de proceso
        float xOpts5[4] = { 72.0f, 220.0f, 368.0f, 516.0f };
        for (int i = 0; i < 4; i++) {
            if (puntoEnRect(this->mouseX, this->mouseY, xOpts5[i] - 8.0f, 598.0f, xOpts5[i] + 115.0f, 632.0f)) {
                this->idxTamMaxProceso = i;
            }
        }
    }

    // Dibuja los 5 grupos de configuracion y sus iconos ( i ) en posiciones fijas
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

        // Seccion 1: Tamañññño de la memoria
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 76.0f, 0, "Tamaño de la memoria");
        if (dibujarIconoInfo(this->rec, 445.0f, 92.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 445.0f; tip.y = 92.0f;
            tip.titulo = "Capacidad Total de la RAM";
            tip.lineas = {
                "Define el espacio total disponible 1024, 4096 o 8192 KB",
                "Limita cuantos procesos simultaneos caben antes de",
                "que entren en espera por falta de espacio continuo."
            };
        }
        const char* lblMem[3] = { "1 MB (1024 KB)", "4 MB (4096 KB)", "8 MB (8192 KB)" };
        float xOpts1[3] = { 72.0f, 250.0f, 430.0f };
        for (int i = 0; i < 3; i++) {
            dibujarRadioButton(this->rec, xOpts1[i], 124.0f, lblMem[i], (this->idxTamMemoria == i),
                this->mouseX, this->mouseY, anchoDummy);
        }
        al_draw_line(0.0f, 174.0f, ANCHO_VENTANA, 174.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Seccion 2: Algoritmo de colocación
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 194.0f, 0, "Algoritmo de colocación");
        if (dibujarIconoInfo(this->rec, 460.0f, 210.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 460.0f; tip.y = 210.0f;
            tip.titulo = "Estrategia de Asignacion para los Huecos";
            tip.lineas = {
                "Primer ajuste: asigna el primer hueco libre donde quepa",
                "Peor ajuste: busca el hueco libre mas grande disponible",
            };
        }
        const char* lblAlg[2] = { "Primer ajuste", "Peor ajuste" };
        float xOpts2[2] = { 72.0f, 340.0f };
        for (int i = 0; i < 2; i++) {
            dibujarRadioButton(this->rec, xOpts2[i], 244.0f, lblAlg[i], (this->idxAlgoritmo == i),
                this->mouseX, this->mouseY, anchoDummy);
        }
        al_draw_line(0.0f, 294.0f, ANCHO_VENTANA, 294.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Seccion 3: Quantum por tick
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 314.0f, 0, "Quantum por tick (Sistema)");
        if (dibujarIconoInfo(this->rec, 495.0f, 330.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 495.0f; tip.y = 330.0f;
            tip.titulo = "Quantum del Planificador Round Robin";
            tip.lineas = {
                "Cantidad de unidades de tiempo que la CPU otorga",
                "a cada proceso en turno antes de rotarlo al final",
                "de la cola de ejecucion."
            };
        }
        const char* lblQSys[3] = { "1", "2", "4" };
        float xOpts3[3] = { 72.0f, 190.0f, 308.0f };
        for (int i = 0; i < 3; i++) {
            dibujarRadioButton(this->rec, xOpts3[i], 364.0f, lblQSys[i], (this->idxQuantumSis == i),
                this->mouseX, this->mouseY, anchoDummy);
        }
        al_draw_line(0.0f, 414.0f, ANCHO_VENTANA, 414.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Seccion 4: Quantum maximo por proceso
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 434.0f, 0, "Quantum maximo por proceso");
        if (dibujarIconoInfo(this->rec, 545.0f, 450.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 545.0f; tip.y = 450.0f;
            tip.titulo = "Duracion Maxima de los Procesos";
            tip.lineas = {
                "Limite superior de quantums requeridos al generar",
                "cada nuevo proceso aleatorio (2, 4, 8 o 16 ticks)."
            };
        }
        const char* lblQMax[4] = { "2", "4", "8", "16" };
        float xOpts4[4] = { 72.0f, 190.0f, 308.0f, 426.0f };
        for (int i = 0; i < 4; i++) {
            dibujarRadioButton(this->rec, xOpts4[i], 484.0f, lblQMax[i], (this->idxQuantumMax == i),
                this->mouseX, this->mouseY, anchoDummy);
        }
        al_draw_line(0.0f, 534.0f, ANCHO_VENTANA, 534.0f, al_color_html(TEMA.bordeSutil), 1.0f);

        // Seccion 5: Tamano maximo de proceso
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 72.0f, 554.0f, 0, "Tamano maximo de proceso (KB)");
        if (dibujarIconoInfo(this->rec, 575.0f, 570.0f, this->mouseX, this->mouseY)) {
            tip.visible = true;
            tip.x = 575.0f; tip.y = 570.0f;
            tip.titulo = "Tamano Maximo de Particion";
            tip.lineas = {
                "Limita cuanta memoria puede solicitar un proceso.",
                "Procesos mas pequenos reducen la fragmentacion externa."
            };
        }
        const char* lblTamP[4] = { "128 KB", "256 KB", "512 KB", "1024 KB" };
        float xOpts5[4] = { 72.0f, 220.0f, 368.0f, 516.0f };
        for (int i = 0; i < 4; i++) {
            dibujarRadioButton(this->rec, xOpts5[i], 604.0f, lblTamP[i], (this->idxTamMaxProceso == i),
                this->mouseX, this->mouseY, anchoDummy);
        }

        // Boton Iniciar en la esquina inferior derecha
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

        dibujarTooltipFlotante(this->rec, tip);
    }

    // Maneja los clics en Pausar, Detener, el cuadro de confirmacion y los botones de velocidad
    void manejarClicSimulacion() {
        if (this->simulador == nullptr) return;

        // Si el aviso de confirmacion esta abierto bloquea todo lo demas hasta elegir Si o No
        if (this->modalDetener) {
            float mw = 460.0f, mh = 210.0f;
            float mx1 = (ANCHO_VENTANA - mw) * 0.5f;
            float my1 = (ALTO_VENTANA - mh) * 0.5f;

            if (puntoEnRect(this->mouseX, this->mouseY, mx1 + 45.0f, my1 + 135.0f, mx1 + 210.0f, my1 + 182.0f)) {
                detenerYVolverInicio();
            }
            else if (puntoEnRect(this->mouseX, this->mouseY, mx1 + 250.0f, my1 + 135.0f, mx1 + 415.0f, my1 + 182.0f)) {
                this->modalDetener = false;
            }
            return;
        }

        // Boton X superior derecho
        if (puntoEnRect(this->mouseX, this->mouseY, ANCHO_VENTANA - 55.0f, 6.0f, ANCHO_VENTANA - 10.0f, 44.0f)) {
            this->pausado = true;
            this->modalDetener = true;
            return;
        }

        // Boton Pausar o Continuar
        float bxPausa1 = 766.0f, byPausa1 = 415.0f, bxPausa2 = 1002.0f, byPausa2 = 486.0f;
        if (puntoEnRect(this->mouseX, this->mouseY, bxPausa1, byPausa1, bxPausa2, byPausa2)) {
            this->pausado = !this->pausado;
            return;
        }

        // Boton Detener
        float bxDet1 = 1018.0f, byDet1 = 415.0f, bxDet2 = 1254.0f, byDet2 = 486.0f;
        if (puntoEnRect(this->mouseX, this->mouseY, bxDet1, byDet1, bxDet2, byDet2)) {
            this->pausado = true;
            this->modalDetener = true;
            return;
        }

        // Botones menos y mas para ajustar la velocidad de los ciclos
        if (puntoEnRect(this->mouseX, this->mouseY, 695.0f, 556.0f, 718.0f, 578.0f)) {
            if (this->intervaloCicloMs < 2500) this->intervaloCicloMs += 150;
        }
        else if (puntoEnRect(this->mouseX, this->mouseY, 722.0f, 556.0f, 745.0f, 578.0f)) {
            if (this->intervaloCicloMs > 150) this->intervaloCicloMs -= 150;
        }
    }

    // Avanza el reloj y ejecuta ciclos de simulacion cuando no esta en pausa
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

                // Dispara particulas en la posicion exacta del proceso que termino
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

    // Dibuja toda la interfaz principal de simulacion con Round Robin, Memoria y Estadisticas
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

        // Proceso actualmente en ejecucion
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoNormal),
            18.0f, 105.0f, 0, "En ejecucion:");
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

        // Lista visual de los siguientes 5 procesos en la cola de ejecucion
        const vector<int>& colaIds = this->simulador->getColaRR().getCola();
        string tituloCola = "Cola de ejecucion (" + to_string(colaIds.size()) + "):";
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

        // Area superior derecha: Mapa grafico de la memoria
        const Memoria& mem = this->simulador->getMemoria();
        int totalMemKB = mem.getTotal();
        int ocupadaKB = mem.memoriaOcupada();
        int dispKB = mem.memoriaDisponible();
        float pctUso = (totalMemKB > 0) ? (static_cast<float>(ocupadaKB) * 100.0f / static_cast<float>(totalMemKB)) : 0.0f;

        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco), 262.0f, 64.0f, 0, "Memoria");
        string strCapacidad = to_string(totalMemKB / 1024) + "MB (" + to_string(totalMemKB) + " KB)";
        al_draw_text(this->rec.tituloMedio, al_color_html(TEMA.textoBlanco),
            1254.0f, 64.0f, ALLEGRO_ALIGN_RIGHT, strCapacidad.c_str());

        float memX1 = 262.0f, memY1 = 104.0f, memX2 = 1254.0f, memY2 = 345.0f;
        float memAncho = memX2 - memX1;
        al_draw_filled_rectangle(memX1, memY1, memX2, memY2, al_color_html(TEMA.panelLateral));
        al_draw_rectangle(memX1, memY1, memX2, memY2, al_color_html(TEMA.textoAtenuado), 1.5f);

        // Dibuja cada bloque proporcional a su tamano y prepara el tooltip si el cursor esta encima
        TooltipActivo tipProceso;
        const vector<Bloque>& bloques = mem.getBloques();

        for (const auto& blk : bloques) {
            float bx1 = memX1 + (static_cast<float>(blk.inicio) / static_cast<float>(totalMemKB)) * memAncho;
            float bx2 = memX1 + (static_cast<float>(blk.inicio + blk.tam) / static_cast<float>(totalMemKB)) * memAncho;

            if (!blk.libre) {
                dibujarBloqueMemoriaConOnda(this->rec, bx1 + 2.0f, memY1 + 3.0f, bx2 - 2.0f, memY2 - 3.0f,
                    blk, this->tiempoGlobal);

                // Si el raton pasa sobre el proceso muestra su ficha con id, tamaño y quantums
                if (!this->modalDetener && puntoEnRect(this->mouseX, this->mouseY, bx1, memY1, bx2, memY2)) {
                    al_draw_rectangle(bx1 + 1.5f, memY1 + 1.5f, bx2 - 1.5f, memY2 - 1.5f,
                        al_color_html(TEMA.textoBlanco), 2.5f);

                    int qEjecutado = blk.prcs.cuantoInicial - blk.prcs.cuanto;
                    tipProceso.visible = true;
                    tipProceso.x = this->mouseX;
                    tipProceso.y = this->mouseY;
                    tipProceso.titulo = "Proceso P" + to_string(blk.prcs.id);
                    tipProceso.lineas = {
                        "Tamano: " + to_string(blk.prcs.tam) + " KB (Bloque: " + to_string(blk.tam) + " KB)",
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

        // Dibuja las particulas de los procesos que acaban de terminar
        this->particulas.dibujar();


		/* Esta funcion no jalabajajajajaja,  pero la dejo comentada para que vean como se podria hacer un aviso flotante por si Ray lo quiere pober
        // Aviso flotante dentro de memoria cuando un proceso no cabe y queda en espera
        if (this->simulador->estaPendienteEnEspera()) {
            const Proceso& pend = this->simulador->getPendiente();
            string msgEspera = "Proceso P" + to_string(pend.id) + " (" + to_string(pend.tam) +
                " KB): NO cupo en la memoria, espera.";

            float warnW = al_get_text_width(this->rec.textoPequeno, msgEspera.c_str()) + 28.0f;
            float wx1 = memX2 - warnW - 10.0f;
            float wy1 = memY1 + 10.0f;
            float wx2 = memX2 - 10.0f;
            float wy2 = wy1 + 30.0f;

            dibujarTarjetaRedondeada(wx1, wy1, wx2, wy2,
                al_map_rgba(30, 15, 18, 230),
                al_color_html(TEMA.peligroRojo), 6.0f, 1.5f);
        }*/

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

        // Fila 1 de controles Tiempo, Ciclo, Pausar y Detener
        dibujarTarjetaRedondeada(262.0f, 415.0f, 498.0f, 486.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 424.0f, 0, "Tiempo de simulacion");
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

        // Tarjeta de estadisticas de Memoria y botones de velocidad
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

        // Tarjeta de estadisticas de Procesos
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

        // Tarjeta de estadisticas de Huecos libres
        int numHuecos = 0, huecoPeq = 0, huecoGde = 0;
        mem.obtenerEstadisticasHuecos(numHuecos, huecoPeq, huecoGde);

        dibujarTarjetaRedondeada(262.0f, 608.0f, 750.0f, 700.0f,
            al_color_html(TEMA.tarjetaFondo), al_color_html(TEMA.bordeSutil), 12.0f, 1.0f);
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 618.0f, 0, "Huecos");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 278.0f, 642.0f, 0, "Disponibles");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 445.0f, 642.0f, 0, "+Pequeno");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 610.0f, 642.0f, 0, "+Grande");

        string strHDisp = to_string(numHuecos);
        string strHPeq = to_string(huecoPeq) + " KB";
        string strHGde = to_string(huecoGde) + " KB";
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 278.0f, 666.0f, 0, strHDisp.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 445.0f, 666.0f, 0, strHPeq.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 610.0f, 666.0f, 0, strHGde.c_str());

        // Tarjeta del proceso que esta esperando entrar a memoria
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
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 948.0f, 642.0f, 0, "Tamano req.");
        al_draw_text(this->rec.textoPequeno, al_color_html(TEMA.textoAtenuado), 1115.0f, 642.0f, 0, "Quantum req.");

        string strPendId = "P" + to_string(pend.id);
        string strPendTam = to_string(pend.tam) + " KB";
        string strPendQ = to_string(pend.cuantoInicial) + " ticks";
        al_draw_text(this->rec.textoBold, pend.obtenerColor(), 782.0f, 666.0f, 0, strPendId.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 948.0f, 666.0f, 0, strPendTam.c_str());
        al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco), 1115.0f, 666.0f, 0, strPendQ.c_str());

        // Dibuja el tooltip del proceso en memoria por encima de las tarjetas
        dibujarTooltipFlotante(this->rec, tipProceso);

        // Ventana de confirmacion cuando se pulsa Detener o la X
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
                (mx1 + mx2) * 0.5f, my1 + 26.0f, ALLEGRO_ALIGN_CENTER, "Detener simulacion");
            al_draw_text(this->rec.textoRegular, al_color_html(TEMA.textoNormal),
                (mx1 + mx2) * 0.5f, my1 + 74.0f, ALLEGRO_ALIGN_CENTER,
                "Realmente quieres terminar el proceso?");

            bool hoverSi = puntoEnRect(this->mouseX, this->mouseY, mx1 + 45.0f, my1 + 135.0f, mx1 + 210.0f, my1 + 182.0f);
            dibujarTarjetaRedondeada(mx1 + 45.0f, my1 + 135.0f, mx1 + 210.0f, my1 + 182.0f,
                hoverSi ? al_color_html(TEMA.peligroHover) : al_color_html(TEMA.peligroRojo),
                al_color_html(TEMA.textoBlanco), 8.0f, 1.0f);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
                mx1 + 127.5f, my1 + 149.0f, ALLEGRO_ALIGN_CENTER, "Si, terminar");

            bool hoverNo = puntoEnRect(this->mouseX, this->mouseY, mx1 + 250.0f, my1 + 135.0f, mx1 + 415.0f, my1 + 182.0f);
            dibujarTarjetaRedondeada(mx1 + 250.0f, my1 + 135.0f, mx1 + 415.0f, my1 + 182.0f,
                hoverNo ? al_color_html(TEMA.tarjetaHover) : al_color_html(TEMA.tarjetaFondo),
                al_color_html(TEMA.bordeSutil), 8.0f, 1.0f);
            al_draw_text(this->rec.textoBold, al_color_html(TEMA.textoBlanco),
                mx1 + 332.5f, my1 + 149.0f, ALLEGRO_ALIGN_CENTER, "No, volver");
        }
    }

public:
    // Arranca Allegro, sus complementos, la ventana y los eventos de raton y teclado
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
        al_set_window_title(this->display, "SiMP - Simulador de Memoria y Planeacion");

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

    // Bucle principal de la aplicacion a 60 cuadros por segundo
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