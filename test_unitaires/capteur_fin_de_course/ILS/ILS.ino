const int ILSPin = 46;
const int IN1 = 31;

void setup() {
  Serial.begin(9600);
  pinMode(ILSPin,INPUT);
  pinMode(IN1, OUTPUT);
  digitalWrite(IN1, LOW);

}

void loop() {
  bool finDeCourse = digitalRead(ILSPin);
  Serial.println(finDeCourse);
  

}
// se met à l'état bas çà 4mm (entre le nez du capteur et le début de l'aimant)
//idem pour la désinsertion 
//pas de rebond
//demande bien ~2,5 mA quand Ld allumé, 1 à 2 quand éteint