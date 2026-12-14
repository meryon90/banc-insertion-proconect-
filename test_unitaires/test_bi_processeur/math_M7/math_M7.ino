/*
GIGA R1 WiFi - Core identify sketch.

This simple sketch blinks an LED on boot.
You will need to upload it to both the M7 and M4 core.

It checks whether current CPU is M7 or M4, and blinks either 
the blue LED or the green LED, 10 times. 

As the M4 is booted when invoking RPC.begin() on the M7,
the M4 sketch will run as soon as the blink() function
finishes on the M7. 
*/

#include <RPC.h>

int x = 10;
int y = 9;

int resultat;
void setup() {
  Serial.begin(115200);
  pinMode(LEDB, OUTPUT);
  pinMode(LEDG, OUTPUT);

  if (RPC.cpu_id() == CM7_CPUID) {
    blink(LEDB, 10); //blink blue LED (M7 core)
  } else {
    blink(LEDG, 10); //blink green LED (M4 core)
  }
  delay(5000);
  Serial.print(resultat);
  resultat =  RPC.call("addFunction", x, y).as<int>();
}

void loop() {
}

void blink(int led, int delaySeconds) {
  for (int i; i < 10; i++) {
    digitalWrite(led, LOW);
    delay(delaySeconds);
    digitalWrite(led, HIGH);
    delay(delaySeconds);
  }
  RPC.begin();
}
