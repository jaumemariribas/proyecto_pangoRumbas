# proyecto_pangoRumbas

Proyecto final de **Introducción a la Programación (IPR)**, GIIR · ETSINF · UPV, curso 2026-27. 

Robot limpiador (Roomba) que recorre una estancia con obstáculos limpiando la suciedad que encuentra, programado en C sobre el simulador de la asignatura.

## Estructura

- `main.c` — nuestro código del robot (el único archivo que se edita)
- `simula.h`, `simula.o` — API y biblioteca del simulador (no modificar)
- `maps/` — mapas de prueba
- `tools/` — herramientas (`validate`, `myscore`, `visualize`...)
- `docs/` — enunciado del proyecto
- `README_simulador.md`, `STANDALONE_GUIDE.md`, `manual_usuario.pdf` — documentación del simulador

## Compilar y ejecutar

`simula.o` está compilado para **Linux x86-64**, así que hay que compilar en Linux.

```bash
make
./roomba maps/noobs.pgm
./tools/myscore stats.csv
```

## Entregas

| Entrega | Fecha | Objetivo |
|---|---|---|
| 1 | 9/12/2026 | Limpiar en un entorno sin obstáculos |
| 2 | 16/12/2026 | Limpiar con obstáculos y recargar la batería |
| 3 | 23/12/2026 | Optimizar los movimientos |

## Grupo

- Hector Llorca Bertomeu
- Adrian Fernandez Perez
- Daniel Núñez Ferrando
- Jaume Mari Ribas

## Comportamiento: una neurona que aprende sola

`main.c` ya no hace un barrido fijo (esa versión está en el historial de git, en la rama `main`). En cada paso el robot elige hacia cuál de las 4 direcciones moverse. Para cada dirección, una neurona calcula una nota:

```
nota = w0·obstáculo + w1·visitada + w2·cercanía_a_lo_sin_explorar + w3·hay_que_girar + sesgo
```

y va hacia la dirección con mejor nota. Los pesos empiezan a 0 y los aprende sola por refuerzo (**Q-learning**):

- **Recompensas:** +1 casilla nueva, −0.3 casilla repetida, −0.3 girar, −2 chocar.
- **Reflejos programados a mano:** limpiar si hay suciedad y volver a la base a recargar cuando la batería justo da para volver.
- Al terminar imprime los pesos aprendidos (por ejemplo, `obstaculo` sale negativo: ha aprendido que chocar es malo).
