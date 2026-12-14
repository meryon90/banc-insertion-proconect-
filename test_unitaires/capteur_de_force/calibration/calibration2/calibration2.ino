#include "HX711.h"
#include "Arduino_H7_Video.h" // gère l'affichage vidéo
#include "ArduinoGraphics.h"  //gère les fonctions pour afficher du texte ou autre

//Arduino_H7_Video display(800, 480, GigadisplayShield);

Arduino_H7_Video display(800,480, GigaDisplayShield);
const int DOUT_PIN = 34;

const int SCK_PIN = 38;
int32_t offset;
float scaleSetting;
long graphique[1000];
long previousMillis;
int i = 0;
float grammes;

double  picInsertion;
double picDesinsertion;
double seuilInsertion;
double seuilDesinsertion;
double ancienPoids;

// Couleurs en RGB565
#define COLOR_BG        0x10A2  // Gris très foncé / Bleu nuit
#define COLOR_HEADER_BG 0x2A73  // Bleu de structure
#define COLOR_GRID      0x7BE0  // Gris clair pour les lignes
#define COLOR_TEXT      0xFFFF  // Blanc
#define COLOR_VALUE     0x07E0  // Vert pour les valeurs dynamiques
#define COLOR_ALERT     0xF800  // Rouge pour état actif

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

  
  Serial.println("On va tarer la scale");
  Serial.println("Retirer tout poids de la scale");
  
  while(Serial.available()) {
    Serial.read();
  }
  Serial.println("et presser entrer");
  while(Serial.available() == 0);
  Serial.println("Déterminons l'offset de tare");
  
  scale.tare(100);
  offset = scale.get_offset();
  Serial.print("Offset : ");
  Serial.println(offset);
  //On applique l'offset 
  scale.set_offset(offset);

  Serial.println("Placez un poids");
  while(Serial.available()) {
    Serial.read();
  }
  Serial.println("Entrez un poids en grammes et pressez entrer");
  uint32_t poids = 0;
  while (Serial.peek() != '\n')
  {
    if (Serial.available())
    {
      char ch = Serial.read();
      if (isdigit(ch))
      {
        poids *= 10;
        poids = poids + (ch - '0');
      }
    }
  }
  Serial.print("poids : ");
  Serial.print(poids);
  Serial.println(" g");
  // On applique la calibration
  scale.calibrate_scale(poids, 100);
  scaleSetting = scale.get_scale();

  Serial.print("Scale : ");
  Serial.println(scaleSetting);

  scale.set_raw_mode();

  
  previousMillis = 0;
  while(display.begin());

}

void loop() {
  long currentMillis = millis();
  //scale.set_raw_mode();
  scale.set_medavg_mode();

  //scale.set_median_mode();
  //scale.set_medavg_mode();
  //set_runavg_mode();
  //float value = scale.get_value(10);
  grammes = scale.get_units();
  double kilos = grammes/1000;
  double poids = kilos *9.81;
  if(abs(ancienPoids - poids) >= 0.02) {
    Serial.println(poids);
  }
  
  /*
  if(poids >= picInsertion) {
    //Serial.println(seuilInsertion);

    
    picInsertion = poids;
  }
  */
  //double units_kilos = units_grammes/1000;
  //double poids = units_kilos*9.81;
  
  
  //Serial.print("Valeur : ");
  //Serial.print(value);
  //Serial.print("  ");
  //Serial.print("Avec unités : ");
  //Serial.println(grammes);
  /*
  display.beginDraw();
  display.background(0x1A1A1A); // gris
  display.clear(); 


  // Texte en haut  
  display.stroke(0xFFFFFF);     //couleur de l'écriture
  display.textSize(3);
  display.text("Pics de valeurs", 120, 30);
  display.text(String(picInsertion), 120, 300);
  
  //Serial.print("  ");
  //Serial.print("Dernière lecture : ");
  //Serial.println(scale.last_time_read());
  display.endDraw();
  */
  ancienPoids = poids;
}
//Verticale
//Offset : 16659
//Scale : -43.62

void actualiser () {


}