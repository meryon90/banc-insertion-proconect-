/*Ce test a un menu minimal avec boutons de  gestion des cycles, de consultations de stats, et photos



 */
















#include "Arduino_H7_Video.h"   // gère l'affichage vidéo
#include "ArduinoGraphics.h"    //gère les fonctions pour afficher du texte ou autre 
#include "Arduino_GigaDisplayTouch.h"   // gère les appuis tactiles 
// On utilise la norme RGB 565 (5 bits R, 6 bits G, 5 bits G)


Arduino_H7_Video Display(800,480, GigaDisplayShield);   //largeur (x), hauteur(y) de l'écran, source d'affichage

Arduino_GigaDisplayTouch touch; // crée la classe pour utliser toutes les fonctions
// On utlise la méthode de polling



enum etatsMenu {
  MENU_PRINCIPAL,
  ECRAN_CYCLES,
  ECRAN_STATS,
  ECRAN_CAMERA

};


  



etatsMenu etatActuel = MENU_PRINCIPAL;


const long intervalle_rebond = 200; 
unsigned long previousMillis = 0;


void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.print("erreur");

  //Initialisation du décodage vidéo/graphique de l'écran

  if(!Display.begin()) {
    Serial.println("Erreur lors de l'initialisation de l'écran ");
    

  }
  if(touch.begin()) {
    Serial.print("Touch controller init -ok");

  } else {
    Serial.print("Touch controller init - failed");
    while(1);
  }
  dessinerMenuPrincipal();

}

void loop() {
  unsigned long currentMillis = millis();
  uint8_t contacts;   //enregistre les appuis
  GDTpoint_t points[5];      //enregistre les infos de l'appui


  // variable pour le polling
  contacts = touch.getTouchPoints(points);
  
  
  // polling
  if (contacts >0) {      // !!!inversion des x et y dans le polling, bizarre
    uint16_t x = points[0].y;      // coordonnées sur 16 bits
    uint16_t y = 480-points[0].x;       //origine en haut à gauche
    for (uint8_t i = 0; i < contacts; i++) {
      Serial.print(x);
      Serial.print(" ");
      Serial.println(y);
    }
  
  // gère le clic selon l'emplacement
    gererClic(x,y);

  
  //delai pour gérer les anti-rebonds
  delay(200);
  }
}

void dessinerMenuPrincipal () {

  etatActuel = MENU_PRINCIPAL;



  //Fond d'écran
  Display.beginDraw();
  Display.background(0x1A1A1A); // gris
  Display.clear(); 


  // Texte en haut  
  Display.stroke(0xFFFFFF);     //couleur de l'écriture
  Display.textSize(3);
  Display.text("BANC DE TEST PRISES AVION", 120, 30);

  //Bouton 1 : Démarre cycles 

  Display.fill(0x0055A5);    //bleu
  Display.rect(100,120,600,80);  // X, Y, largeur, hauteur
  Display.stroke(0xFFFFFF);
  Display.text("1. DEMARRER DES CYCLES", 240, 150);



  // Bouton 2 : Statistiques

  Display.fill(0x228B22); //vert
  Display.rect(100, 230, 600, 80);
  Display.stroke(0xFFFFFF);
  Display.text("2. CONSULTATION DES STATS", 230, 260);

  // Bouton 3 : Flux caméra
  Display.fill(0xD2691E); // Orange/Chocolat
  Display.rect(100, 340, 600, 80);
  Display.stroke(0xFFFFFF);
  Display.text("3. PHOTOS / CAMERA", 280, 370);

  Display.endDraw();





}

void afficherBoutonRetour() {

  Display.fill(0xB22222);     //Rouge 
  Display.rect(10, 10, 120, 40);
  Display.stroke(0xFFFFFF);
  Display.textSize(1);
  Display.text("RETOUR",35, 22);
}



void dessinerEcranCycles() {
  etatActuel = ECRAN_CYCLES;
  Display.beginDraw();
  Display.background(0x001F3F); // bleu
  Display.clear();      
  afficherBoutonRetour();
  
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("MENU CYCLES", 300, 50);
  
  
  Display.textSize(2);
  Display.text("Pilotage du verin ]", 230, 70);

  Display.fill(0xFFFFFF);
  Display.rect(100,100, 120,120 );
  Display.text("+");
  Display.endDraw();

}





void dessinerEcranStats() {
  etatActuel = ECRAN_STATS;
  Display.beginDraw();
  Display.background(0x0A2F1D);// Fond vert nuit
  Display.clear(); 
  
  afficherBoutonRetour();
  
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("STATISTIQUES BANC", 220, 100);
  
  Display.textSize(2);
  Display.text("[ Affichage de l'historique ]", 220, 250);
  Display.endDraw();
}

void dessinerEcranCamera() {
  etatActuel = ECRAN_CAMERA;
  Display.beginDraw();
  Display.background(0x000000);        // Fond noir complet pour la vidéo
  Display.clear(); 
  
  afficherBoutonRetour();
  
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("FLUX VIDEO", 300, 100);
  
  Display.textSize(2);
  Display.text("[ Flux de la camera en direct ]", 210, 250);
  Display.endDraw();
}



void gererClic(int x, int y) {
  //si on est dans le menu principal, les bouton fonctionnent
  if (etatActuel == MENU_PRINCIPAL) {
    // Clic sur Bouton 1 : Cycles (X entre 100 et 700, Y entre 120 et 200)
    if (x >= 100 && x <= 700 && y >= 120 && y <= 200) {
      dessinerEcranCycles();
    }
    // Clic sur Bouton 2 : Stats (X entre 100 et 700, Y entre 230 et 310)
    else if (x >= 100 && x <= 700 && y >= 230 && y <= 310) {
      dessinerEcranStats();
    }
    // Clic sur Bouton 3 : Caméra (X entre 100 et 700, Y entre 340 et 420)
    else if (x >= 100 && x <= 700 && y >= 340 && y <= 420) {
      dessinerEcranCamera();
    }
  }
  // S'IL EST DANS N'IMPORTE QUEL SOUS-MENU, bouton d'erreur affiché 

  
  else  {
    // Vérification du bouton "RETOUR" (X entre 10 et 130, Y entre 10 et 50)
    if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
      dessinerMenuPrincipal();
    }
  }
}







