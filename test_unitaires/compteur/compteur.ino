const int btnPin = 47;
int compteur = 0;
unsigned long previousMillis;
bool btnValeur;
bool ancienneValeur;
bool isPressed;



void setup() {
  Serial.begin(9600);
  pinMode(btnPin, INPUT);
  previousMillis = 0;
  ancienneValeur = 0;
  btnValeur = 0;
  isPressed = 0;

}

void loop() {
  unsigned long currentMillis = millis();
  btnValeur = digitalRead(btnPin);
  Serial.println(compteur);

  if(btnValeur && !ancienneValeur) {
    isPressed = 1;
  }
 
  if(!btnValeur && ancienneValeur) {
    //Serial.println("relaché");
    if(currentMillis - previousMillis >= 50) {
      if(isPressed) {
        compteur ++;
        isPressed = false;
      }
      
    }previousMillis = currentMillis;
  }
   ancienneValeur = btnValeur;
}
