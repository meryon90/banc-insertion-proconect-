#include <Servo.h>

const int FC = 39;
unsigned long previousMillis = 0;
const int intervalle = 50;
int angle = 90;
bool ancienneValeur = true;
bool toggle = false;
Servo myServo;



void setup() {
  pinMode(FC,INPUT);
  
  myServo.attach(33);
  Serial.begin(9600); 
}

void loop() {
  unsigned long currentMillis = millis();
  int contact = digitalRead(FC);
  Serial.println(contact);
  myServo.write(180);
  if(contact) {
    if(ancienneValeur){
      ancienneValeur = contact;
      if(currentMillis - previousMillis >=intervalle) {
        myServo.write(0);
      }
    }

  }

}
