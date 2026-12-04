#include "AlarmTask.h"
#include <Arduino.h>

void vTaskAlarmMonitor(void *pvParameters){
    for(;;){
        if(xSemaphoreTake(xSemaphoreOverheat, portMAX_DELAY) == pdTRUE){
            notification = true;
            for (int i = 0; i < 5; i++) {
                digitalWrite(PIN_ALARM_BUZZER, HIGH);
                vTaskDelay(pdMS_TO_TICKS(100));
                digitalWrite(PIN_ALARM_BUZZER, LOW);
                vTaskDelay(pdMS_TO_TICKS(100));
            }
        }
    }
}