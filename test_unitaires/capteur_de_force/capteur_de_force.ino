#include "HX711.h"


//Définition des broches

const int DOUT_PIN = 34;
const int SCK_PIN = 38;

//crée la structure 
HX711 scale;


void setup() {
  Serial.begin(115200);
  while(!Serial);

  Serial.println("Démarrage du test du HX711");

  //Initialisation du HX711 (Canal A, gain de 128 par défaut)
  scale.begin(DOUT_PIN,SCK_PIN);
}

void loop() {
  //la bibilothèque vérifie si la broche DOUT passe à 0 (signe que le puce est prête)
  if(scale.is_ready()) {
    long lectureRaw = scale.read();
    Serial.print("Lecture brute (24 bits)  : ");
    Serial.println(lectureRaw);
  } 
  else {
    Serial.println("Erreur : HX711 introuvable ou non prêt");

  }
  delay(250);
}