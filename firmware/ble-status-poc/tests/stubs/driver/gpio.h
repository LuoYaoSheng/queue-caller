#pragma once
#include <cstdint>
using gpio_num_t = int;
enum gpio_mode_t { GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_INPUT_OUTPUT_OD };
enum { GPIO_PULLUP_DISABLE, GPIO_PULLUP_ENABLE };
enum { GPIO_PULLDOWN_DISABLE, GPIO_PULLDOWN_ENABLE };
struct gpio_config_t {
    uint64_t pin_bit_mask = 0;
    gpio_mode_t mode = GPIO_MODE_INPUT;
    int pull_up_en = GPIO_PULLUP_DISABLE;
    int pull_down_en = GPIO_PULLDOWN_DISABLE;
};
int gpio_config(const gpio_config_t*);
int gpio_set_level(gpio_num_t, int);
int gpio_get_level(gpio_num_t);
