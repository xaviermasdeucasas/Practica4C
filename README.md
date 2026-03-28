# Reloj Digital con ESP32 usando RTOS

## Objetivo
[cite_start]Implementar un reloj digital funcional utilizando un sistema operativo en tiempo real para gestionar de forma simultánea múltiples tareas, mecanismos de sincronización (semáforos y colas), y el manejo de hardware físico (pulsadores y LEDs)[cite: 437, 439].

## Componentes Utilizados
* Placa ESP32.
* [cite_start]2 LEDs (indicador de segundos y modo ajuste)[cite: 221, 222].
* [cite_start]2 Pulsadores (cambio de modo e incremento de tiempo)[cite: 223].

## Arquitectura del Software (FreeRTOS)
[cite_start]El sistema se divide en cuatro tareas concurrentes[cite: 443]:
1. [cite_start]**TareaReloj:** Actualiza los contadores de tiempo (horas, minutos, segundos) de forma precisa cada segundo[cite: 444, 458].
2. [cite_start]**TareaLecturaBotones:** Recibe eventos de los pulsadores físicos a través de una cola (`QueueHandle_t`) generada por interrupciones de hardware (ISR) y procesa la lógica anti-rebote[cite: 449, 471, 473].
3. [cite_start]**TareaActualizacionDisplay:** Muestra la hora formateada por el Monitor Serie solo cuando detecta cambios, optimizando el uso de la memoria[cite: 444, 473].
4. [cite_start]**TareaControlLEDs:** Refleja el estado del sistema en los actuadores físicos (parpadeo de segundos y luz fija en modo ajuste)[cite: 474, 475].

[cite_start]*Nota: Se hace uso de un Mutex (`relojMutex`) para proteger el acceso a las variables globales del tiempo y evitar condiciones de carrera entre tareas[cite: 449, 470].*