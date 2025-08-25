
#pragma once
// POSIX/desktop RTOS shim for build & demo.
// Replace with FreeRTOS wrappers on MCU.

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void* TaskHandle_t;
typedef void* QueueHandle_t;
typedef void* MutexHandle_t;

typedef void (*TaskFunction_t)(void*);

QueueHandle_t xQueueCreate(size_t length, size_t item_size);
bool xQueueSend(QueueHandle_t q, const void* item, uint32_t timeout_ms);
bool xQueueReceive(QueueHandle_t q, void* out, uint32_t timeout_ms);

MutexHandle_t xMutexCreate(void);
void xMutexLock(MutexHandle_t m);
void xMutexUnlock(MutexHandle_t m);

bool xTaskCreate(TaskFunction_t fn, const char* name, uint32_t stack, void* arg, uint32_t prio, TaskHandle_t* out);
void vTaskDelay(uint32_t ms);

uint32_t xTaskGetTickCount(void);

#ifdef __cplusplus
}
#endif
