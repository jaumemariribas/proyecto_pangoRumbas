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

## Comportamiento experimental: red neuronal que aprende sola (`main_red.c`)

Alternativa a `main.c` (no la sustituye). El robot elige en cada paso hacia cuál de las 4 direcciones moverse con una red neuronal pequeña (8 entradas → 12 neuronas ocultas → 1 salida) que aprende por refuerzo (**Q-learning**) mientras limpia:

- **Recompensas:** +1 casilla nueva, −0.3 casilla repetida, −2 choque, −0.15 giro.
- **Entradas de la red** (para cada dirección): obstáculo conocido, veces visitada, casillas sin explorar en línea recta, distancia a la zona sin explorar más cercana, obstáculos alrededor, si hay que girar y si es media vuelta.
- **Reflejos programados a mano:** limpiar si hay suciedad, volver a la base por el camino más corto cuando la batería no da para más y recargar.
- **Memoria entre ejecuciones:** guarda los pesos en `pesos_red.txt` y apunta su evolución en `aprendizaje.csv`. Si borras `pesos_red.txt`, vuelve a aprender desde cero.

```bash
gcc main_red.c simula.o -Wall -Wextra -lm -o roomba_red
./roomba_red maps/random3.pgm
```
