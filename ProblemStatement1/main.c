#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include <stdint.h>

uint8_t G_DataID = 0;
int32_t G_DataValue = 0;

typedef struct {
    uint8_t dataID;
    int32_t DataValue;
} Data_t;

TaskHandle_t TaskHandle_1;
TaskHandle_t TaskHandle_2;
QueueHandle_t Queue1;

void ExampleTask1(void *pV);
void ExampleTask2(void *pV);

int main(void)
{
    Queue1 = xQueueCreate(5, sizeof(Data_t));
    if (Queue1 == NULL) {
        printf("Queue creation failed!\n");
        while (1);
    }

    xTaskCreate(ExampleTask1, "Task1", configMINIMAL_STACK_SIZE + 100, NULL, 2, &TaskHandle_1);
    xTaskCreate(ExampleTask2, "Task2", configMINIMAL_STACK_SIZE + 100, NULL, 1, &TaskHandle_2);

    vTaskStartScheduler();

    for (;;);
}

void ExampleTask1(void *pV)
{
    Data_t SendData;

    for (;;) {
        SendData.dataID = G_DataID;
        SendData.DataValue = G_DataValue;

        if (xQueueSend(Queue1, &SendData, portMAX_DELAY) == pdPASS) {
            printf("Task1 Sent -> dataID: %d, DataValue: %ld\n", SendData.dataID, SendData.DataValue);
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void ExampleTask2(void *pV)
{
    Data_t ReceivedData;
    UBaseType_t originalPriority = uxTaskPriorityGet(NULL);
    UBaseType_t increasedPriority = originalPriority + 2;
    BaseType_t priorityIncreased = pdFALSE;

    for (;;) {
        if (xQueueReceive(Queue1, &ReceivedData, portMAX_DELAY) == pdPASS) {
            printf("Task2 Received -> dataID: %d, DataValue: %ld\n", ReceivedData.dataID, ReceivedData.DataValue);

            if (ReceivedData.dataID == 0) {
                printf("Deleting Task2 (dataID == 0)\n");
                vTaskDelete(NULL);
            }

            if (ReceivedData.dataID == 1) {
                switch (ReceivedData.DataValue) {
                    case 0:
                        if (!priorityIncreased) {
                            vTaskPrioritySet(NULL, increasedPriority);
                            printf("Priority increased to %lu\n", (unsigned long)increasedPriority);
                            priorityIncreased = pdTRUE;
                        }
                        break;
                    case 1:
                        if (priorityIncreased) {
                            vTaskPrioritySet(NULL, originalPriority);
                            printf("Priority reset to %lu\n", (unsigned long)originalPriority);
                            priorityIncreased = pdFALSE;
                        }
                        break;
                    case 2:
                        printf("Deleting Task2 (DataValue == 2)\n");
                        vTaskDelete(NULL);
                        break;
                    default:
                        printf("No matching DataValue action\n");
                        break;
                }
            }
        }
    }
}

void vApplicationIdleHook(void) {}
