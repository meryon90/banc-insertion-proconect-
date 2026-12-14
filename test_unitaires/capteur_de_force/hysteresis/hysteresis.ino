#include "HX711.h"

const int DOUT_PIN = 34;
const int SCK_PIN = 38;
int32_t offset1;
int32_t offsetRef;
int32_t poids;
float scaleSetting;

HX711 scale;

void setup() {
  Serial.begin(115200);
  while(!Serial);
  Serial.print("\n");
  Serial.println("\n\nDémarrage du test du HX711");
  //Initialisation 
  scale.begin(DOUT_PIN,SCK_PIN);  
  
  while(!scale.wait_ready_retry(3,0)) {
    //réessaye de voir si la scale est ready
    Serial.println("En attente d'initialisation de la balance...");
  }
  Serial.print("Scale intialisée");
  scale.set_rate_80SPS();   
  Serial.print("Le rate est de : ");
  Serial.println(scale.get_rate());
  
  Serial.print("Le gain est de : ");
  Serial.println(scale.get_gain());

  int i = 0;
  scale.tare(100);
  offsetRef = scale.get_offset();
}

void loop() {
  
  scale.tare(1);
  offset1 = scale.get_offset();
  //Serial.print(offset1);
  double ecartRelatif = (double(abs(offset1 - offsetRef))/offsetRef)*100;
  //Serial.print("  ");
  Serial.println(ecartRelatif);
  
  
  /*Serial.print(",");

  scale.tare(50);
  offset2 = scale.get_offset();
  Serial.print(offset2);
  Serial.print(",");

  scale.tare(100);
  offset3 = scale.get_offset();
  Serial.println(offset3);
  */
}
