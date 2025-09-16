// Bibliotecas
#include <stdio.h>          // Biblioteca padrão de entrada e saída
#include "pico/stdlib.h"    // Biblioteca padrão do Pico
#include "hardware/pwm.h"   // Biblioteca para controle de PWM
#include "hardware/adc.h"   // Biblioteca para controle do ADC
#include "pico/bootrom.h"   // Biblioteca para reiniciar o Pico em modo bootloader

#define SERVO_PIN 8         // Servo conectado na GPIO8
#define MIN_PULSE 500       // Pulso para ~0 graus
#define MAX_PULSE 2500      // Pulso para ~180 graus
#define JOYSTICK_PIN 27     // Joystick conectado na GPIO27 (ADC1)
#define ADC_INPUT 1         // Canal do ADC correspondente à GPIO27
#define led_pin_red 13      // LED vermelho na GPIO13
#define botaoB 6            // Botão B na GPIO6
#define BUZZER_PIN 21       // Buzzer conectado na GPIO21

// Função para mapear valores
long map(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// Manipulador de interrupção para o botão
void gpio_irq_handler(uint gpio, uint32_t events) {
    reset_usb_boot(0, 0);
}

// Função principal
int main() {
    stdio_init_all();                           // Inicializa a comunicação serial
    gpio_init(botaoB);                          // Inicializa o botão B
    gpio_set_dir(botaoB, GPIO_IN);              // Define o botão como entrada
    gpio_pull_up(botaoB);                       // Habilita o resistor de pull-up interno
    // Configura a interrupção para o botão B
    gpio_set_irq_enabled_with_callback(botaoB, GPIO_IRQ_EDGE_FALL, true, &gpio_irq_handler);

    // Inicializa o ADC para o joystick
    adc_init();
    adc_gpio_init(JOYSTICK_PIN);
    adc_select_input(ADC_INPUT);

    // Configuração do PWM para o LED vermelho
    gpio_set_function(led_pin_red, GPIO_FUNC_PWM);
    uint slice_num_led = pwm_gpio_to_slice_num(led_pin_red);
    pwm_config config_led = pwm_get_default_config();
    pwm_config_set_clkdiv(&config_led, 125.0f);
    pwm_config_set_wrap(&config_led, 19999);
    pwm_init(slice_num_led, &config_led, true);

    // Configuração do PWM para o servo
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice_num_servo = pwm_gpio_to_slice_num_servo(SERVO_PIN);
    pwm_config config_servo = pwm_get_default_config();
    pwm_config_set_clkdiv(&config_servo, 125.0f);
    pwm_config_set_wrap(&config_servo, 19999);
    pwm_init(slice_num_servo, &config_servo, true);

    // Configuração do PWM para o buzzer
    uint slice_num_buzzer = pwm_gpio_to_slice_num(BUZZER_PIN);
    pwm_config config_buzzer = pwm_get_default_config();
    pwm_config_set_clkdiv(&config_buzzer, 125.0f);
    pwm_config_set_wrap(&config_buzzer, 19999);
    pwm_init(slice_num_buzzer, &config_buzzer, true);

    // Loop principal
    while (true) {
        uint16_t joystick_value = adc_read();                                   // Lê o valor do joystick (0-4095)
        int pulse = map(joystick_value, 0, 4095, MIN_PULSE, MAX_PULSE);         // Mapeia para o intervalo do servo
        printf("Joystick Value: %d, Pulse Width: %d\n", joystick_value, pulse); // Imprime os valores lidos
        pwm_set_gpio_level(SERVO_PIN, pulse);                                   // Define o pulso do servo   
        pwm_set_gpio_level(BUZZER_PIN, pulse / 2);                              // Buzzer em metade do ciclo de trabalho do servo

        // Controle do LED vermelho baseado no valor do joystick (Quanto mais distante do centro, mais brilhante)
        if (joystick_value > 2048) {
            pwm_set_gpio_level(led_pin_red, (joystick_value - 2048) * 8);
        } else {
            pwm_set_gpio_level(led_pin_red, (2048 - joystick_value) * 8);
        }
        sleep_ms(20); 
    }
}