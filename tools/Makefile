# Makefile Standalone - Herramientas Roomba
#
# Este Makefile compila únicamente las herramientas autocontenidas.
# Las herramientas complejas (generate, viewmap, visualize) se proporcionan
# como binarios precompilados.
#
# Uso:
#   make        - Compilar validate y myscore
#   make clean  - Limpiar binarios compilados
#   make help   - Mostrar esta ayuda

CC = gcc
CFLAGS = -Wall -Wextra -lm

# Herramientas compilables desde este directorio
VALIDATE = validate
MYSCORE = myscore

# Herramientas precompiladas (no se tocan)
PRECOMPILED = generate viewmap visualize

.PHONY: all clean help

all: $(VALIDATE) $(MYSCORE)
	@echo ""
	@echo "=== Herramientas Compiladas ==="
	@echo ""
	@echo "✓ Autocontenidas (compiladas):"
	@echo "  ./validate    - Validador de código"
	@echo "  ./myscore     - Calculadora de puntuación"
	@echo ""
	@echo "✓ Precompiladas (binarios):"
	@echo "  ./generate    - Generador de mapas"
	@echo "  ./viewmap     - Visualizador de mapas PGM"
	@echo "  ./visualize   - Visualizador de trazas"
	@echo ""

# Validador de código (autocontenida)
$(VALIDATE): validate.c
	$(CC) validate.c $(CFLAGS) -o $(VALIDATE)
	@echo "✓ Compilado: $(VALIDATE)"

# Calculadora de puntuación (autocontenida)
$(MYSCORE): myscore.c libscore.c libscore.h
	$(CC) myscore.c libscore.c $(CFLAGS) -o $(MYSCORE)
	@echo "✓ Compilado: $(MYSCORE)"

# Limpiar binarios compilados
clean:
	rm -f $(VALIDATE) $(MYSCORE) *.o
	@echo "Binarios compilados eliminados"

# Ayuda
help:
	@echo ""
	@echo "Herramientas Roomba - Standalone"
	@echo ""
	@echo "Comandos disponibles:"
	@echo "  make        - Compilar herramientas autocontenidas"
	@echo "  make clean  - Limpiar binarios compilados"
	@echo "  make help   - Mostrar esta ayuda"
	@echo ""
	@echo "Herramientas compilables:"
	@echo "  ./validate [<directorio>]  - Validar código antes de competir"
	@echo "  ./myscore [stats.csv]       - Calcular puntuación local"
	@echo ""
	@echo "Herramientas precompiladas:"
	@echo "  ./generate                  - Generar nuevos mapas de prueba"
	@echo "  ./viewmap <mapa.pgm>        - Visualizar mapa en ASCII"
	@echo "  ./visualize [log.csv]       - Reproducir animación del robot"
	@echo ""
