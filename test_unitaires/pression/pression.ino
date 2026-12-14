#include "Arduino_H7_Video.h"             //gère l'affichage vidéo
#include "ArduinoGraphics.h"              //gère les fonctions pour afficher du texte ou autre
#include "Arduino_GigaDisplayTouch.h"     //gère les appuis tactiles

//####CONSTANTES####


const unsigned long intervalle_long = 900;


//####VARIABLES####

unsigned previousMillis;
uint8_t contacts;
bool appuiPrecedent;
bool confirmationEnCours;
bool isPressed;
uint16_t x, y;
uint16_t x_ancien, y_ancien;
bool toggle;

//####ETATS DES MACHINES####

enum etatsMenu {
  MENU_PRINCIPAL,
  ECRAN_CYCLES,
  ECRAN_STATS,
  ECRAN_CAMERA
};

enum etatsMachine {
  IDLE,
  AVANCE,
  RECULE,
  ERREUR
};


//largeur (x), hauteur(y), de l'écran, source d'affichage
Arduino_H7_Video Display(800,480, GigaDisplayShield); 
//crée la classe
Arduino_GigaDisplayTouch touch;


//Interruptions pour les boutons d'arrêt
void gigaTouchHandler(uint8_t contacts, GDTpoint_t points[]) {
  if (contacts > 0 && ! appuiPrecedent) {
    //appuiPrecedent = true;
    //Serial.println("CLic");
    

  }
  if(contacts == 0) 
  {
    //appuiPrecedent = false;
  }
}




void setup() {
  Serial.begin(115200);
  delay(2000);
  previousMillis = 0;
  appuiPrecedent = false;
  


  //Initialisation du décodage graphique et vidéo de l'écran

  if(!Display.begin()) {
    Serial.println(F("Erreur lors de l'initialisation de l'écran "));
  }
  if(touch.begin()) {
    //Association de la fonction de gestion
    
    //touch.onDetect(gigaTouchHandler);
    
  }
  else{
    Serial.println(F("Erreur lors de l'initialisation du module de contacts"));
  }

  //dessinerMenuPrincipal();
  confirmationEnCours = false;
  
  isPressed = false;
  previousMillis = 0;
  toggle = 0;
}


void loop() {
  unsigned long currentMillis = millis();

  //structure pour le contact
  GDTpoint_t points[5];
  contacts = touch.getTouchPoints(points);
  bool appuiActuel = (contacts > 0);
  //Serial.println(appuiActuel);
  //Serial.print(x_ancien);
  if(appuiActuel) {
    isPressed = true;
    x = points[0].y;
    y = points[0].x;
    //Serial.println("pression");
  }
  if(!appuiActuel) {
    //Serial.println("absence d'appui");
    
    if (currentMillis - previousMillis >= 200) {
      //Serial.println("temps écoulé");
      if(!appuiPrecedent && isPressed) {
        if(x != x_ancien || y != y_ancien) {
          Serial.println("Clic");
          isPressed = false;
          previousMillis = currentMillis;
          x_ancien = x;
          y_ancien = y;
        
          
        }
      }
    }
    appuiPrecedent = appuiActuel;
  }
}





