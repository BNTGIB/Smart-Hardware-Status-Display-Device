#pragma once
 
#include <WiFi.h>
#include <WiFiMulti.h>
#include <WiFiUdp.h>
#include <ESPmDNS.h>

namespace NetConfig {
    constexpr uint16_t UDP_PORT    = 4210;
    constexpr char     MDNS_HOST[] = "smartmonitor";
}

extern WiFiMulti wifiMulti;
extern WiFiUDP udp;

void vPCTaskReciver(void *parameter);

void History_AddData(History_t &h, uint8_t newdata);
uint8_t History_At(History_t &h, uint8_t index);
void History_Clear(History_t &h);

