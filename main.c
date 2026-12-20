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
 * y como apoyo para compilar el proyecto en macOS, para revisar el código y para
 * redactar los comentarios. La estrategia y la lógica del robot son del grupo.
 */

#include "simula.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "main.h"

int base_x, base_y;
int fase = 0;
int dir = 0;



void init() {
    rmb_awake(&base_x, &base_y);
    fase = 0;
    dir = 0;
}




void comportamiento(){
    izquierdaDerecha();
}


void end() {
    visualize();
}

int main(int argc, char *argv[]) {

    if (argc > 1) {
        load_map(argv[1]);
    }

    configure(init, comportamiento, end, 2000);

    run();

    return 0;
}