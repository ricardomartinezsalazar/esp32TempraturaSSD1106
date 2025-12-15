/*************************************************\
 *                                                *
 * Programa para mostrar recolectar temperatura y *
 * humedad para ser mostrado el display ssd1106   *
 * ambas caracteristicas son creadas en una class *
 *                                                *
 *                                                *
 * desarrollado por rimarsal.cl                   *
 * fecha creacion: 12-12-2025                     *
 * Modificacion  : 14-12-2025                     *
 * github:                                        *
 \************************************************/

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/i2c.h"
#include "driver/gpio.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "freertos/queue.h"

#include "DHT22.hpp"
#include "screenSSD_1106.hpp"

// Etiqueta para logging
// static const char *TAG = "SSD1106";
static const char *TAG_OLED = "OLED";
static const char *TAG_DHT = "DHT22";
static const char *TAG_MAIN = "MAIN";


static float current_temp = 0.0;
static float current_hum = 0.0;
static uint32_t measurement_count = 0;
static bool sensor_error = false;



/*
  Creacion de las instancias para manejar tanto la pantalla
  como la lectura del sensor de temperatura
*/
/* Creacion para la class de la pantalla*/
screenSSD_1106 display;
/* Creacion para la class del sensor de remperatura*/
DHT22 sensorTem;


// Dibujar la interfaz completa con los datos del DHT22
static void draw_interface()
{
    char buffer[32];

    // Limpiar pantalla
    display.clear();
    // ssd1106_clear();

    // ========== MARCO PRINCIPAL ==========
    // Esquina superior izquierda
    for (int i = 0; i < 5; i++)
    {
        display.draw_pixel(i, 0, 1);
        display.draw_pixel(0, i, 1);
    }

    // Esquina superior derecha
    for (int i = 0; i < 5; i++)
    {
        display.draw_pixel(127 - i, 0, 1);
        display.draw_pixel(127, i, 1);
    }

    // Esquina inferior izquierda
    for (int i = 0; i < 5; i++)
    {
        display.draw_pixel(i, 63, 1);
        display.draw_pixel(0, 63 - i, 1);
    }

    // Esquina inferior derecha
    for (int i = 0; i < 5; i++)
    {
        display.draw_pixel(127 - i, 63, 1);
        display.draw_pixel(127, 63 - i, 1);
    }

    // Líneas horizontales
    for (int x = 5; x < 123; x++)
    {
        display.draw_pixel(x, 0, 1);
        display.draw_pixel(x, 63, 1);
    }

    // Líneas verticales
    for (int y = 5; y < 59; y++)
    {
        display.draw_pixel(0, y, 1);
        display.draw_pixel(127, y, 1);
    }

    // ========== TÍTULO ==========
    // Dibujar "SENSOR DHT22" centrado
    const char *title = "Pantalla class 3";
    uint8_t title_x = (128 - (strlen(title) * 6)) / 2;
    display.draw_text(title_x, 5, title);

    // Línea separadora bajo el título
    for (int x = 20; x < 108; x++)
    {
        display.draw_pixel(x, 15, 1);
    }

    // ========== ICONO TEMPERATURA ==========
    // Dibujar un icono de termómetro simple
    display.draw_text(15, 25, "TEMP");

    // Cuerpo del termómetro
    for (int y = 25; y <= 40; y++)
    {
        display.draw_pixel(50, y, 1);
        display.draw_pixel(51, y, 1);
    }

    // Bulbo del termómetro
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            display.draw_pixel(49 + i, 41 + j, 1);
        }
    }

    // Mercurio (proporcional a la temperatura)
    int mercury_height = (int)((current_temp / 50.0) * 15);
    if (mercury_height > 15)
        mercury_height = 15;
    if (mercury_height < 0)
        mercury_height = 0;

    for (int y = 40; y > 40 - mercury_height; y--)
    {
        display.draw_pixel(50, y, 1);
        display.draw_pixel(51, y, 1);
    }

    // ========== VALOR TEMPERATURA ==========
    if (!sensor_error)
    {
        snprintf(buffer, sizeof(buffer), "%.1f C", current_temp);
        display.draw_text(60, 25, buffer);

        // Indicador de tendencia (si sube o baja)
        if (current_temp > 25.0)
        {
            display.draw_text(100, 25, "↑"); // Flecha arriba (caliente)
        }
        else if (current_temp < 20.0)
        {
            display.draw_text(100, 25, "↓"); // Flecha abajo (frío)
        }
        else
        {
            display.draw_text(100, 25, "~"); // Estable
        }
    }
    else
    {
        display.draw_text(60, 25, "ERROR");
    }

    // ========== ICONO HUMEDAD ==========
    display.draw_text(15, 40, "HUM");

    // Dibujar icono de gota de agua
    // Parte superior de la gota
    display.draw_pixel(50, 40, 1);
    display.draw_pixel(51, 40, 1);
    display.draw_pixel(49, 41, 1);
    display.draw_pixel(52, 41, 1);

    // Cuerpo de la gota
    for (int y = 42; y <= 45; y++)
    {
        for (int x = 48; x <= 53; x++)
        {
            if (abs(x - 50) <= (y - 41))
            {
                display.draw_pixel(x, y, 1);
            }
        }
    }

    // Punta de la gota
    display.draw_pixel(50, 46, 1);
    display.draw_pixel(50, 47, 1);

    // ========== VALOR HUMEDAD ==========
    if (!sensor_error)
    {
        snprintf(buffer, sizeof(buffer), "%.1f %%", current_hum);
        display.draw_text(60, 40, buffer);

        // Indicador de nivel de humedad
        if (current_hum > 70.0)
        {
            display.draw_text(100, 40, "H"); // Alto
        }
        else if (current_hum < 30.0)
        {
            display.draw_text(100, 40, "L"); // Bajo
        }
        else
        {
            display.draw_text(100, 40, "N"); // Normal
        }
    }
    else
    {
        display.draw_text(60, 40, "ERROR");
    }

    // ========== INFORMACIÓN ADICIONAL ==========
    // Línea separadora
    for (int x = 10; x < 118; x++)
    {
        display.draw_pixel(x, 50, 1);
    }

    // Contador de mediciones
    snprintf(buffer, sizeof(buffer), "Med: %lu", measurement_count);
    display.draw_text(10, 55, buffer);

    // Estado del sensor
    if (!sensor_error)
    {
        display.draw_text(80, 55, "OK");
    }
    else
    {
        display.draw_text(80, 55, "ERROR");
    }

    // Actualizar pantalla
    display.update();
}

// ==================== FUNCIONES DHT22 ====================

// Leer datos del sensor DHT22
static bool read_dht22(void)
{
    float temperature, humidity;

    ESP_LOGI(TAG_DHT, "Leyendo sensor DHT22...");

    // Leer datos del sensor
    esp_err_t result = sensorTem.readDHT();
    humidity = sensorTem.getHumidity();
    temperature = sensorTem.getTemperature();

    if (result == ESP_OK)
    {
        // Convertir a valores flotantes
        current_temp = temperature;
        current_hum = humidity;

        // Validar rangos (DHT22: Temp: -40~80°C, Hum: 0~100%)
        if (current_temp < -40.0 || current_temp > 80.0 ||
            current_hum < 0.0 || current_hum > 100.0)
        {
            ESP_LOGW(TAG_DHT, "Valores fuera de rango: Temp=%.1f, Hum=%.1f",
                     current_temp, current_hum);
            sensor_error = true;
            return false;
        }

        ESP_LOGI(TAG_DHT, "Lectura OK: Temp=%.1f°C, Hum=%.1f%%",
                 current_temp, current_hum);

        measurement_count++;
        sensor_error = false;
        return true;
    }
    else
    {
        ESP_LOGE(TAG_DHT, "Error leyendo sensor: %s", esp_err_to_name(result));

        // Intentar determinar el tipo de error
        switch (result)
        {
        case ESP_ERR_INVALID_ARG:
            ESP_LOGE(TAG_DHT, "Error: Argumentos inválidos");
            break;
        case ESP_ERR_TIMEOUT:
            ESP_LOGE(TAG_DHT, "Error: Timeout del sensor");
            break;
        case ESP_ERR_INVALID_CRC:
            ESP_LOGE(TAG_DHT, "Error: CRC inválido");
            break;
        default:
            ESP_LOGE(TAG_DHT, "Error desconocido");
        }

        sensor_error = true;
        return false;
    }
}

// Tarea para leer el sensor periódicamente
static void dht22_task(void *pvParameters)
{
    
    ESP_LOGI(TAG_DHT, "Tarea DHT22 iniciada");


    while (1)
    {
        // Leer sensor
        bool success = read_dht22();
        
        if (!success){
            printf("error leyendo interfaz");
        }
        // Dibujar interfaz con los nuevos datos
        draw_interface();

        // Esperar antes de la siguiente lectura (2 segundos para DHT22)
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

//=================================================

// Tarea principal
extern "C" void app_main(void)
{
    ESP_LOGI(TAG_OLED, "Iniciando aplicación SSD1106 con ESP-IDF");

    printf("Iniciando aplicación SSD1106 con ESP-IDF");

    esp_err_t ret;

    // Inicializar pantalla
    ESP_LOGE(TAG_OLED, "inicializando pantalla");
    ret = display.init();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_OLED, "Error inicializando pantalla");
        printf("Error inicializando pantalla");
        return;
    }

    // Mostrar mensaje inicial
    display.draw_string(20, 0, "PLATFORMIO");
    display.draw_string(30, 10, "ESP-IDF");
    display.draw_string(20, 20, "SSD1106 OLED");
    display.draw_string(40, 30, "128X64");

    // Actualizar pantalla
    ret = display.update();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_OLED, "Error update");
        printf("Error update");
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(2000));

    xTaskCreate(dht22_task, "dht22_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG_MAIN, "Sistema iniciado correctamente");

    // La tarea principal no hace nada más
    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}