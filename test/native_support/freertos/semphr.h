#pragma once
#include "FreeRTOS.h"
inline SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t*s){return s;}
inline int xSemaphoreTake(SemaphoreHandle_t s,TickType_t){s->mutex.lock();return pdTRUE;}
inline int xSemaphoreGive(SemaphoreHandle_t s){s->mutex.unlock();return pdTRUE;}
