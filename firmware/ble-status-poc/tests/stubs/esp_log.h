#pragma once
#include <cassert>
void mock_log(const char*, const char*, ...);
#define ESP_ERROR_CHECK(expr) assert((expr) == 0)
#define ESP_LOGI(tag, ...) mock_log(tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) mock_log(tag, __VA_ARGS__)
