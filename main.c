/**
 * @file main.c
 * @brief Proyecto Roomba - Entrega 3: robot que aprende solo a moverse
 * @author Hector Llorca Bertomeu
 * @author Adrian Fernandez Perez
 * @author Daniel Nuñez Ferrando
 * @author Jaume Mari Ribas
 * @date 21/12/2026
 *
 * En vez de hacer un barrido fijo, el robot decide en cada paso hacia donde
 * ir (arriba, abajo, izquierda o derecha). Para eso tiene una "neurona" que
 * le pone una nota a cada direccion segun lo que ve, y va hacia la que tenga
 * mejor nota. Al principio no sabe nada y va aprendiendo con premios y
 * castigos: le premiamos cuando llega a una casilla nueva y le castigamos
 * cuando choca, repite casilla o gira. Al final de la simulacion se imprime
 * lo que ha aprendido.
 *
 * Lo de limpiar y lo de volver a cargar la bateria no lo aprende, eso lo
 * hace siempre igual.
 *
 * USO DE IA:
 * Hemos usado un asistente de IA (Claude) para ayudarnos a plantear la idea de
 * la neurona, a programarla y a revisar el codigo y los comentarios.
 */

#include "simula.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAXD     100       /* Lo mas grande que puede ser el mapa */
#define INF      100000    /* "Muy lejos" */
#define TASA     0.05f     /* Lo rapido que aprende */
#define GAMMA    0.9f      /* Cuanto le importa lo que pasara despues */
#define MARGEN   20        /* Colchon para no quedarse a 0 */

/* Las 4 direcciones: 0 derecha, 1 abajo, 2 izquierda, 3 arriba
 * (en el simulador la y crece hacia abajo) */
const int DX[4] = {1, 0, -1, 0};
const int DY[4] = {0, 1, 0, -1};

/* Lo que el robot se va apuntando del mapa */
int base_x, base_y;
char obstaculo[MAXD][MAXD];
char visitada[MAXD][MAXD];
int dist_frontera[MAXD][MAXD];  /* Lo lejos que queda la zona sin limpiar */
int dist_base[MAXD][MAXD];      /* Lo lejos que queda la base */
int cola[MAXD * MAXD];

/* La neurona */
float w[4], sesgo;              /* Lo que va aprendiendo (empieza todo a 0) */
float epsilon = 0.2f;           /* De vez en cuando prueba algo al azar */
float entrada_previa[4];        /* Lo que vio la ultima vez que decidio */
int hay_previa = 0;
float recompensa = 0;           /* Premios y castigos desde la ultima decision */

int rumbo;                      /* Hacia donde mira ahora */
int elegida = -1;               /* Hacia donde ha decidido ir (-1 = aun no) */
int volviendo = 0;              /* 1 mientras va a la base o esta cargando */

/* ======================= MAPA ======================= */

int dentro(int x, int y) { return x >= 0 && y >= 0 && x < MAXD && y < MAXD; }

int libre(int x, int y) { return dentro(x, y) && !obstaculo[x][y]; }

/* Calcula lo lejos que esta cada casilla de la base (si hacia_base es 1) o
 * de la zona sin limpiar mas cercana (si es 0). Solo cuenta caminos por
 * casillas por las que ya hemos pasado, asi sabemos que no hay obstaculos. */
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
    while (ini < fin) {   /* Se va extendiendo casilla a casilla */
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

/* Intenta ir hacia d: si no esta mirando hacia ahi primero gira, y si ya
 * mira avanza. Devuelve 0 si solo ha girado */
int ir(int d) {
    if (d != rumbo) {
        float giro = d * M_PI / 2 - rmb_state().heading;
        while (giro > M_PI)  giro -= 2 * M_PI;   /* Girar por el lado corto */
        while (giro < -M_PI) giro += 2 * M_PI;
        rmb_turn(giro);
        rumbo = d;
        return 0;
    }
    int x = rmb_state().x, y = rmb_state().y;
    rmb_forward();
    if (rmb_bumper()) {   /* Se apunta donde ha chocado */
        if (dentro(x + DX[d], y + DY[d])) obstaculo[x + DX[d]][y + DY[d]] = 1;
    } else {
        visitada[x + DX[d]][y + DY[d]] = 1;
    }
    return 1;
}

/* ======================= NEURONA ======================= */

/* Lo que ve el robot si mira hacia d */
void entradas(int d, float e[4]) {
    int nx = rmb_state().x + DX[d], ny = rmb_state().y + DY[d];
    e[0] = !libre(nx, ny);                            /* Hay un obstaculo */
    e[1] = libre(nx, ny) && visitada[nx][ny];         /* Ya ha pasado por ahi */
    e[2] = libre(nx, ny) ? 1.0f / (1 + dist_frontera[nx][ny]) : 0; /* Mas alto cuanto mas cerca de lo sucio */
    e[3] = (d != rumbo);                              /* Tiene que girar */
}

/* La nota que le pone la neurona a una direccion */
float nota(const float e[4]) {
    return w[0] * e[0] + w[1] * e[1] + w[2] * e[2] + w[3] * e[3] + sesgo;
}

/* Elige hacia donde ir. Antes de eso mira si la decision anterior le salio
 * mejor o peor de lo que esperaba y corrige un poco los pesos */
int decidir() {
    float e[4][4];
    int mejor = 0;
    for (int d = 0; d < 4; d++) {
        entradas(d, e[d]);
        if (nota(e[d]) > nota(e[mejor])) mejor = d;
    }

    if (hay_previa) {   /* Aqui es donde aprende */
        float error = recompensa + GAMMA * nota(e[mejor]) - nota(entrada_previa);
        for (int i = 0; i < 4; i++) w[i] += TASA * error * entrada_previa[i];
        sesgo += TASA * error;
    }

    int d = mejor;
    if ((float)rand() / RAND_MAX < epsilon) d = rand() % 4;  /* A veces al azar, por probar */
    if (epsilon > 0.01f) epsilon *= 0.995f;                  /* Y cada vez menos */

    for (int i = 0; i < 4; i++) entrada_previa[i] = e[d][i];
    hay_previa = 1;
    recompensa = 0;
    return d;
}

/* ======================= BATERÍA ======================= */

/* Devuelve 1 si este ciclo lo usa la bateria (volver o recargar), 0 si el robot puede seguir */
int gestionar_bateria() {
    int x = rmb_state().x, y = rmb_state().y;
    if (!volviendo && rmb_battery() > dist_base[x][y] * 1.1f + MARGEN) return 0;  /* Aun le da */

    volviendo = 1;
    hay_previa = 0;      /* Mientras vuelve no aprende, esto no lo ha decidido el */
    elegida = -1;
    if (rmb_at_base()) {
        if (rmb_battery() < 1000) {
            rmb_load();
            return 1;
        }
        volviendo = 0;   /* Cargado: vuelve a limpiar */
        return 0;
    }

    int mejor = 0;       /* Va a la casilla de al lado que este mas cerca de la base */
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
    obstaculo[base_x - DX[rumbo]][base_y - DY[rumbo]] = 1;  /* Detras de la base hay pared */
}

void comportamiento() {  /* Exactamente una acción por ciclo */
    bfs(dist_base, 1);
    if (gestionar_bateria()) return;

    if (rmb_ifr() > 0) {   /* Casilla sucia: limpiar */
        rmb_clean();
        return;
    }

    if (elegida < 0) {     /* Toca decidir hacia donde ir */
        bfs(dist_frontera, 0);
        elegida = decidir();
    }

    int x = rmb_state().x, y = rmb_state().y;
    int era_nueva = libre(x + DX[elegida], y + DY[elegida]) && !visitada[x + DX[elegida]][y + DY[elegida]];
    if (!ir(elegida)) {    /* Solo ha girado, avanza en el siguiente ciclo */
        recompensa -= 0.3f;
        return;
    }

    /* Premios y castigos */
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
