#pragma once
#include <mutex>
#include <stdint.h>
using TickType_t=uint32_t;
constexpr int pdTRUE=1;
constexpr uint32_t portMAX_DELAY=UINT32_MAX;
#define pdMS_TO_TICKS(ms) (ms)
struct StaticSemaphore_t{std::mutex mutex;};
using SemaphoreHandle_t=StaticSemaphore_t*;
