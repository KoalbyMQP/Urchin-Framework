//
// Created by gabri on 5/26/2025.
//
#include "GLOBAL.h"

#include <driver/gpio.h>
#include <stdint.h>
#include "esp_timer.h"
// #include <soc/gpio_num.h>
//
//
// void DoSomething() {
//     gpio_set_level((gpio_num_t)CherpPin, 1);
//     vTaskDelay(1000 / portTICK_PERIOD_MS);
//     gpio_set_level((gpio_num_t)CherpPin, 0);
//
// }

void unsignedIntToBytes(unsigned int value, unsigned char* byteArray) {
    if (byteArray == NULL) return;

    byteArray[0] = (value >> 24) & 0xFF; // Most significant byte
    byteArray[1] = (value >> 16) & 0xFF;
    byteArray[2] = (value >> 8) & 0xFF;
    byteArray[3] = value & 0xFF;         // Least significant byte
}


unsigned int BytesToUnsignedInt(const unsigned char* byteArray) {
    if (byteArray == NULL) return 0;  // Safety check

    unsigned int value = 0;
    value |= ((unsigned int)byteArray[0] << 24);
    value |= ((unsigned int)byteArray[1] << 16);
    value |= ((unsigned int)byteArray[2] << 8);
    value |= ((unsigned int)byteArray[3]);

    return value;
}

int BytesToInt(const unsigned char* byteArray) {
    if (byteArray == NULL) return 0;  // Safety check

     int value = 0;
    value |= ((int)byteArray[0] << 24);
    value |= ((int)byteArray[1] << 16);
    value |= ((int)byteArray[2] << 8);
    value |= ((int)byteArray[3]);

    return value;
}


void Chirp() {
    Pulse(CherpPin);
}

void LED() {
    Pulse(LedPin);
}

void SlapInit() {
    // registration of Wake UP pin
    rtc_gpio_init(SlapPin);

    // Set direction as Input
    rtc_gpio_set_direction(SlapPin, RTC_GPIO_MODE_INPUT_ONLY);

    //Enable Pull Down so that when connected to 3.3v ESP32 wakes up
    rtc_gpio_pulldown_en(SlapPin);

    //Disable Pull Up cus we are not using that
    rtc_gpio_pullup_dis(SlapPin);

    //Pull High to wake up 3.3V
}

// LATENCY FIX 1: Pulse used to vTaskDelay(1000) here, which blocked the
// Receiving task for 1 s on every FormatTicket. Now the pin goes high and an
// esp_timer one-shot turns it off 1 s later without blocking the caller.
static void PulseOff(void *arg) {
    gpio_set_level((gpio_num_t)(intptr_t)arg, 0);
}

void Pulse(gpio_num_t Pin) {
    static esp_timer_handle_t PulseTimers[GPIO_NUM_MAX] = {0};

    if (Pin < 0 || Pin >= GPIO_NUM_MAX) {
        return;
    }

    if (PulseTimers[Pin] == NULL) {
        const esp_timer_create_args_t args = {
            .callback = PulseOff,
            .arg = (void *)(intptr_t)Pin,
            .name = "pulse",
        };
        if (esp_timer_create(&args, &PulseTimers[Pin]) != ESP_OK) {
            return;
        }
    }

    gpio_set_level(Pin, 1);
    (void) esp_timer_stop(PulseTimers[Pin]);              // restart if already running
    (void) esp_timer_start_once(PulseTimers[Pin], 1000000); // 1 s in microseconds
}
