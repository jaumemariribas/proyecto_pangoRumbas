/**
 * @file main.c
 * @brief Proyecto Roomba - Entrega 1: limpiar en un entorno sin obstáculos
 * @author Hector Llorca Bertomeu
 * @author Adrian Fernandez Perez
 * @author Daniel Nuñez Ferrando
 * @author Jaume Mari Ribas
 * @date 9/12/2026
 *
 * USO DE IA:
 * Se ha usado un asistente de IA (Claude) como apoyo para entender partes del proyecto
 * y como apoyo para compilar el proyecto en macOS y para revisar el código. La estrategia
 * y la lógica del robot son del grupo.
 */

#include "simula.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int base_x, base_y;
int fase = 0;
int dir = 0;

void inicializar() {
    rmb_awake(&base_x, &base_y);
    fase = 0;
    dir = 0;
}

void comportamiento() {
    float objetivo;
    float dif;

    if (rmb_ifr() > 0) {
        rmb_clean();
        return;
    }

    if (fase == 5) {
        fase = 0;
    }

    if (fase == 0) {
        objetivo = M_PI;
    } else if (fase == 1) {
        objetivo = M_PI / 2;
    } else if (fase == 3) {
        objetivo = -M_PI / 2;
    } else if (dir == 0) {
        objetivo = 0;
    } else {
        objetivo = M_PI;
    }

    dif = objetivo - rmb_state().heading;
    while (dif > M_PI) {
        dif = dif - 2 * M_PI;
    }
    while (dif < -M_PI) {
        dif = dif + 2 * M_PI;
    }

    if (fabs(dif) > 0.1) {
        rmb_turn(dif);
        return;
    }

    rmb_forward();

    if (rmb_bumper()) {
        if (fase == 0) {
            fase = 1;
        } else if (fase == 1) {
            fase = 2;
        } else if (fase == 2) {
            fase = 3;
        } else if (fase == 3) {
            if (dir == 0) {
                dir = 1;
            } else {
                dir = 0;
            }
            fase = 4;
        } else if (fase == 4) {
            fase = 5;
        }
    } else if (fase == 3) {
        if (dir == 0) {
            dir = 1;
        } else {
            dir = 0;
        }
        fase = 2;
    }
}

void finalizar() {
    visualize();
}

int main(int argc, char *argv[]) {
    if (argc > 1) {
        load_map(argv[1]);
    }

    configure(inicializar, comportamiento, finalizar, 2000);
    run();

    return 0;
}
