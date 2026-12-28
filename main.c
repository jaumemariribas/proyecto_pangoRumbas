/**
 * @file main.c
 * @brief Proyecto Roomba - Entrega final: barrido con mapa de muros, rodeo y gestión de batería
 * @author Hector Llorca Bertomeu
 * @author Adrian Fernandez Perez
 * @author Daniel Nuñez Ferrando
 * @author Jaume Mari Ribas
 * @date 23/12/2026
 *
 * USO DE IA:
 * Se ha usado asistencia de IA (Claude y Gemini Antigravity) como apoyo para identificar fallos en cadenas logicas complejas 
 * y para sugerir mejoras en la estrucutura del codigo con promts guiados muy especificos en base a una primera idea humana de codigo.
 *  Se ha revisado y adaptado manualmente cada sugerencia para garantizar que las aportaciones de la IA sean coherentes. 
 **/

#include "simula.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MARGEN_SEGURIDAD  40
#define TAM_MAPA          50

typedef struct {
    int x;
    int y;
} Punto;

int mapa[TAM_MAPA][TAM_MAPA];
Punto base;
Punto lp = {0, 0};
float lp_heading = 0;

int fase = 0;
float giro = -M_PI / 2;

int volviendo = 0;
int volviendo_limpiar = 0;
int bordeando = 0;
int dist_choque = 0;
int girar_hacia_pared = 0;

int rodeando = 0;
Punto rodeo_ini = {0, 0};
Punto rodeo_dir = {0, 0};
float rodeo_heading = 0;
int rodeo_girar_pared = 0;
int rodeo_pasos = 0;

void inicializar_mapa() { /*Inicializa la matriz 50x50 del mapa fijando los bordes como muros exteriores (1)*/
    for (int y = 0; y < TAM_MAPA; y++) {
        for (int x = 0; x < TAM_MAPA; x++) {
            mapa[y][x] = (x == 0 || x == TAM_MAPA - 1 || y == 0 || y == TAM_MAPA - 1);
        }
    }
}

void registrar_muro() { /*Escribe (1) en la casilla siguiente a la posicion actual (muro)*/
    int nx = rmb_state().x + lround(cos(rmb_state().heading));
    int ny = rmb_state().y + lround(sin(rmb_state().heading));
    mapa[ny][nx] = 1;
}

int hay_muro_en(float angulo) { /* Comprueba si hay muro en la direccion dada */
    int nx = rmb_state().x + lround(cos(angulo));
    int ny = rmb_state().y + lround(sin(angulo));
    return mapa[ny][nx];
}

float normalizar_angulo(float angulo) { /* Se asegura de que el angulo este entre -π y π */
    while (angulo > M_PI)  { angulo -= 2 * M_PI; }
    while (angulo < -M_PI) { angulo += 2 * M_PI; }
    return angulo;
}

int orientar_hacia(float objetivo) { /* Gira hacia objetivo y devuelve 1 si ya ha girado, 0 si ya estaba alineado */
    float dif = normalizar_angulo(objetivo - rmb_state().heading);
    if (fabsf(dif) > 0.1f) {
        rmb_turn(dif);
        return 1;
    }
    return 0;
}

int distancia_a(Punto dest) { /* Calcula la distancia Manhatan a un punto */
    return abs(dest.x - rmb_state().x) + abs(dest.y - rmb_state().y);
}

int en_borde(int x, int y, int dir_x, int dir_y) { /*distingue un obstaculo dentro del mapa de los bordes del mismo*/
    return (dir_x > 0 && x >= 48) || (dir_x < 0 && x <= 1) ||
           (dir_y > 0 && y >= 48) || (dir_y < 0 && y <= 1);
}

void bordear_pared(int *girar_pared) { /* gira y avanza una casilla cuando hay muro, si no hay muro vuelve a la direccion previa  */
    if (rmb_bumper() || hay_muro_en(rmb_state().heading)) {
        rmb_turn(M_PI / 2);
        *girar_pared = 0;
    } else if (*girar_pared && !hay_muro_en(rmb_state().heading - M_PI / 2)) {
        rmb_turn(-M_PI / 2);
        *girar_pared = 0;
    } else {
        rmb_forward();
        if (rmb_bumper()) {
            registrar_muro();
        } else {
            *girar_pared = 1;
        }
    }
}

void ir_a(Punto dest) { /* Avanza hacia dest en horizontal/vertical; si hay obstáculo, bordea hasta acercarse */
    int dx = dest.x - rmb_state().x;
    int dy = dest.y - rmb_state().y;
    int dist = abs(dx) + abs(dy);

    if (bordeando && dist < dist_choque) {
        bordeando = 0;
        girar_hacia_pared = 0;
    }

    if (bordeando) {
        bordear_pared(&girar_hacia_pared);
        return;
    }

    float objetivo;
    if (abs(dx) >= abs(dy)) {
        if (dx > 0) {
            objetivo = 0;      /* Este */
        } else {
            objetivo = M_PI;   /* Oeste */
        }
    } else {
        if (dy > 0) {
            objetivo = M_PI / 2;   /* Norte */
        } else {
            objetivo = -M_PI / 2;  /* Sur */
        }
    }
    
    if (orientar_hacia(objetivo)) {
        return;
    }

    if (hay_muro_en(rmb_state().heading)) {
        bordeando = 1;
        dist_choque = dist;
        girar_hacia_pared = 0;
        rmb_turn(M_PI / 2);
        return;
    }

    rmb_forward();
    if (rmb_bumper()) {
        registrar_muro();
        bordeando = 1;
        dist_choque = dist;
        girar_hacia_pared = 0;
    }
}

int gestionar_bateria() {
    if (!volviendo) {
        if (rmb_state().battery > distancia_a(base) + MARGEN_SEGURIDAD) {
            return 0;
        }
        if (!volviendo_limpiar) {
            lp.x = rmb_state().x;
            lp.y = rmb_state().y;
            lp_heading = rmb_state().heading;
        }
        volviendo = 1;
        volviendo_limpiar = 0;
        bordeando = 0;
        girar_hacia_pared = 0;
    }

    if (rmb_at_base()) {
        if (rmb_state().battery < 1000) {
            rmb_load();
            return 1;
        }
        volviendo = 0;
        volviendo_limpiar = 1;
        bordeando = 0;
        girar_hacia_pared = 0;
        return 0;
    }

    ir_a(base);
    return 1;
}

int gestionar_vuelta() {
    if (!volviendo_limpiar) {
        return 0;
    }

    if (rmb_state().x == lp.x && rmb_state().y == lp.y) {
        if (orientar_hacia(lp_heading)) {
            return 1;
        }
        volviendo_limpiar = 0;
        bordeando = 0;
        girar_hacia_pared = 0;
        return 0;
    }

    ir_a(lp);
    return 1;
}

void rodear() {
    int x = rmb_state().x;
    int y = rmb_state().y;
    int paso_ok = (rodeo_dir.x != 0 && y == rodeo_ini.y && (x - rodeo_ini.x) * rodeo_dir.x > 0) ||
                  (rodeo_dir.y != 0 && x == rodeo_ini.x && (y - rodeo_ini.y) * rodeo_dir.y > 0);
    int llego_borde = en_borde(x, y, rodeo_dir.x, rodeo_dir.y);

    if (paso_ok || (llego_borde && rodeo_pasos > 2) || rodeo_pasos > 150) {
        if (orientar_hacia(rodeo_heading)) {
            return;
        }
        if (!paso_ok) {
            fase = 4;
        }
        rodeando = 0;
        rodeo_girar_pared = 0;
        rodeo_pasos = 0;
        return;
    }

    rodeo_pasos++;
    bordear_pared(&rodeo_girar_pared);
}

int gestionar_rodeo() {
    if (!rodeando) {
        int x = rmb_state().x;
        int y = rmb_state().y;
        int dir_x = lround(cos(rmb_state().heading));
        int dir_y = lround(sin(rmb_state().heading));

        if (rmb_bumper() && !en_borde(x, y, dir_x, dir_y)) {
            registrar_muro();
            rodeando = 1;
            rodeo_ini.x = x;
            rodeo_ini.y = y;
            rodeo_dir.x = dir_x;
            rodeo_dir.y = dir_y;
            rodeo_heading = rmb_state().heading;
            rodeo_girar_pared = 0;
            rodeo_pasos = 0;
            return 1;
        }
        return 0;
    }

    rodear();
    return 1;
}

/* ======================= SIMULACIÓN ======================= */

void init() {
    rmb_awake(&base.x, &base.y);
    inicializar_mapa();
    fase = 0;
    giro = -M_PI / 2;
    volviendo = 0;
    volviendo_limpiar = 0;
    bordeando = 0;
    dist_choque = 0;
    girar_hacia_pared = 0;
    rodeando = 0;
    rodeo_ini.x = 0;
    rodeo_ini.y = 0;
    rodeo_dir.x = 0;
    rodeo_dir.y = 0;
    rodeo_heading = 0;
    rodeo_girar_pared = 0;
    rodeo_pasos = 0;
    lp.x = 0;
    lp.y = 0;
    lp_heading = 0;
}

void comportamiento() {
    if (gestionar_bateria()) {
        return;
    }
    if (gestionar_vuelta()) {
        return;
    }
    if (rmb_ifr() > 0) {
        rmb_clean();
        return;
    }

    switch (fase) {
    case 0:
        rmb_turn(-M_PI / 2);
        fase = 1;
        break;

    case 1:
        rmb_forward();
        if (rmb_bumper()) fase = 2;
        break;

    case 2:
        rmb_turn(M_PI);
        fase = 3;
        break;

    case 3:
        if (!rodeando) {
            rmb_forward();
        }
        if (gestionar_rodeo()) {
            return;
        } else if (rmb_bumper()) {
            fase = 4;
        }
        break;

    case 4:
        rmb_turn(giro);
        fase = 5;
        break;

    case 5:
        rmb_forward();
        fase = rmb_bumper() ? 7 : 6;
        break;

    case 6:
        rmb_turn(giro);
        giro = -giro;
        fase = 3;
        break;

    default:
        rmb_turn(M_PI);
        break;
    }
}

void end() {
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
