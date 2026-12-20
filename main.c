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

int base_x, base_y;
int fase = 0;
int dir = 0;

void izquierdaDerecha() { // Solo una acción por ciclo

    static int fase = 0;
    static float giro = -M_PI / 2;

    if (rmb_ifr() > 0) {                          // Casilla sucia: limpiar
        rmb_clean();
        return;
    }

    if (rmb_at_base() && rmb_battery() < 1000) {  // En la base: cargar
        rmb_load();
        return;
    }

    switch (fase) {

    case 0:                     // Girar para ponerse paralelo al muro de la base
        rmb_turn(-M_PI / 2);
        fase = 1;
        break;

    case 1:                     // Ir hasta la esquina
        rmb_forward();
        if (rmb_bumper()) fase = 2;
        break;

    case 2:                     // Media vuelta para empezar a barrer
        rmb_turn(M_PI);
        fase = 3;
        break;

    case 3:                     // Avanzar recto hasta la pared
        rmb_forward();
        if (rmb_bumper()) fase = 4;
        break;

    case 4:                     // Girar hacia la siguiente fila
        rmb_turn(giro);
        fase = 5;
        break;

    case 5:                     // Subir una casilla
        rmb_forward();
        if (rmb_bumper()) fase = 7;   // No puede subir más: terminado
        else              fase = 6;
        break;

    case 6:                     // Girar hacia el otro lado
        rmb_turn(giro);
        giro = -giro;
        fase = 3;
        break;

    default:                    // Fin: territorio barrido
        break;
    }
}
void init() {
    rmb_awake(&base_x, &base_y);
    fase = 0;
    dir = 0;
}

void rodearYRecargar() { //Solo una accion por ciclo

    if (rmb_ifr() > 0) { //Si la casilla esta sucia, limpia
        rmb_clean();
        return;
    }

    if((base_x==rmb_state().x && base_y==rmb_state().y) && rmb_battery()<1000) {
        int returnLoad = rmb_load();
        return;
    }
 
    if (rmb_bumper()) {
        rmb_turn(-M_PI / 2);  // Girar 90 grados a la izquierda
    } else {

        rmb_forward(); //Si no hay obstaculos, avanza
    }

    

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