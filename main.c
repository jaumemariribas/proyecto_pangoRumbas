/**
 * @file main.c
 * @brief Proyecto Roomba - Entrega 3: una neurona que aprende sola a explorar
 * @author Hector Llorca Bertomeu
 * @author Adrian Fernandez Perez
 * @author Daniel Nuñez Ferrando
 * @author Jaume Mari Ribas
 * @date 21/12/2026
 *
 * IDEA
 * En cada paso el robot elige hacia cuál de las 4 direcciones se mueve.
 * Para cada dirección, una neurona calcula una "nota" a partir de 4 entradas:
 *
 *   nota = w[0]*obstaculo + w[1]*visitada + w[2]*cercania + w[3]*girar + sesgo
 *
 * y el robot va hacia la dirección con mejor nota. Al principio los pesos w
 * valen 0: nadie le dice qué es bueno. Los aprende solo (Q-learning) con las
 * recompensas que recibe al moverse:
 *   +1 casilla nueva, -0.3 casilla repetida, -0.3 girar, -2 chocar.
 * Al acabar se imprimen los pesos aprendidos.
 *
 * Reflejos programados a mano: limpiar si hay suciedad y volver a la base
 * a recargar cuando la batería justo da para volver.
 *
 * USO DE IA:
 * Se ha usado un asistente de IA (Claude) para proponer y escribir este
 * comportamiento y sus comentarios.
 */

#include "simula.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAXD     100       /* Tamaño máximo del mapa que puede recordar */
#define INF      100000
#define TASA     0.05f     /* Velocidad de aprendizaje */
#define GAMMA    0.9f      /* Cuánto importa lo que viene después */
#define MARGEN   20        /* Colchón de batería para volver a la base */

/* Direcciones: 0 = Este (x+1), 1 = Sur (y+1), 2 = Oeste (x-1), 3 = Norte (y-1).
 * El ángulo de la dirección d es d * PI/2 (la y crece hacia abajo). */
const int DX[4] = {1, 0, -1, 0};
const int DY[4] = {0, 1, 0, -1};

/* Lo que el robot recuerda del mapa */
int base_x, base_y;
char obstaculo[MAXD][MAXD];
char visitada[MAXD][MAXD];
int dist_frontera[MAXD][MAXD];  /* Pasos hasta la casilla sin explorar más cercana */
int dist_base[MAXD][MAXD];      /* Pasos hasta la base */
int cola[MAXD * MAXD];

/* La neurona */
float w[4], sesgo;
float epsilon = 0.2f;           /* Probabilidad de probar algo al azar */
float entrada_previa[4];        /* Lo que vio en la última decisión */
int hay_previa = 0;
float recompensa = 0;           /* Lo que ha ganado desde la última decisión */

/* Estado del movimiento */
int rumbo;                      /* Dirección a la que mira el robot */
int elegida = -1;               /* Dirección que ha elegido (-1 = toca decidir) */
int volviendo = 0;              /* 1 mientras vuelve a la base o carga */

/* ======================= MAPA ======================= */

int dentro(int x, int y) { return x >= 0 && y >= 0 && x < MAXD && y < MAXD; }

int libre(int x, int y) { return dentro(x, y) && !obstaculo[x][y]; }

/* Búsqueda en anchura: distancia de cada casilla visitada al objetivo más
 * cercano, pasando solo por casillas visitadas (seguras). El objetivo es la
 * base o, si hacia_base es 0, cualquier casilla sin explorar. */
void bfs(int dist[MAXD][MAXD], int hacia_base) {
    int ini = 0, fin = 0;
    for (int x = 0; x < MAXD; x++) {
        for (int y = 0; y < MAXD; y++) {
            int objetivo = hacia_base ? (x == base_x && y == base_y)
                                      : (!obstaculo[x][y] && !visitada[x][y]);
            dist[x][y] = objetivo ? 0 : INF;
            if (objetivo) cola[fin++] = x * MAXD + y;
        }
    }
    while (ini < fin) {
        int x = cola[ini] / MAXD, y = cola[ini] % MAXD;
        ini++;
        for (int d = 0; d < 4; d++) {
            int nx = x + DX[d], ny = y + DY[d];
            if (libre(nx, ny) && visitada[nx][ny] && dist[nx][ny] == INF) {
                dist[nx][ny] = dist[x][y] + 1;
                cola[fin++] = nx * MAXD + ny;
            }
        }
    }
}

/* Un ciclo de ir hacia d: si no mira hacia ahí gira, si no avanza.
 * Devuelve 0 si solo ha girado y 1 si ha intentado avanzar. */
int ir(int d) {
    if (d != rumbo) {
        float giro = d * M_PI / 2 - rmb_state().heading;
        while (giro > M_PI)  giro -= 2 * M_PI;
        while (giro < -M_PI) giro += 2 * M_PI;
        rmb_turn(giro);
        rumbo = d;
        return 0;
    }
    int x = rmb_state().x, y = rmb_state().y;
    rmb_forward();
    if (rmb_bumper()) {
        if (dentro(x + DX[d], y + DY[d])) obstaculo[x + DX[d]][y + DY[d]] = 1;
    } else {
        visitada[x + DX[d]][y + DY[d]] = 1;
    }
    return 1;
}

/* ======================= NEURONA ======================= */

/* Las 4 entradas de la neurona para la dirección d (todas entre 0 y 1) */
void entradas(int d, float e[4]) {
    int nx = rmb_state().x + DX[d], ny = rmb_state().y + DY[d];
    e[0] = !libre(nx, ny);                            /* ¿Hay obstáculo? */
    e[1] = libre(nx, ny) && visitada[nx][ny];         /* ¿Ya la he pisado? */
    e[2] = libre(nx, ny) ? 1.0f / (1 + dist_frontera[nx][ny]) : 0; /* ¿Cerca de lo sin explorar? */
    e[3] = (d != rumbo);                              /* ¿Hay que girar? */
}

float nota(const float e[4]) {
    return w[0] * e[0] + w[1] * e[1] + w[2] * e[2] + w[3] * e[3] + sesgo;
}

/* Elige dirección y, de paso, aprende de la decisión anterior:
 * la nota que le dio debería parecerse a lo que ganó + lo mejor que puede hacer ahora. */
int decidir() {
    float e[4][4];
    int mejor = 0;
    for (int d = 0; d < 4; d++) {
        entradas(d, e[d]);
        if (nota(e[d]) > nota(e[mejor])) mejor = d;
    }

    if (hay_previa) {
        float error = recompensa + GAMMA * nota(e[mejor]) - nota(entrada_previa);
        for (int i = 0; i < 4; i++) w[i] += TASA * error * entrada_previa[i];
        sesgo += TASA * error;
    }

    int d = mejor;
    if ((float)rand() / RAND_MAX < epsilon) d = rand() % 4;  /* Explorar al azar */
    if (epsilon > 0.01f) epsilon *= 0.995f;                  /* Cada vez menos */

    for (int i = 0; i < 4; i++) entrada_previa[i] = e[d][i];
    hay_previa = 1;
    recompensa = 0;
    return d;
}

/* ======================= REFLEJOS ======================= */

/* Devuelve 1 si este ciclo lo usa la batería (volver o recargar) */
int gestionar_bateria() {
    int x = rmb_state().x, y = rmb_state().y;
    if (!volviendo && rmb_battery() > dist_base[x][y] * 1.1f + MARGEN) return 0;

    volviendo = 1;
    hay_previa = 0;      /* Esto no lo ha decidido la neurona: no aprende de ello */
    elegida = -1;
    if (rmb_at_base()) {
        if (rmb_battery() < 1000) {
            rmb_load();
            return 1;
        }
        volviendo = 0;   /* Cargada: a seguir explorando */
        return 0;
    }

    int mejor = 0;       /* Vecino más cerca de la base */
    for (int d = 1; d < 4; d++) {
        int nx = x + DX[d], ny = y + DY[d], mx = x + DX[mejor], my = y + DY[mejor];
        if (!libre(mx, my) || (libre(nx, ny) && dist_base[nx][ny] < dist_base[mx][my])) mejor = d;
    }
    ir(mejor);
    return 1;
}

/* ======================= SIMULACIÓN ======================= */

void init() {
    rmb_awake(&base_x, &base_y);
    rumbo = ((int)lroundf(rmb_state().heading / (M_PI / 2)) % 4 + 4) % 4;
    visitada[base_x][base_y] = 1;
    obstaculo[base_x - DX[rumbo]][base_y - DY[rumbo]] = 1;  /* El muro de la base */
}

void comportamiento() {  /* Exactamente una acción por ciclo */
    bfs(dist_base, 1);
    if (gestionar_bateria()) return;

    if (rmb_ifr() > 0) {   /* Casilla sucia: limpiar */
        rmb_clean();
        return;
    }

    if (elegida < 0) {
        bfs(dist_frontera, 0);
        elegida = decidir();
    }

    int x = rmb_state().x, y = rmb_state().y;
    int era_nueva = libre(x + DX[elegida], y + DY[elegida]) && !visitada[x + DX[elegida]][y + DY[elegida]];
    if (!ir(elegida)) {    /* Solo ha girado: avanzará en el siguiente ciclo */
        recompensa -= 0.3f;
        return;
    }
    if (rmb_bumper())   recompensa -= 2;
    else if (era_nueva) recompensa += 1;
    else                recompensa -= 0.3f;
    elegida = -1;
}

void end() {
    printf("Pesos aprendidos: obstaculo %.2f, visitada %.2f, cercania %.2f, girar %.2f, sesgo %.2f\n",
           w[0], w[1], w[2], w[3], sesgo);
    visualize();
}

int main(int argc, char *argv[]) {
    if (argc > 1 && load_map(argv[1]) != 0) {
        printf("No se pudo cargar el mapa %s\n", argv[1]);
        return 1;
    }

    configure(init, comportamiento, end, 2000);
    run();
    return 0;
}
