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

#define margen_seguridad  40   /* Colchón para no quedarse a 0 */

int base_x, base_y;
int fase = 0;              /* Fase del barrido */
float giro = -M_PI / 2;    /* Sentido del próximo giro al cambiar de fila */
int volviendo = 0;       /* 1 mientras va a la base o está recargando */
int volviendo_limpiar = 0; /* 1 mientras vuelve al punto donde dejó de limpiar */
int rodeando = 0;
int pasos_esquiva = 0;     /* Pasos que quedan para rodear un obstáculo */
int pasos_rodeo = 0;
int lpx = 0;
int lpy = 0;
float lp_heading = 0;      /* Orientación que tenía antes de ir a cargar */
/* ======================= BATERÍA ======================= */

/* Lleva un ángulo al rango [-π, π] para girar por el lado más corto */
float normalizar_angulo(float angulo) {
    while (angulo > M_PI)  { angulo -= 2 * M_PI; }
    while (angulo < -M_PI) { angulo += 2 * M_PI; }
    return angulo;
}


/* Avanza hacia la base en horizontal/vertical; si choca, rodea unos pasos */
void volver_a_base() {
    if (pasos_esquiva > 0) {

        if (rmb_bumper()) {
            rmb_turn(M_PI / 2);
        } else { 
            rmb_forward(); 
            pasos_esquiva--; 
        }
        return;
    }
       
    int dx = base_x - rmb_state().x;
    int dy = base_y - rmb_state().y;

    float objetivo;

    if (abs(dx) >= abs(dy)) {      /* Más lejos en horizontal */
        if (dx > 0) {
            objetivo = 0;          /* Este (derecha) */
        } else {
            objetivo = M_PI;       /* Oeste (izquierda) */
        }
    } else {                       /* Más lejos en vertical */
        if (dy > 0) {
            objetivo = M_PI / 2;   /* Sur (abajo: la y crece hacia abajo) */
        } else {
            objetivo = -M_PI / 2;  /* Norte (arriba) */
        }
    }    
    
    
    float dif = normalizar_angulo(objetivo - rmb_state().heading);
    if (fabsf(dif) > 0.1f) {
        rmb_turn(dif);
        return;
    }

    rmb_forward();
    if (rmb_bumper()) {
        pasos_esquiva = 2;
    }
}
void volver_lp() {

if (pasos_esquiva > 0) {

        if (rmb_bumper()) {
            rmb_turn(M_PI / 2);
        } else { 
            rmb_forward(); 
            pasos_esquiva--; 
        }
        return;
    }
    int dx = lpx - rmb_state().x;
    int dy = lpy - rmb_state().y;

    float objetivo;

    if (abs(dx) >= abs(dy)) {      /* Más lejos en horizontal */
        if (dx > 0) {
            objetivo = 0;          /* Este (derecha) */
        } else {
            objetivo = M_PI;       /* Oeste (izquierda) */
        }
    } else {                       /* Más lejos en vertical */
        if (dy > 0) {
            objetivo = M_PI / 2;   /* Sur (abajo: la y crece hacia abajo) */
        } else {
            objetivo = -M_PI / 2;  /* Norte (arriba) */
        }
    }    
    
    
    float dif = normalizar_angulo(objetivo - rmb_state().heading);
    if (fabsf(dif) > 0.1f) {
        rmb_turn(dif);
        return;
    }

    rmb_forward();
    if (rmb_bumper()) {
        pasos_esquiva = 2;
    }

}
/* Devuelve 1 si este ciclo lo usa la batería (volver o recargar), 0 si el robot puede limpiar */
int gestionar_bateria() {

    if (!volviendo) { // Mira si ya toca volver
        int dist = abs(rmb_state().x - base_x) + abs(rmb_state().y - base_y);
        if (rmb_state().battery > dist + margen_seguridad) {
            return 0;
        }
        if (!volviendo_limpiar) {
            lpx = rmb_state().x;
            lpy = rmb_state().y;
            lp_heading = rmb_state().heading;
        }
        volviendo = 1;
        volviendo_limpiar = 0;
        pasos_esquiva = 0;
    }

    if (rmb_at_base()) {

        if (rmb_state().battery < 1000) {
            rmb_load();
            return 1;
        }

        volviendo = 0;          /* Cargado: vuelve al punto donde lo dejó */
        volviendo_limpiar = 1;
        pasos_esquiva = 0;
        return 0;
    }

    volver_a_base();
    return 1;
}

int gestionar_vuelta() {
    if (!volviendo_limpiar) {
        return 0;
    }

    if (rmb_state().x == lpx && rmb_state().y == lpy) {
        float dif = normalizar_angulo(lp_heading - rmb_state().heading);
        if (fabsf(dif) > 0.1f) {
            rmb_turn(dif);
            return 1;
        }
        volviendo_limpiar = 0;  /* En posición y orientado: retoma el barrido */
        return 0;
    }

    volver_lp();
    return 1;
}
void rodear() {
    if (pasos_rodeo > 0) {
        if(pasos_rodeo == 7 || pasos_rodeo == 5 || pasos_rodeo == 4 || pasos_rodeo == 2) {
            rmb_forward();
            pasos_rodeo--;
            return;
        }

        if(pasos_rodeo == 8 || pasos_rodeo == 1) {
            rmb_turn(-M_PI / 2);
            pasos_rodeo--;
            return;
        }

        if(pasos_rodeo == 6 || pasos_rodeo == 3) {
            rmb_turn(M_PI / 2);
            pasos_rodeo--;
            return;
        }
    }
    rodeando = 0;
    return;

}

int gestionar_rodeo() {
    
    if(!rodeando) {
        if((rmb_state().x>1 && rmb_state().x<47) && rmb_bumper()) {
            rodeando = 1;
            pasos_rodeo = 8;
        } else {
            return 0;
        }
    }
    rodear();
    return 1;
}

/* ======================= SIMULACIÓN ======================= */

void init() {
    rmb_awake(&base_x, &base_y);
    fase = 0;
    giro = -M_PI / 2;
    volviendo = 0;
    volviendo_limpiar = 0;
    rodeando = 0;
    pasos_rodeo = 0;
    pasos_esquiva = 0;
    lpx = 0;
    lpy = 0;
    lp_heading = 0;
}

void comportamiento() {  /* Exactamente una acción por ciclo */

    if (gestionar_bateria()){
        return;
    }   /* Volver a la base o recargar */
    if (gestionar_vuelta()){
        return;
    }
    if (rmb_ifr() > 0) {               /* Casilla sucia: limpiar */
        rmb_clean();
        return;
    }

    switch (fase) {
    case 0:   /* Girar para ponerse paralelo al muro de la base */
        rmb_turn(-M_PI / 2);
        fase = 1;
        break;

    case 1:   /* Ir hasta la esquina */
        rmb_forward();
        if (rmb_bumper()) fase = 2;
        break;

    case 2:   /* Media vuelta para empezar a barrer */
        rmb_turn(M_PI);
        fase = 3;
        break;

    case 3:   /* Avanzar recto hasta la pared */
        
        if(!rodeando) {
            rmb_forward();
        }
        

        if (gestionar_rodeo()) {
            return;
        } else {
        if (rmb_bumper()) fase = 4;
        }
        break;

    case 4:   /* Girar hacia la siguiente fila */
        rmb_turn(giro);
        fase = 5;
        break;

    case 5:   /* Bajar/subir una casilla */
        rmb_forward();
        fase = rmb_bumper() ? 7 : 6;   /* Si no puede, ha terminado */
        break;

    case 6:   /* Girar hacia el otro lado */
        rmb_turn(giro);
        giro = -giro;
        fase = 3;
        break;

    default:  /* Terminado: "esperar" sin gastar batería (evita que se cuelgue) */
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

    configure(init, comportamiento, end, 10000);
    run();
    return 0;
}