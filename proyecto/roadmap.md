# Roadmap · Página web del monitoreo de calidad del agua

**Actualizado:** 2026-11-30 · Complementa el roadmap de hardware de `TC1004B_proyecto_calidad_agua.md`.

### Fase 0 · Evaluación ✅
- [x] Revisar spec e instrucciones de la actividad.

### Fase 1 · Definición ✅
- [x] Plataforma de datos: ThingSpeak (Ubidots se mantiene).
- [x] 4 pantallas y regla del semáforo.
- [x] Umbrales de pH, turbidez y conductividad.

### Fase 2 · Maqueta y lógica ✅
- [x] HTML/CSS/JS con paleta azul y navegación por botones.
- [x] Modo demo con escenarios.
- [x] Semáforo con pruebas, gráficas, alertas, ajustes.
- [x] Docker para localhost.

### Fase 2.5 · Base de datos propia ✅
- [x] MariaDB + API Node en Docker (reemplaza Ubidots).
- [x] Fuente "MariaDB" en la página (localhost).
- [x] Firmware con envío a ThingSpeak y a la API.

### Fase 2.6 · Fedora + MariaDB local ✅
- [x] Compose para Fedora usando la MariaDB del equipo.
- [x] Scripts de preparación y prueba.
- [x] Guía FEDORA.md (terminal, DBeaver, ESP32).

### Fase 2.7 · Base v2 y ESP32 virtual ✅ (el simulador se retiró el 2026-11-24)
- [x] Migraciones, permisos mínimos, dispositivos, calibraciones, respaldos.
- [x] Modelo físico de sensores y ADC con pruebas.
- [x] Simulador de terminal y laboratorio oculto.
- [x] Banco de preguntas para el encargado del ESP32.

### Fase 3 · Conexión real ⏳ (equipo)
- [x] Retirar el ESP32 virtual (migración 004).
- [ ] Correr guias/FEDORA.md Paso 10 en la laptop para borrar los datos simulados.
- [x] Encontrar por qué el ESP32 real no llegaba (faltaba `X-API-Key`).
- [ ] Subir `esp32/calidad_agua/calidad_agua.ino` y ver `API -> 201` en el monitor serie.
- [ ] Recibir respuestas del banco de preguntas.
- [ ] En Fedora: seguir FEDORA.md Pasos 1 a 11.
- [ ] En Windows (compañeros): seguir WINDOWS.md y reportar cualquier error de los scripts .ps1 (no se pudieron ejecutar en el entorno de desarrollo).
- [ ] Decidir camino A (ESP32 → ThingSpeak + API) o B (ESP32 → ThingSpeak + puente).
- [x] Elegir la red de la demo: Tec-IoT.
- [ ] Compilar `esp32/prueba_red/prueba_red.ino` y correrlo en Tec-IoT.
- [x] Comprar e instalar el TSW-10 y conectar el PH-4502C (firmware v1.3.0).
- [x] Un solo dispositivo `esp32-1`; ThingSpeak y API sin duplicados (migración 006).
- [x] Quitar la distancia de la base (el HC-SR04T solo se imprime en el monitor serie).
- [x] Semáforo de 4 parámetros con temperatura; sin modo demo.
- [ ] Seguir `PUESTA_EN_MARCHA.md`: canal nuevo privado, `base-nueva.sh`, puente y ESP32 con la Write Key nueva.
- [ ] Confirmar con el profesor el rango de temperatura (hoy 10 a 30 °C, propuesta del equipo).
- [ ] Actualizar el laboratorio a los sensores reales (TSW-10, Keyestudio TDS V1).
- [ ] Crear `.env` y levantar `docker compose` (Guía, Pasos 1 y 2).
- [ ] Crear canal ThingSpeak con field1 a field4 (Paso 3).
- [x] Firmware con API y ThingSpeak: `esp32/calidad_agua/calidad_agua.ino`.
- [ ] Verificar datos en ThingSpeak y MariaDB, conectar la página (Pasos 5 y 6).
- [ ] Probar con muestras reales (Paso 7).

### Fase 4 · Publicación ⏳
- [x] Subir el código al repo `IoT-interface-design-`.
- [ ] Activar GitHub Pages desde `/docs` (Paso 8).
- [ ] Poner Channel ID en `docs/js/config.js` para que arranque conectada.

### Fase 5 · Entregable de la actividad ⏳
- [ ] Wireframes de las 4 pantallas (pueden salir de capturas de la página).
- [ ] Presentación: resumen, interfaz, hardware, software y conectividad (va en `presentacion/`).
- [ ] PDF/PPT con nombres del equipo y nombre del proyecto.

### Fase 6 · Entrega final ⏳
- [x] Booklet en el formato del NodeMCU Booklet (`booklet/`).
- [x] Manuales y referencias de sensores (`hardware/manuales/`).
- [x] Repo organizado: `guias/`, `docker/`, `hardware/`, `presentacion/`, README nuevo; GitHub Pages sin cambios.
- [x] Nombres del equipo en el README y el booklet.
- [x] Firmware del equipo v1.7.1 en el repo (LCD, detección de agua, turbidez en GPIO 34, DS18B20 en GPIO 21).
- [x] Archivos de la PCB en `hardware/pcb/` (KiCad, vista y mapa de conectores; página en el booklet).
- [x] Definir el montaje real: protoboard (la PCB queda como siguiente versión).
- [ ] Valores de R6, R7, R8 de la PCB (por definir).
- [ ] Medir `TURB_CLARA_MV` y ajustar `DISTANCIA_MAX_AGUA_CM`.
- [ ] Integrar el firmware con pH calibrado (Marco lo manda) para que el semáforo deje de estar gris.
- [x] Presentación final en `presentacion/` (pptx y pdf).
- [ ] Video (lo hace el equipo).
