# Herramientas Roomba - Referencia Rápida

Este directorio contiene herramientas útiles para ayudarte a desarrollar, probar y validar tu código del robot limpiador.

## 📋 Índice de Herramientas

### Compilables (desde aquí)
- **[validate](#validate)** - Validar código antes de entregar
- **[myscore](#myscore)** - Calcular puntuación local

### Precompiladas (binarias)
- **[generate](#generate)** - Generar nuevos mapas
- **[viewmap](#viewmap)** - Visualizar mapas
- **[visualize](#visualize)** - Reproducir trayectorias

---

## Herramientas Compilables

### validate

**Descripción:** Validador de código que comprueba que tu `main.c` cumple con todas las reglas antes de entregar.

**Compilar (si necesitas actualizar):**
```bash
make validate
```

**Usar:**
```bash
./validate
```

**Qué verifica:**
- ✓ Existe archivo `main.c`
- ✓ Compila sin errores
- ✓ No hay archivos prohibidos
- ✓ Genera `stats.csv` correctamente
- ✓ Cumple con la API permitida

**Salida esperada:**
```
Validation PASSED - Code is ready for competition!
```

**Cuándo usar:**
- **SIEMPRE** antes de entregar
- Para detectar problemas de compilación o estructura
- Para asegurar que todo está correcto

---

### myscore

**Descripción:** Calculador de puntuación que evalúa tu robot usando el mismo sistema de la competición.

**Compilar (si necesitas actualizar):**
```bash
make myscore
```

**Usar:**
```bash
# Después de ejecutar: ./roomba maps/nombre_mapa.pgm

./myscore stats.csv
```

**Métricas que calcula:**
- 📊 Cobertura (% del mapa visitado)
- 🧹 Eficiencia de limpieza
- 🔋 Conservación de batería
- 🛤️ Calidad de movimiento (colisiones)
- 🎁 Bonificaciones especiales

**Salida esperada:**
```
=== AUTOEVALUACIÓN ROOMBA ===

--- Puntuación Final ---
Base: 45.23 puntos
Bonos: +3.00 puntos
Total: 48.23 puntos

★★★☆☆ Rendimiento ACEPTABLE
```

**Cuándo usar:**
- **Después de cada ejecución** para medir progreso
- Para identificar qué métrica mejorar
- Iterativamente durante desarrollo
- Para validar mejoras

**Consejos:**
- Ejecuta con varios mapas diferentes
- Compara puntuaciones antes/después de cambios
- Usa para identificar cuál métrica mejora más puntos

---

## Herramientas Precompiladas (Binarias)

### generate

**Descripción:** Generador de mapas de prueba aleatorios con diferentes configuraciones.

**Usar:**
```bash
./generate
```

**Genera:**
Nuevos mapas en la carpeta `maps/` con nombres como:
- `random_*.pgm` - Obstáculos dispersos aleatoriamente
- `walls_*.pgm` - Patrones de muros
- `noobs_*.pgm` - Sin obstáculos (simple)

**Configuraciones:**
Cada ejecución genera mapas con:
- Tamaños 30×30 a 50×50
- Densidades de obstáculos variadas
- Diferentes cantidades de suciedad
- Posiciones aleatorias de base

**Cuándo usar:**
- Para obtener más variedad de mapas de entrenamiento
- Para probar robustez ante diferentes escenarios
- Antes de la entrega final, para entrenar con más casos

**Nota:** No modifica mapas existentes, solo añade nuevos.

---

### viewmap

**Descripción:** Visualiza mapas en formato ASCII directamente en la terminal.

**Usar:**
```bash
./viewmap maps/nombre_mapa.pgm
```

**Salida ejemplo:**
```
Width: 20, Height: 15
###################
#     1  2  1      #
#  #####  #####   #
#  #   #  #   #   #
#B #   #  #   #   #
#  #####  #####   #
#    1  2  1      #
###################
```

**Leyenda:**
- `#` = Muro/obstáculo
- `B` = Base (posición inicial del robot)
- `0-5` = Nivel de suciedad en esa celda
- ` ` = Celda limpia y libre
- `*` = Ruta (si está disponible)

**Cuándo usar:**
- Para entender la estructura de un mapa antes de probar
- Para depuración: ver dónde está la suciedad
- Para aprender qué tipos de mapas esperar

**Consejo:** Úsalo antes de ejecutar tu robot para planificar estrategia.

---

### visualize

**Descripción:** Reproductor de trayectorias que anima el recorrido del robot paso a paso.

**Usar:**
```bash
./visualize log.csv
```

**Requisitos:**
Debe existir `log.csv` en el directorio actual (generado por `./roomba`)

**Controles interactivos:**
- **Espacio** - Pausa/continúa animación
- **S** - Siguiente frame (cuando está en pausa)
- **Q** - Salir

**Salida en pantalla:**
```
Frame: 42/1000  Battery: 850/1000  Cleaned: 15 cells
Position: (10, 8)  Heading: 1.57rad (90°)

###################
#     .  .  .      #
#  #####..#####   #
#  #   # @#   #   #
#B #   #  #   #   #
#  #####  #####   #
#    1  2  1      #
###################
Legend: @ = robot, . = visited
```

**Qué representa:**
- `@` = Posición actual del robot
- `.` = Celdas visitadas
- Números = Suciedad restante
- Símbolos resaltados = Acción actual

**Cuándo usar:**
- **Depuración:** Ver dónde se queda atrapado el robot
- **Análisis:** Visualizar si limpia correctamente
- **Optimización:** Identificar movimientos ineficientes
- **Presentación:** Mostrar cómo funciona tu algoritmo

**Consejos:**
- Pausa en puntos de interés
- Avanza frame a frame para entender decisiones
- Compara runs diferentes para validar mejoras

---

## Flujo de Trabajo Recomendado

```bash
# 1. Generar más mapas de entrenamiento (opcional)
./generate

# 2. Compilar y ejecutar tu código
make
./roomba maps/random1.pgm

# 3. Ver lo que hizo el robot
./visualize log.csv

# 4. Evaluar puntuación
./myscore stats.csv

# 5. Validar antes de entregar
./validate

# 6. Si todo OK → ¡Listo para competir!
```

---

## Compilar Todas las Herramientas

Si necesitas recompilar validate y myscore:

```bash
make
```

O una por una:
```bash
make validate
make myscore
```

---

## Troubleshooting

**P: ¿Qué pasa si un binario no funciona?**  
R: Probablemente sea por incompatibilidad de SO. Los binarios son para Linux. Recompila desde fuentes en tu sistema.

**P: ¿Puedo usar las herramientas en la competición oficial?**  
R: Sí, `validate` y `myscore` están permitidos. Pero `generate`, `viewmap` y `visualize` son para entrenar localmente.

**P: ¿Los mapas generados afectan la puntuación?**  
R: No. Solo son para entrenar. La puntuación oficial se calcula con mapas secretos del organizador.

**P: ¿Puedo modificar los archivos .c de las herramientas?**  
R: Sí, si quieres aprender o personalizarlas. Pero recuerda que `validate` debe funcionar correctamente para tu entrega.

---

## Para Más Información

Consulta:
- **[README.md](../README.md)** - Guía general del proyecto
- **[STANDALONE_GUIDE.md](../STANDALONE_GUIDE.md)** - Guía completa de participantes
- **simula.h** - Documentación de API
- **main.c** - Plantilla básica con ejemplos

---

**Última actualización:** Diciembre 2025  
**Versión:** 1.0
