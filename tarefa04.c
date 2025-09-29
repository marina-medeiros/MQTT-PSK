#include <stdio.h>
#include <string.h> 
#include <stdlib.h>
#include "FreeRTOS.h"
#include "task.h"
#include <math.h>
#include "queue.h"
#include <time.h>
#include "pico/stdlib.h"
#include "include/mpu6050_i2c.h"
#include "include/wifi_conn.h"      // Funções personalizadas de conexão WiFi
#include "include/mqtt_comm.h"      // Funções personalizadas para MQTT
#include "pico/cyw43_arch.h"
#include "lwip/apps/sntp.h"
#include "lwip/dns.h"
 #include "hardware/adc.h"

const uint led_pin_green = 11;
const uint led_pin_red = 13;
#define BUTTON_A 5
#define ADC_CHANNEL_TEMPSENSOR 4

// Configuração do LED
void setup(){
    gpio_init(led_pin_green);
    gpio_set_dir(led_pin_green, GPIO_OUT);
    gpio_init(led_pin_red);
    gpio_set_dir(led_pin_red, GPIO_OUT);

    gpio_init(BUTTON_A);
    gpio_set_dir(BUTTON_A, GPIO_IN);
    gpio_pull_down(BUTTON_A);

     adc_init();
     adc_select_input(ADC_CHANNEL_TEMPSENSOR);
     adc_set_temp_sensor_enabled(true);
}

void vTemperatureTask(){
    while (true){
        adc_set_temp_sensor_enabled(true);
        adc_select_input(4);
        // converte o valor para abranger 12 bits no máximo
        const float conversionFactor = 3.3f / (1 << 12);
        float adc = (float)adc_read() * conversionFactor;
        float tempC = 27.0f - (adc - 0.706f) / 0.001721f; // Calculo para a temperatura aproximada mostrado no datasheet do RP2040
        printf("Temperatura: %0.2f\n", tempC);
        
        char mensagem[80];
        snprintf(mensagem, sizeof(mensagem),
            "Temperatura: %.2f\n", tempC
        );
        
        if (mqtt_comm_publish("topico/subtopico", mensagem, strlen(mensagem))) {
            printf("MQTT enviado!\n");
            gpio_put(led_pin_red, 1);
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            gpio_put(led_pin_red, 0);
        }
        vTaskDelay(12000 / portTICK_PERIOD_MS); // 30 segundos
    }
}

void vButtonTask(){
    while (true) {
        bool button_a_state = gpio_get(BUTTON_A); 
        vTaskDelay(50 / portTICK_PERIOD_MS);

        char mensagem[80];
        snprintf(mensagem, sizeof(mensagem),
            "Botão: %d\n", button_a_state
        );

        printf("Mensagem: %s\n", mensagem);

        // Envia o MQTT
        if (mqtt_comm_publish("topico/subtopico", mensagem, strlen(mensagem))) {
            printf("MQTT enviado!\n");
            gpio_put(led_pin_green, 1);
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            gpio_put(led_pin_green, 0);
        }

        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }

}

int main() {
    stdio_init_all();          // Inicializa USB serial
    sleep_ms(5000);
    setup();

    connect_to_wifi("Laica-IoT", "Laica321"); // Conecta ao Wi-Fi
    printf("Wi-Fi conectado!\n");
    
    mqtt_setup("picoMarina01", "10.24.12.224", "usuario1234", "senha1234");

    xTaskCreate(vButtonTask, "Button Task", 256, NULL, 1, NULL);
    xTaskCreate(vTemperatureTask, "Temperature Task", 256, NULL, 1, NULL);
    vTaskStartScheduler();
}