#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiUdp.h>
#include <Timezone.h>  // https://github.com/JChristensen/Timezone
#include <TimeLib.h>
#include "Persistence_Data.h"

void checkWiFi(char* ssid, char* password);
int WebServerTest(int WebErrorCount);
void timestring(char* date_str);
int GetHours();
int GetMinutes();
int GetSeconds();
void sendNTPpacket(IPAddress& address);
time_t getNtpTime();

void Initalize_NewNetwork(); // Uses Serial port to read SSID and Password as per promps to user.
void Initalize_ExistingNetwork(); // Connected to network using saved credentials and establishes NTP connection.

