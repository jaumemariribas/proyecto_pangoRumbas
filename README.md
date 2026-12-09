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

- _(nombres de los 4 integrantes)_

## Declaración de uso de IA

_(Pendiente: indicar qué herramientas de IA se han usado y para qué, también en la cabecera de `main.c`.)_
