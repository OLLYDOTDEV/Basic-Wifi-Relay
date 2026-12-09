#include "Networking.h"
#include "HardwareSerial.h"
#include "Persistence_Data.h"

// New Zealand Daylight Saving Time rules
TimeChangeRule nzDst = { "NZDT", Last, Sun, Sep, 2, 780 };  // Daylight time = UTC + 13 hours
TimeChangeRule nzStd = { "NZST", First, Sun, Apr, 3, 720 };  // Standard time = UTC + 12 hours
Timezone TZ_NZ(nzDst, nzStd);

// Wifi UDP variables
NetworkUDP Udp;
const uint16_t UDP_LOCAL_PORT = 8888;  // NetworkUDP has no localPort(), so keep the port here
const int NTP_PACKET_SIZE = 48;        // NTP time is in the first 48 bytes of message
byte packetBuffer[NTP_PACKET_SIZE];    // Buffer to hold incoming and outgoing packets


void Initalize_NewNetwork() {

  Serial.println("Wifi credentials missing - Initalizing setup");

  char WIFI_SSID[100] {};
  char WIFI_Password[100] {};

  GetInput("Input WIFI SSID:", WIFI_SSID);
  SaveValue_Char("WIFI_SSID", WIFI_SSID, sizeof(WIFI_SSID));

  GetInput("Input WIFI Password:", WIFI_Password);
  SaveValue_Char("WIFI_Password", WIFI_Password, sizeof(WIFI_Password));
}


void Initalize_ExistingNetwork() {

  char WIFI_SSID[100] {};
  char WIFI_Password[100] {};

  if (LoadValue_Char("WIFI_SSID", WIFI_SSID, sizeof(WIFI_SSID)) == false || LoadValue_Char("WIFI_Password", WIFI_Password, sizeof(WIFI_Password)) == false) {
    // If the network credentials are missing, set up and then reload the values into the current function.
    Initalize_NewNetwork();
    LoadValue_Char("WIFI_SSID", WIFI_SSID, sizeof(WIFI_SSID));
    LoadValue_Char("WIFI_Password", WIFI_Password, sizeof(WIFI_Password));
  }

  Serial.println("Initializing Wifi connection");
  WiFi.persistent(false);
  WiFi.setHostname("Wifi-Relay");  // ESP32: must be set before begin(); no spaces allowed
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_Password);  // Connect to WiFi
  WiFi.setSleep(false);
  int Connection_loop = 0;
  while (WiFi.status() != WL_CONNECTED && Connection_loop <= 10) {
    Connection_loop++;
    Serial.println(Connection_loop);
    Serial.println(".");
    delay(1000);
    Serial.println();
    
  }

  wifi_power_t p = WiFi.getTxPower();
  Serial.print("TX power: ");
  Serial.print((int)p / 4.0);   // enum value is in units of 0.25 dBm
  Serial.println(" dBm");

  Serial.println("WiFi connected");
  Serial.print("Signal strength: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
  Serial.print("ESP32 IP Address:     ");
  Serial.println(WiFi.localIP());  // Print the IP address to Serial Monitor
  Serial.println("WiFi status: " + String(WiFi.status()) + "\n");
  // WiFi.printDiag(Serial); // Debug connection issues

  Serial.println("Starting UDP");
  Udp.begin(UDP_LOCAL_PORT);
  Serial.print("Local port: ");
  Serial.println(UDP_LOCAL_PORT);
  Serial.println("Waiting for sync");
  setSyncProvider(getNtpTime);
  Serial.println(timeStatus() == timeSet ? "Synced\n" : "NTP sync failed, will retry\n");
  setSyncInterval(21600);
}

void checkWiFi() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Reconnecting to WiFi...");
    WiFi.disconnect();
    WiFi.begin();

    unsigned long startAttemptTime = millis();

    while (WiFi.status() != WL_CONNECTED) {
      if (millis() - startAttemptTime >= 60000) {  // 60 seconds timeout
        Serial.println("\nFailed to reconnect to WiFi within 60 seconds.");
        return;  // Exit the function
      }
      delay(500);
      Serial.print(".");
    }

  Serial.println("\nReconnected to WiFi");
  wifi_power_t p = WiFi.getTxPower();
  Serial.print("TX power: ");
  Serial.print((int)p / 4.0);   // enum value is in units of 0.25 dBm
  Serial.println(" dBm");
  }

}

int WebServerTest(int WebErrorCount) {
  Serial.println("Testing webserver status");

  WiFiClient client;  // Create a WiFiClient object
  HTTPClient http;
  String serverAddress = "http://" + WiFi.localIP().toString() + "/";

  http.begin(client, serverAddress);  // Use the new method with WiFiClient
  int httpCode = http.GET();
  http.end();

  if (httpCode != HTTP_CODE_OK) {
    Serial.println("Webserver Status: ERROR");
    Serial.print("Unexpected HTTP code: ");
    Serial.println(httpCode);
    WebErrorCount = WebErrorCount + 1;
    // // server.stop();
    // // server.begin();
    // delay(100);  // Give the server some time to start
    // Serial.println("Webserver restarted");
  } else {
    Serial.println("Webserver Status: OK");
  }
  return WebErrorCount;
}




void timestring(char* date_str) {
  time_t utc = now();
  time_t local = TZ_NZ.toLocal(utc);
  sprintf(date_str, "%04d-%02d-%02d %02d:%02d", year(local), month(local), day(local), hour(local), minute(local));
}

int GetHours() {
  time_t utc = now();
  time_t local = TZ_NZ.toLocal(utc);
  return hour(local);
}

int GetMinutes() {
  time_t utc = now();
  time_t local = TZ_NZ.toLocal(utc);
  return minute(local);
}

int GetSeconds() {
  time_t utc = now();
  time_t local = TZ_NZ.toLocal(utc);
  return second(local);
}

// send an NTP request to the time server at the given address
void sendNTPpacket(IPAddress& address) {
  // set all bytes in the buffer to 0
  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  // Initialize values needed to form NTP request
  packetBuffer[0] = 0b11100011;  // LI, Version, Mode
  packetBuffer[1] = 0;           // Stratum, or type of clock
  packetBuffer[2] = 6;           // Polling Interval
  packetBuffer[3] = 0xEC;        // Peer Clock Precision
  // 8 bytes of zero for Root Delay & Root Dispersion
  packetBuffer[12] = 49;
  packetBuffer[13] = 0x4E;
  packetBuffer[14] = 49;
  packetBuffer[15] = 52;
  // all NTP fields have been given values, now send the request
  Udp.beginPacket(address, 123);  // NTP requests are to port 123
  Udp.write(packetBuffer, NTP_PACKET_SIZE);
  Udp.endPacket();
}

// Functions below required for NTP time server sync
time_t getNtpTime() {
  static const char ntpServerName[] = "nz.pool.ntp.org";
  IPAddress ntpServerIP;

  for (int attempt = 1; attempt <= 3; attempt++) {
    while (Udp.parsePacket() > 0) { }  // discard stale packets
    Serial.println("Transmit NTP Request");

    if (WiFi.hostByName(ntpServerName, ntpServerIP) != 1) {
      Serial.println("NTP DNS lookup failed");
      continue;
    }
    sendNTPpacket(ntpServerIP);

    uint32_t beginWait = millis();
    while (millis() - beginWait < 1500) {
      int size = Udp.parsePacket();
      if (size >= NTP_PACKET_SIZE) {
        Udp.read(packetBuffer, NTP_PACKET_SIZE);
        unsigned long secsSince1900 = (unsigned long)packetBuffer[40] << 24
                                    | (unsigned long)packetBuffer[41] << 16
                                    | (unsigned long)packetBuffer[42] << 8
                                    | (unsigned long)packetBuffer[43];
        Serial.println("Receive NTP Response");
        setSyncInterval(21600);          // success: normal 6 hour interval
        return secsSince1900 - 2208988800UL;
      }
      delay(10);
    }
  }
  Serial.println("No NTP Response :-(");
  setSyncInterval(60);                   // failure: retry in a minute
  return 0;
}