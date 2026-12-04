#pragma once

#define configUSE_PREEMPTION                1
#define configNUMBER_OF_CORES               2
#define configUSE_CORE_AFFINITY             1
#define configRUN_MULTIPLE_PRIORITIES       1
#define configTICK_CORES                    1
#define configTICK_RATE_HZ                  1000
#define configMAX_PRIORITIES                8
#define configMINIMAL_STACK_SIZE            256
#define configMAX_TASK_NAME_LEN             16
#define configUSE_16_BIT_TICKS              0
#define configUSE_MUTEXES                   1
#define configUSE_IDLE_HOOK                 0
#define configUSE_PASSIVE_IDLE_HOOK         0
#define configUSE_TICK_HOOK                 0
#define configSUPPORT_DYNAMIC_ALLOCATION    1
#define configTOTAL_HEAP_SIZE               (128 * 1024)

#define INCLUDE_vTaskDelay                  1
#define INCLUDE_vTaskDelete                 1
#define configUSE_TIMERS                    1
#define configTIMER_TASK_PRIORITY           (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH            10
#define configTIMER_TASK_STACK_DEPTH        configMINIMAL_STACK_SIZE
#define INCLUDE_xTimerPendFunctionCall      1
#define configUSE_TRACE_FACILITY            1