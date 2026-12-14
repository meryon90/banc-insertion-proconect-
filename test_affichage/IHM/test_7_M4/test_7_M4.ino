#include "Arduino.h"
#include "RPC.h"
#include <HX711.h>




void setup() {
  RPC.begin();
  Serial.begin(115200);

  RPC.bind("sensorRead", sensorRead);
}

void loop() {
  String buffer = "";
  while(RPC.available()) {
    buffer += (char)RPC.read();
  }
  if(buffer.length() > 0) {
    Serial.println(buffer);
  }
}

int sensorRead() {
  int result = digitalRead(44);
  return result;
}