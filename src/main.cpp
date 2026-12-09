#include "Globals.h"
#include <Arduino.h>
#include <cstdlib>
#include "HardwareSerial.h"
#include "UI.h"
#include "Networking.h"
#include "Hardware_Control.h"



void setup() {

Initalize_Hardware(G_Relay_Pin);

  // ClearState();  // Keep commented unless required [will clear set NVM keys]
  Initalize_ExistingNetwork();

  // LoadValue("Schedule",G_Timer_Schedule,sizeof(G_Timer_Schedule));
  LoadValue_Int("Mode",G_CurrentMode); // check functions supports int's
  LoadValue_Bool("Schedule",G_Timer_Schedule,sizeof(G_Timer_Schedule));


  Initialize_UI();  // Start the webserver and asign update function

}

int seconds = 0;
int WebErrorCount = 0;

void loop() {
  
  WebserverSubroutine();

  // Check the webserver is still working and also helps to save CPU cycles
  // if (G_TimeMinutes == 40) {

  // }





  if (millis() - seconds >= 1000 ) {
    seconds = millis();
    Serial.println("Timestamp: ");
    Serial.println(seconds);
    Serial.println();
  }

timestring(G_DateString);

G_TimeHours = GetHours();
G_TimeMinutes = GetMinutes();
G_TimeSeconds = GetSeconds();


// checkWiFi(); // 

// Relay control



    switch (G_CurrentMode) {
      case 1:
        Mode_1();
        break;
      case 2:
        Mode_2();
       break;
      case 3:
        Mode_3();
        break;
      case 4:
        Mode_4();
        break;
    }





// TimedRestart(); Only enable if MCU softlocks.

yield();

}

