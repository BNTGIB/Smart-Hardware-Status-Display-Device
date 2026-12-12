#include <AppContext.h>

SystemData_t g_telemetry = {}; //mặc định gắn 0 cho tất cả thành phần

QueueHandle_t xQueueInputEvent    = NULL;

SemaphoreHandle_t xMutexData = NULL;
SemaphoreHandle_t xMutexSerial = NULL;
SemaphoreHandle_t xSemaphoreOverheat = NULL;

bool notification = false;