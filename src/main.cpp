#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

// Definición de pines
#define LED_SEGUNDOS 2
#define LED_MODO 4
#define BTN_MODO 16
#define BTN_INCREMENTO 17

volatile int horas = 0;
volatile int minutos = 0;
volatile int segundos = 0;
volatile int modo = 0;

QueueHandle_t botonQueue;
SemaphoreHandle_t relojMutex;

typedef struct {
  uint8_t boton;
  uint32_t tiempo;
} EventoBoton;

// --- CORRECCIÓN 1: Interrupciones separadas y más seguras ---
void IRAM_ATTR ISR_BtnModo() {
  EventoBoton evento = {BTN_MODO, xTaskGetTickCountFromISR()};
  xQueueSendFromISR(botonQueue, &evento, NULL);
}

void IRAM_ATTR ISR_BtnInc() {
  EventoBoton evento = {BTN_INCREMENTO, xTaskGetTickCountFromISR()};
  xQueueSendFromISR(botonQueue, &evento, NULL);
}

// Prototipos
void TareaReloj(void *pvParameters);
void TareaLecturaBotones(void *pvParameters);
void TareaActualizacionDisplay(void *pvParameters);
void TareaControlLEDs(void *pvParameters);

void setup() {
  Serial.begin(115200);
  
  // --- CORRECCIÓN 2: Pausa para darte tiempo a abrir el Monitor Serie ---
  delay(2000); 
  Serial.println("\n==================================");
  Serial.println("  INICIANDO RELOJ RTOS ESP32");
  Serial.println("==================================");

  pinMode(LED_SEGUNDOS, OUTPUT);
  pinMode(LED_MODO, OUTPUT);
  pinMode(BTN_MODO, INPUT_PULLUP);
  pinMode(BTN_INCREMENTO, INPUT_PULLUP);

  botonQueue = xQueueCreate(10, sizeof(EventoBoton));
  relojMutex = xSemaphoreCreateMutex();

  if (botonQueue == NULL || relojMutex == NULL) {
    Serial.println("ERROR: Memoria insuficiente para FreeRTOS.");
    return;
  }

  attachInterrupt(digitalPinToInterrupt(BTN_MODO), ISR_BtnModo, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_INCREMENTO), ISR_BtnInc, FALLING);

  // --- CORRECCIÓN 3: Pila ampliada a 4096 para que no colapse el Serial.printf ---
  xTaskCreate(TareaReloj, "Reloj", 2048, NULL, 1, NULL);
  xTaskCreate(TareaLecturaBotones, "Botones", 2048, NULL, 2, NULL);
  xTaskCreate(TareaActualizacionDisplay, "Display", 4096, NULL, 1, NULL);
  xTaskCreate(TareaControlLEDs, "LEDs", 1024, NULL, 1, NULL);
  
  Serial.println("Tareas de FreeRTOS creadas. Arrancando reloj...");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}

void TareaReloj(void *pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  const TickType_t xPeriod = pdMS_TO_TICKS(1000);
  
  for (;;) {
    vTaskDelayUntil(&xLastWakeTime, xPeriod);
    
    if (xSemaphoreTake(relojMutex, portMAX_DELAY) == pdTRUE) {
      if (modo == 0) { 
        segundos++;
        if (segundos >= 60) {
          segundos = 0;
          minutos++;
          if (minutos >= 60) {
            minutos = 0;
            horas = (horas + 1) % 24;
          }
        }
      }
      xSemaphoreGive(relojMutex);
    }
  }
}

void TareaLecturaBotones(void *pvParameters) {
  EventoBoton evento;
  uint32_t ultimoTiempoBoton = 0;
  const uint32_t debounceTime = pdMS_TO_TICKS(300);
  
  for (;;) {
    if (xQueueReceive(botonQueue, &evento, portMAX_DELAY) == pdPASS) {
      if ((evento.tiempo - ultimoTiempoBoton) >= debounceTime) {
        if (xSemaphoreTake(relojMutex, portMAX_DELAY) == pdTRUE) {
          
          if (evento.boton == BTN_MODO) {
            modo = (modo + 1) % 3;
            Serial.printf("\n>>> CAMBIO DE MODO: %d <<<\n", modo);
          } 
          else if (evento.boton == BTN_INCREMENTO) {
            if (modo == 1) { 
              horas = (horas + 1) % 24;
            } 
            else if (modo == 2) { 
              minutos = (minutos + 1) % 60;
              segundos = 0; 
            }
          }
          xSemaphoreGive(relojMutex);
        }
        ultimoTiempoBoton = evento.tiempo;
      }
    }
  }
}

void TareaActualizacionDisplay(void *pvParameters) {
  int horasAnterior = -1, minutosAnterior = -1, segundosAnterior = -1, modoAnterior = -1;
  
  for (;;) {
    if (xSemaphoreTake(relojMutex, portMAX_DELAY) == pdTRUE) {
      bool cambios = (horas != horasAnterior) || (minutos != minutosAnterior) || (segundos != segundosAnterior) || (modo != modoAnterior);
      
      if (cambios) {
        Serial.printf("%02d:%02d:%02d", horas, minutos, segundos);
        
        if (modo == 0) Serial.println(" [Modo Normal]");
        else if (modo == 1) Serial.println(" [Ajuste Horas]");
        else if (modo == 2) Serial.println(" [Ajuste Minutos]");
        
        horasAnterior = horas; minutosAnterior = minutos; segundosAnterior = segundos; modoAnterior = modo;
      }
      xSemaphoreGive(relojMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void TareaControlLEDs(void *pvParameters) {
  for (;;) {
    if (xSemaphoreTake(relojMutex, portMAX_DELAY) == pdTRUE) {
      digitalWrite(LED_SEGUNDOS, (segundos % 2 == 0) ? HIGH : LOW);
      digitalWrite(LED_MODO, (modo > 0) ? HIGH : LOW);
      xSemaphoreGive(relojMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}