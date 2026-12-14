
#include <RPC.h>

void setup() {
  RPC.bind("addFunction", addFunction);
  pinMode(LEDB, OUTPUT);
  pinMode(LEDG, OUTPUT);

  if (RPC.cpu_id() == CM7_CPUID) {
    blink(LEDB, 10); //blink blue LED (M7 core)
  } else {
    blink(LEDG, 10); //blink green LED (M4 core)
  }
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

//server side, for example M7
int addFunction(int a, int b){ 
  return a + b;
}

