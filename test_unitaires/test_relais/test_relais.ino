const int PIN_RELAIS = 43; // Broche connectée à l'entrée IN du relais

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAIS, OUTPUT);
  
  Serial.println("--- TEST DE COMMANDE RELAIS ---");
}

void loop() {
  Serial.println("Relais ACTIVÉ (Fermé)");
  // Attention : La plupart des modules relais s'activent au niveau BAS (LOW)
  digitalWrite(PIN_RELAIS, LOW); 
  delay(2000);

  // Serial.println("Relais DESACTIVÉ (Ouvert)");
  // digitalWrite(PIN_RELAIS, HIGH);
  // delay(2000);
}