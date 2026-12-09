#pragma once

#include <Arduino.h>
#include "Networking.h"

void Initalize_Hardware(int RelayPin);
void PinMode_Function(int pin, bool state);
void TimedRestart();
void HeartBeat(int HeartBeat,char* date_strd);
void GetInput(const char* InputMsg,char* Array); 