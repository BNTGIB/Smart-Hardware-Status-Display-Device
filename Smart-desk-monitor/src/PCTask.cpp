#include "PCTask.h"
#include "AppContext.h"
#include "config.h"
#include "secrets.h"

WiFiMulti wifiMulti;
WiFiUDP   udp;

// History Function
void History_AddData(History_t &h, uint8_t newdata){
    h.data[h.head_index] = newdata;
    h.head_index = (h.head_index + 1) % History_buffer_LEN;
    h.data_count += h.data_count < History_buffer_LEN;
    
}
uint8_t History_At(History_t &h, uint8_t index){
    uint8_t start_index = h.data_count < History_buffer_LEN ? 0 : h.head_index;
    return h.data[(start_index + index) % History_buffer_LEN];
}
void History_Clear(History_t &h){ h = {}; }


void vPCTaskReciver(void *parameter){
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    wifiMulti.addAP(WIFI_SSID_1, WIFI_PASS_1);
    wifiMulti.addAP(WIFI_SSID_2, WIFI_PASS_2);

    bool udp_Started = false;
    char packet_buff[32];
    uint8_t timeout = 50;

    for(;;){
        if(wifiMulti.run() == WL_CONNECTED){
            if(udp_Started == false){
                udp.begin(NetConfig::UDP_PORT);
                MDNS.begin(NetConfig::MDNS_HOST);
                udp_Started = true;

                if (xSemaphoreTake(xMutexSerial, pdMS_TO_TICKS(20)) == pdTRUE) {
                    Serial.printf("[WIFI] Da ket noi! IP: %s | Host: %s.local:%d\n",
                                  WiFi.localIP().toString().c_str(),
                                  NetConfig::MDNS_HOST,
                                  NetConfig::UDP_PORT);
                    xSemaphoreGive(xMutexSerial);
                }
                //Thêm thông báo "Đã kết nối thành công"

            }

            int packet_size = udp.parsePacket();
            if(packet_size > 0){
                timeout = 50;
                int len = udp.read(packet_buff, sizeof(packet_buff) - 1);
                if(len>0){
                    packet_buff[len] = '\0'; // Kết thúc chuỗi chuẩn C

                    uint8_t rx_cpu = 0, rx_ram = 0, rx_gpu = 0;
                    float rx_gpu_temp = 0.0;

                    if(sscanf(packet_buff, "%hhu,%hhu,%hhu,%f", &rx_cpu, &rx_ram, &rx_gpu, &rx_gpu_temp) == 4){
                        if(xSemaphoreTake(xMutexData, pdMS_TO_TICKS(20)) == pdTRUE){
                            g_telemetry.cpu_usage = rx_cpu;
                            g_telemetry.ram_usage = rx_ram;
                            g_telemetry.gpu_usage = rx_gpu;
                            g_telemetry.gpu_temp = rx_gpu_temp;
                            g_telemetry.uptime_sec = millis()/1000;
                            g_telemetry.wifi_connected = true;

                            if(g_telemetry.gpu_usage >= GPU_TEMP_ALARM_THRESHOLD){
                                if(!g_telemetry.alarm_overheat){
                                    g_telemetry.alarm_overheat = true;
                                    xSemaphoreGive(xSemaphoreOverheat);
                                }
                            }
                            else{
                                g_telemetry.alarm_overheat = false;
                            }

                            History_AddData(g_telemetry.cpu_usage_history, rx_cpu);
                            History_AddData(g_telemetry.gpu_usage_history, rx_gpu);
                            
                            xSemaphoreGive(xMutexData);
                        }
                        if (xSemaphoreTake(xMutexSerial, pdMS_TO_TICKS(20)) == pdTRUE) {
                        Serial.printf("[WIFI] Da nhan goi tin! CPU: %hhu | RAM: %hhu| GPU:%hhu\n", rx_cpu, rx_ram, rx_gpu);
                        xSemaphoreGive(xMutexSerial);
                        }
                    }
                }
            }
            else {
                if (timeout > 0) {
                    timeout--;
                }
                if (timeout == 0) {
                    if (xSemaphoreTake(xMutexData, pdMS_TO_TICKS(20)) == pdTRUE) {
                        g_telemetry.wifi_connected = false;
                        xSemaphoreGive(xMutexData);
                    }
                }
            }
        }
        else{
            udp_Started = false;
            if(xSemaphoreTake(xMutexData, pdMS_TO_TICKS(20))==pdTRUE && timeout == 0){
                g_telemetry.wifi_connected = false;
                xSemaphoreGive(xMutexData);
            }
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        vTaskDelay(pdMS_TO_TICKS(PC_PERIOD_MS));
    }
}