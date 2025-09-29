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
#define BUTTON_A 5
#define ADC_CHANNEL_TEMPSENSOR 4

// Configuração do LED
void setup(){
    gpio_init(led_pin_green);
    gpio_set_dir(led_pin_green, GPIO_OUT);

    gpio_init(BUTTON_A);
    gpio_set_dir(BUTTON_A, GPIO_IN);
    gpio_pull_down(BUTTON_A);

     adc_init();
     adc_select_input(ADC_CHANNEL_TEMPSENSOR);
     adc_set_temp_sensor_enabled(true);

}

void vBotaoTask(){
    int16_t accel_raw[3], gyro_raw[3], temp_raw;
    while (true) {
        bool button_a_state = gpio_get(BUTTON_A); 
        sleep_ms(50);

        mpu6050_read_raw(accel_raw, gyro_raw, &temp_raw);
        float temperature = (temp_raw / 340.0f) + 36.53f; 

        char mensagem[80];
        snprintf(mensagem, sizeof(mensagem),
            "Botão: %d\n Temperatura: %.2f\n", button_a_state, temperature
        );

        printf("Mensagem: %s\n", mensagem);

        // Envia o MQTT
        if (mqtt_comm_publish("topico/subtopico", mensagem, strlen(mensagem))) {
            printf("MQTT enviado!\n");
            gpio_put(led_pin_green, 1);
            sleep_ms(1000);
            gpio_put(led_pin_green, 0);
        }

        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }

}

int main() {
    stdio_init_all();          // Inicializa USB serial
    sleep_ms(5000);
    mpu6050_setup_i2c();       // Configura barramento I2C
    mpu6050_reset();           // Reinicia o sensoreu 
    mpu6050_set_accel_range(1);
    setup();

    connect_to_wifi("Laica-IoT", "Laica321"); // Conecta ao Wi-Fi
    printf("Wi-Fi conectado!\n");
    
    mqtt_setup("picoMarina01", "10.24.12.224", "usuario1234", "senha1234");

    xTaskCreate(vBotaoTask, "Button Task", 256, NULL, 1, NULL);
    vTaskStartScheduler();
}