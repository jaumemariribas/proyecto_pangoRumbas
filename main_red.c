/**
 * @file main_red.c
 * @brief Proyecto Roomba - Comportamiento experimental: red neuronal que aprende sola
 * @author Hector Llorca Bertomeu
 * @author Adrian Fernandez Perez
 * @author Daniel Nuñez Ferrando
 * @author Jaume Mari Ribas
 * @date 21/12/2026
 *
 * IDEA
 * ----
 * El robot no sigue un barrido fijo: en cada paso decide hacia cuál de las
 * 4 direcciones (Este, Sur, Oeste, Norte) se mueve. Para decidir usa una red
 * neuronal pequeña que estima lo "bueno" que es moverse en cada dirección
 * (su valor Q). Nadie le dice qué dirección es la correcta: la red aprende
 * sola por refuerzo (Q-learning) a partir de las recompensas que recibe:
 *
 *   +1.0  por pisar una casilla nueva
 *   -0.3  por volver a una casilla ya visitada
 *   -2.0  por chocar
 *   -0.15 por tener que girar (gasta un ciclo y batería)
 *
 * Arquitectura "híbrida", como en robótica real:
 *   - REFLEJOS (programados a mano, por seguridad): limpiar si hay suciedad,
 *     volver a la base cuando la batería no da para más y recargar al final.
 *   - NAVEGACIÓN (aprendida): qué dirección tomar. Es lo que aprende la red.
 *
 * Memoria entre ejecuciones: al terminar guarda los pesos en pesos_red.txt y
 * al empezar los carga, así cada ejecución parte de lo aprendido en las
 * anteriores. En aprendizaje.csv se apunta cómo va aprendiendo episodio a
 * episodio. Si se borra pesos_red.txt, la red vuelve a empezar desde cero.
 *
 * Compilar:  gcc main_red.c simula.o -Wall -Wextra -lm -o roomba_red
 * Ejecutar:  ./roomba_red maps/random3.pgm
 *
 * USO DE IA:
 * Se ha usado un asistente de IA (Claude) para proponer y escribir este
 * comportamiento experimental y sus comentarios.
 */

#include "simula.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* ======================= PARÁMETROS ======================= */

#define CICLOS          2000   /* Duración de la simulación */
#define MAXD            128    /* Tamaño máximo del mapa que puede recordar */
#define INF             100000

#define N_ENT           8      /* Entradas de la red (características) */
#define N_OCU           12     /* Neuronas de la capa oculta */

#define TASA_APRENDIZAJE 0.01f
#define GAMMA            0.9f  /* Cuánto importan las recompensas futuras */
#define EPS_INICIAL      0.30f /* Exploración al principio (acciones al azar) */
#define EPS_MINIMO       0.02f

#define R_NUEVA          1.0f
#define R_REPETIDA      -0.3f
#define R_CHOQUE        -2.0f
#define R_GIRO          -0.15f

#define MARGEN_BATERIA   20    /* Colchón para no quedarse a 0 */

#define FICHERO_PESOS   "pesos_red.txt"
#define FICHERO_LOG     "aprendizaje.csv"

/* Direcciones: 0 = Este (x+1), 1 = Sur (y+1), 2 = Oeste (x-1), 3 = Norte (y-1).
 * En el simulador la y crece hacia abajo y heading = PI/2 mueve hacia y+1. */
const int DX[4] = {1, 0, -1, 0};
const int DY[4] = {0, 1, 0, -1};
const float ANGULO[4] = {0, M_PI / 2, M_PI, -M_PI / 2};

/* ======================= MEMORIA DEL MAPA ======================= */

int base_x, base_y;
unsigned char obstaculo[MAXD][MAXD];  /* 1 si sabemos que hay obstáculo */
unsigned short visitas[MAXD][MAXD];   /* Veces que hemos pisado la casilla */
int dist_frontera[MAXD][MAXD];        /* Distancia a la casilla desconocida más cercana */
int dist_frontera_limpia[MAXD][MAXD]; /* Igual, pero sin obstáculos al lado */
int dist_base[MAXD][MAXD];            /* Distancia a la base por casillas visitadas */
int cola[MAXD * MAXD];

/* ======================= RED NEURONAL ======================= */

float w1[N_OCU][N_ENT], b1[N_OCU];   /* Capa oculta */
float w2[N_OCU], b2;                  /* Capa de salida (un único valor Q) */
int episodio = 0;                     /* Ejecuciones que lleva aprendidas */

/* Experiencia pendiente de aprender: lo que vio y lo que hizo en la última decisión */
int tiene_previo = 0;
float ent_previa[N_ENT];
float recompensa_acum = 0;

/* Ejecución de la acción elegida (girar puede costar un ciclo antes de avanzar) */
int dir_actual = -1;
int falta_avanzar = 0;

/* Estado de los reflejos */
int ciclo = 0;
int volviendo = 0;      /* 1 mientras vuelve a la base para recargar */
int fin_de_jornada = 0; /* 1 cuando ya toca volver a casa y quedarse cargando */
int sin_frontera = 0;   /* 1 cuando no queda nada alcanzable por explorar */

/* Estadísticas para ver si aprende */
float recompensa_total = 0;
float error_td_total = 0;
int n_aprendizajes = 0;
int choques = 0;
int celdas = 0;
float epsilon = EPS_INICIAL;

/* ======================= UTILIDADES ======================= */

float aleatorio() { return (float)rand() / (float)RAND_MAX; }

float normalizar_angulo(float angulo) {
    while (angulo > M_PI)  { angulo -= 2 * M_PI; }
    while (angulo < -M_PI) { angulo += 2 * M_PI; }
    return angulo;
}

int dentro(int x, int y) { return x >= 0 && y >= 0 && x < MAXD && y < MAXD; }

int es_obstaculo(int x, int y) { return !dentro(x, y) || obstaculo[x][y]; }

int es_desconocida(int x, int y) { return dentro(x, y) && !obstaculo[x][y] && visitas[x][y] == 0; }

/* Dirección (0..3) que más se parece al heading actual */
int direccion_actual() {
    float h = rmb_state().heading;
    int mejor = 0;
    for (int d = 1; d < 4; d++) {
        if (fabsf(normalizar_angulo(ANGULO[d] - h)) < fabsf(normalizar_angulo(ANGULO[mejor] - h))) {
            mejor = d;
        }
    }
    return mejor;
}

/* Las paredes exteriores empiezan en la coordenada 0: si chocamos con una,
 * marcamos la línea entera y nos ahorramos chocar con cada casilla. */
void marcar_obstaculo(int x, int y) {
    if (!dentro(x, y)) return;
    obstaculo[x][y] = 1;
    if (x == 0) for (int i = 0; i < MAXD; i++) obstaculo[0][i] = 1;
    if (y == 0) for (int i = 0; i < MAXD; i++) obstaculo[i][0] = 1;
}

/* ======================= BÚSQUEDAS EN ANCHURA (BFS) ======================= */

/* Distancia desde cada casilla visitada hasta la casilla "objetivo" más
 * cercana, moviéndose solo por casillas ya visitadas (seguras). */
void bfs_frontera(int dist[MAXD][MAXD], int solo_limpias) {
    int ini = 0, fin = 0;
    for (int x = 0; x < MAXD; x++) {
        for (int y = 0; y < MAXD; y++) {
            dist[x][y] = INF;
            if (!es_desconocida(x, y)) continue;
            if (solo_limpias) {
                int junto_obstaculo = 0;
                for (int d = 0; d < 4; d++) {
                    int nx = x + DX[d], ny = y + DY[d];
                    if (dentro(nx, ny) && obstaculo[nx][ny]) junto_obstaculo = 1;
                }
                if (junto_obstaculo) continue;
            }
            /* Solo interesan las desconocidas que tocan una visitada */
            int toca_visitada = 0;
            for (int d = 0; d < 4; d++) {
                int nx = x + DX[d], ny = y + DY[d];
                if (dentro(nx, ny) && visitas[nx][ny] > 0) toca_visitada = 1;
            }
            if (!toca_visitada) continue;
            dist[x][y] = 0;
            cola[fin++] = x * MAXD + y;
        }
    }
    while (ini < fin) {
        int c = cola[ini++];
        int x = c / MAXD, y = c % MAXD;
        for (int d = 0; d < 4; d++) {
            int nx = x + DX[d], ny = y + DY[d];
            if (!dentro(nx, ny) || visitas[nx][ny] == 0 || obstaculo[nx][ny]) continue;
            if (dist[nx][ny] != INF) continue;
            dist[nx][ny] = dist[x][y] + 1;
            cola[fin++] = nx * MAXD + ny;
        }
    }
}

/* Distancia desde cada casilla visitada hasta la base */
void bfs_base() {
    int ini = 0, fin = 0;
    for (int x = 0; x < MAXD; x++) {
        for (int y = 0; y < MAXD; y++) {
            dist_base[x][y] = INF;
        }
    }
    dist_base[base_x][base_y] = 0;
    cola[fin++] = base_x * MAXD + base_y;
    while (ini < fin) {
        int c = cola[ini++];
        int x = c / MAXD, y = c % MAXD;
        for (int d = 0; d < 4; d++) {
            int nx = x + DX[d], ny = y + DY[d];
            if (!dentro(nx, ny) || visitas[nx][ny] == 0 || obstaculo[nx][ny]) continue;
            if (dist_base[nx][ny] != INF) continue;
            dist_base[nx][ny] = dist_base[x][y] + 1;
            cola[fin++] = nx * MAXD + ny;
        }
    }
}

/* ======================= RED: PERCEPCIÓN ======================= */

/* Convierte lo que el robot sabe sobre la dirección d en números para la red.
 * La misma red evalúa las 4 direcciones (comparte pesos), así aprende mucho
 * más rápido que con una salida por dirección. */
void caracteristicas(int d, float f[N_ENT]) {
    int x = rmb_state().x, y = rmb_state().y;
    int nx = x + DX[d], ny = y + DY[d];
    int dir = direccion_actual();

    /* 0: ¿sabemos que hay un obstáculo justo ahí? */
    f[0] = es_obstaculo(nx, ny) ? 1.0f : 0.0f;

    /* 1: ¿cuántas veces hemos pisado esa casilla? (0 = nunca, 1 = muchas) */
    int v = dentro(nx, ny) ? visitas[nx][ny] : 0;
    f[1] = (v > 4 ? 4 : v) / 4.0f;

    /* 2: casillas desconocidas en línea recta en esa dirección (hasta 6) */
    int libres = 0;
    for (int k = 1; k <= 6; k++) {
        int rx = x + DX[d] * k, ry = y + DY[d] * k;
        if (es_obstaculo(rx, ry)) break;
        if (visitas[rx][ry] == 0) libres++;
    }
    f[2] = libres / 6.0f;

    /* 3 y 4: cercanía de la zona sin explorar más próxima yendo por ahí */
    int df = 0, dl = 0;
    if (es_obstaculo(nx, ny)) {
        df = dl = INF;
    } else if (visitas[nx][ny] == 0) {
        df = 0;
        dl = INF;
        int junto = 0;
        for (int k = 0; k < 4; k++) {
            if (dentro(nx + DX[k], ny + DY[k]) && obstaculo[nx + DX[k]][ny + DY[k]]) junto = 1;
        }
        if (!junto) dl = 0;
    } else {
        df = dist_frontera[nx][ny];
        dl = dist_frontera_limpia[nx][ny];
    }
    f[3] = df >= INF ? 0.0f : 1.0f / (1.0f + df);
    f[4] = dl >= INF ? 0.0f : 1.0f / (1.0f + dl);

    /* 5: obstáculos conocidos alrededor de esa casilla (indica si es una pared) */
    int obs = 0;
    for (int k = 0; k < 4; k++) {
        int ax = nx + DX[k], ay = ny + DY[k];
        if (ax == x && ay == y) continue;
        if (dentro(ax, ay) && obstaculo[ax][ay]) obs++;
    }
    f[5] = obs / 3.0f;

    /* 6: ¿ya miramos hacia ahí? (no hace falta girar) */
    f[6] = (d == dir) ? 1.0f : 0.0f;

    /* 7: ¿es dar media vuelta? */
    f[7] = (d == (dir + 2) % 4) ? 1.0f : 0.0f;
}

/* ======================= RED: CÁLCULO Y APRENDIZAJE ======================= */

/* Propagación hacia delante: devuelve Q y deja en h la capa oculta */
float red_q(const float x[N_ENT], float h[N_OCU]) {
    float q = b2;
    for (int j = 0; j < N_OCU; j++) {
        float s = b1[j];
        for (int i = 0; i < N_ENT; i++) s += w1[j][i] * x[i];
        h[j] = tanhf(s);
        q += w2[j] * h[j];
    }
    return q;
}

/* Retropropagación: acerca Q(x) al objetivo con descenso por gradiente */
void red_aprender(const float x[N_ENT], float objetivo) {
    float h[N_OCU];
    float q = red_q(x, h);
    float error = q - objetivo;
    if (error > 5) error = 5;     /* Evita saltos bruscos de los pesos */
    if (error < -5) error = -5;

    for (int j = 0; j < N_OCU; j++) {
        float g = error * w2[j] * (1 - h[j] * h[j]);
        w2[j] -= TASA_APRENDIZAJE * error * h[j];
        for (int i = 0; i < N_ENT; i++) w1[j][i] -= TASA_APRENDIZAJE * g * x[i];
        b1[j] -= TASA_APRENDIZAJE * g;
    }
    b2 -= TASA_APRENDIZAJE * error;

    error_td_total += fabsf(error);
    n_aprendizajes++;
}

void red_iniciar_aleatoria() {
    for (int j = 0; j < N_OCU; j++) {
        for (int i = 0; i < N_ENT; i++) w1[j][i] = (aleatorio() - 0.5f);
        b1[j] = (aleatorio() - 0.5f) * 0.2f;
        w2[j] = (aleatorio() - 0.5f) * 0.5f;
    }
    b2 = 0;
    episodio = 0;
}

void red_cargar() {
    FILE *f = fopen(FICHERO_PESOS, "r");
    if (f == NULL) {
        red_iniciar_aleatoria();
        return;
    }
    int ok = fscanf(f, "%d", &episodio) == 1;
    for (int j = 0; j < N_OCU && ok; j++) {
        for (int i = 0; i < N_ENT && ok; i++) ok = fscanf(f, "%f", &w1[j][i]) == 1;
        if (ok) ok = fscanf(f, "%f", &b1[j]) == 1;
        if (ok) ok = fscanf(f, "%f", &w2[j]) == 1;
    }
    if (ok) ok = fscanf(f, "%f", &b2) == 1;
    fclose(f);
    if (!ok) red_iniciar_aleatoria();   /* Fichero roto: empezar de cero */
}

void red_guardar() {
    FILE *f = fopen(FICHERO_PESOS, "w");
    if (f == NULL) return;
    fprintf(f, "%d\n", episodio);
    for (int j = 0; j < N_OCU; j++) {
        for (int i = 0; i < N_ENT; i++) fprintf(f, "%f ", w1[j][i]);
        fprintf(f, "%f %f\n", b1[j], w2[j]);
    }
    fprintf(f, "%f\n", b2);
    fclose(f);
}

/* ======================= RED: DECISIÓN ======================= */

/* Elige dirección (ε-greedy) y aprende de la decisión anterior (Q-learning):
 *   Q(antes) <- recompensa + GAMMA * max Q(ahora) */
int decidir() {
    float f[4][N_ENT], q[4], h[N_OCU];
    int mejor = 0;
    for (int d = 0; d < 4; d++) {
        caracteristicas(d, f[d]);
        q[d] = red_q(f[d], h);
        if (q[d] > q[mejor]) mejor = d;
    }

    if (tiene_previo) {
        red_aprender(ent_previa, recompensa_acum + GAMMA * q[mejor]);
    }

    /* Exploración: a veces prueba algo al azar para descubrir cosas nuevas */
    int elegida = mejor;
    if (aleatorio() < epsilon) elegida = rand() % 4;

    for (int i = 0; i < N_ENT; i++) ent_previa[i] = f[elegida][i];
    tiene_previo = 1;
    recompensa_acum = 0;

    /* ¿Queda algo alcanzable por explorar? */
    sin_frontera = 1;
    for (int d = 0; d < 4; d++) {
        if (f[d][3] > 0) sin_frontera = 0;
    }
    return elegida;
}

/* Ejecuta un ciclo de "ir en la dirección d": girar si hace falta, si no avanzar.
 * Devuelve 1 si en este ciclo ha avanzado (o chocado) y 0 si solo ha girado. */
int mover_hacia(int d) {
    float dif = normalizar_angulo(ANGULO[d] - rmb_state().heading);
    if (fabsf(dif) > 0.05f) {
        rmb_turn(dif);
        return 0;
    }
    int x = rmb_state().x, y = rmb_state().y;
    rmb_forward();
    if (rmb_bumper()) {
        marcar_obstaculo(x + DX[d], y + DY[d]);
        choques++;
    }
    return 1;
}

/* Apunta la casilla actual como visitada y devuelve si era nueva */
int registrar_posicion() {
    int x = rmb_state().x, y = rmb_state().y;
    if (!dentro(x, y)) return 0;
    int nueva = visitas[x][y] == 0;
    if (visitas[x][y] < 60000) visitas[x][y]++;
    if (nueva) celdas++;
    return nueva;
}

/* ======================= REFLEJOS: BATERÍA ======================= */

/* Un paso hacia la base siguiendo el camino más corto por casillas visitadas */
void paso_hacia_base() {
    int x = rmb_state().x, y = rmb_state().y;
    int mejor = -1;
    for (int d = 0; d < 4; d++) {
        int nx = x + DX[d], ny = y + DY[d];
        if (!dentro(nx, ny) || obstaculo[nx][ny]) continue;
        if (mejor < 0 || dist_base[nx][ny] < dist_base[x + DX[mejor]][y + DY[mejor]]) mejor = d;
    }
    if (mejor < 0) {          /* No debería pasar: girar para no quedarse quieto */
        rmb_turn(M_PI / 2);
        return;
    }
    if (mover_hacia(mejor) && !rmb_bumper()) registrar_posicion();
}

/* Devuelve 1 si este ciclo lo usan los reflejos de batería */
int gestionar_bateria() {
    int x = rmb_state().x, y = rmb_state().y;
    float bat = rmb_state().battery;
    int dist = dentro(x, y) ? dist_base[x][y] : INF;
    if (dist >= INF) dist = abs(x - base_x) + abs(y - base_y);
    int restantes = CICLOS - ciclo;

    /* Volver cuesta ~1 por paso más algún giro (0.1 y un ciclo cada uno) */
    float necesaria = dist * 1.1f + MARGEN_BATERIA;
    int ciclos_volver = dist + dist / 3 + 4;

    /* Al final de la jornada interesa estar en la base con la batería llena */
    float carga_al_llegar = bat - dist * 1.1f;
    int ciclos_para_llenar = (int)((1000 - carga_al_llegar) / 10) + 1;
    if (restantes <= ciclos_volver + ciclos_para_llenar || sin_frontera) fin_de_jornada = 1;

    if (!volviendo && (bat <= necesaria || fin_de_jornada)) {
        volviendo = 1;
        tiene_previo = 0;    /* Esta experiencia no la decidió la red */
        falta_avanzar = 0;
    }
    if (!volviendo) return 0;

    if (rmb_at_base()) {
        if (bat < 1000 || fin_de_jornada) {
            rmb_load();      /* Recargar (o esperar en la base sin gastar) */
            return 1;
        }
        volviendo = 0;       /* Cargado: a seguir explorando */
        return 0;
    }
    paso_hacia_base();
    return 1;
}

/* ======================= SIMULACIÓN ======================= */

void init() {
    rmb_awake(&base_x, &base_y);
    srand((unsigned)time(NULL));
    red_cargar();
    episodio++;
    /* Cuanto más ha aprendido en ejecuciones anteriores, menos explora al azar */
    epsilon = EPS_INICIAL / (1.0f + episodio * 0.5f);
    if (epsilon < EPS_MINIMO) epsilon = EPS_MINIMO;

    for (int x = 0; x < MAXD; x++) {
        for (int y = 0; y < MAXD; y++) {
            obstaculo[x][y] = 0;
            visitas[x][y] = 0;
        }
    }
    /* La base está pegada a un muro: el robot mira justo al lado contrario */
    int d = direccion_actual();
    marcar_obstaculo(base_x - DX[d], base_y - DY[d]);
    registrar_posicion();
}

void comportamiento() {  /* Exactamente una acción por ciclo */
    ciclo++;
    bfs_base();

    if (gestionar_bateria()) return;     /* Reflejo: volver o recargar */

    if (rmb_ifr() > 0) {                 /* Reflejo: casilla sucia, limpiar */
        rmb_clean();
        return;
    }

    /* Navegación aprendida */
    if (!falta_avanzar) {
        bfs_frontera(dist_frontera, 0);
        bfs_frontera(dist_frontera_limpia, 1);
        dir_actual = decidir();
        if (sin_frontera) {              /* Nada más por explorar: a casa */
            fin_de_jornada = 1;
            rmb_turn(0);
            return;
        }
        falta_avanzar = 1;
    }

    if (!mover_hacia(dir_actual)) {      /* Solo ha girado: avanzará el siguiente ciclo */
        recompensa_acum += R_GIRO;
        recompensa_total += R_GIRO;
        return;
    }
    falta_avanzar = 0;

    float r;
    if (rmb_bumper()) {
        r = R_CHOQUE;
    } else {
        r = registrar_posicion() ? R_NUEVA : R_REPETIDA;
    }
    recompensa_acum += r;
    recompensa_total += r;

    /* Menos exploración al azar a medida que gana experiencia */
    epsilon *= 0.998f;
    if (epsilon < EPS_MINIMO) epsilon = EPS_MINIMO;
}

void end() {
    red_guardar();

    FILE *f = fopen(FICHERO_LOG, "a");
    if (f != NULL) {
        fprintf(f, "%d,%.1f,%.3f,%.3f,%d,%d\n", episodio, recompensa_total,
                n_aprendizajes ? error_td_total / n_aprendizajes : 0.0f, epsilon, celdas, choques);
        fclose(f);
    }
    printf("Episodio %d: recompensa %.1f, celdas nuevas %d, choques %d\n",
           episodio, recompensa_total, celdas, choques);
    visualize();
}

int main(int argc, char *argv[]) {
    if (argc > 1 && load_map(argv[1]) != 0) {
        printf("No se pudo cargar el mapa %s\n", argv[1]);
        return 1;
    }

    configure(init, comportamiento, end, CICLOS);
    run();
    return 0;
}
