#include "Arduino_H7_Video.h"          // gère l'affichage vidéo
#include "ArduinoGraphics.h"           //gère les fonctions pour afficher du texte ou autre
#include "Arduino_GigaDisplayTouch.h"  // gère les appuis tactiles
// On utilise la norme RGB 565 (5 bits R, 6 bits G, 5 bits B)

//Booléen pour l'écran de confirmation
bool confirmationEnCours;

// variable pour garder le nombre de cycles
int nombreCycles = 0;

//variable pour garder les contacts
uint8_t contacts;


// constante de temps pour valider les appuis longs
const unsigned long intervalle_long = 1000;

//bool pour maintenir le mode appui long
bool appui_long;

//variable anti-rebond avec millis
static unsigned long dernierClic = 0;



Arduino_H7_Video Display(800, 480, GigaDisplayShield);  //largeur (x), hauteur(y) de l'écran, source d'affichage

Arduino_GigaDisplayTouch touch;  // crée la classe pour utliser toutes les fonctions
// On utlise la méthode de polling

//previousMillis
unsigned long previousMillis;

enum etatsMenu {
  MENU_PRINCIPAL,
  ECRAN_CYCLES,
  ECRAN_STATS,
  ECRAN_CAMERA

};






etatsMenu etatActuel = MENU_PRINCIPAL;






void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.print("erreur");

  //Initialisation du décodage vidéo/graphique de l'écran

  if (!Display.begin()) {
    Serial.println("Erreur lors de l'initialisation de l'écran ");
  }
  if (touch.begin()) {
    Serial.print("Touch controller init -ok");

  } else {
    Serial.print("Touch controller init - failed");
    while (1)
      ;
  }
  dessinerMenuPrincipal();
  confirmationEnCours = false;

  previousMillis = 0;
  appui_long = false;
}

void loop() {

  GDTpoint_t points[5];  //enregistre les infos de l'appui
  //vrai si


  // variable pour compter les nombres de points
  contacts = touch.getTouchPoints(points);



  // polling
  if (contacts > 0) {                // !!!inversion des x et y dans le polling, bizarre
    uint16_t x = points[0].y;        // coordonnées sur 16 bits
    uint16_t y = 480 - points[0].x;  //origine en haut à gauche

    // gère le clic selon l'emplacement



    if (millis() - dernierClic > 250) {



      gererClic(x, y);
      dernierClic = millis();
    }
  }
}


void dessinerMenuPrincipal() {

  etatActuel = MENU_PRINCIPAL;



  //Fond d'écran
  Display.beginDraw();
  Display.background(0x1A1A1A);  // gris
  Display.clear();


  // Texte en haut
  Display.stroke(0xFFFFFF);  //couleur de l'écriture
  Display.textSize(3);
  Display.text("BANC DE TEST PRISES AVION", 120, 30);

  //Bouton 1 : Démarre cycles

  Display.fill(0x0055A5);           //bleu
  Display.rect(100, 120, 600, 80);  // X, Y, largeur, hauteur
  Display.stroke(0xFFFFFF);
  Display.text("1. DEMARRER DES CYCLES", 240, 150);



  // Bouton 2 : Statistiques

  Display.fill(0x228B22);  //vert
  Display.rect(100, 230, 600, 80);
  Display.stroke(0xFFFFFF);
  Display.text("2. CONSULTATION DES STATS", 230, 260);

  // Bouton 3 : Flux caméra
  Display.fill(0xD2691E);  // Orange/Chocolat
  Display.rect(100, 340, 600, 80);
  Display.stroke(0xFFFFFF);
  Display.text("3. PHOTOS / CAMERA", 280, 370);

  Display.endDraw();
}

void afficherBoutonRetour() {

  Display.fill(0xB22222);  //Rouge
  Display.rect(10, 10, 120, 40);
  Display.stroke(0xFFFFFF);
  Display.textSize(1);
  Display.text("RETOUR", 35, 22);
}



void dessinerEcranCycles() {
  etatActuel = ECRAN_CYCLES;
  Display.beginDraw();
  Display.background(0x001F3F);  // bleu
  Display.clear();
  afficherBoutonRetour();
  //Titre
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("MENU CYCLES", 300, 50);

  //Affichage du nombre de cyces actuel
  Display.textSize(4);
  Display.text(String(nombreCycles), 340, 280);


  //Bouton PLUS à gauche
  Display.fill(0X228B22);
  Display.rect(80, 140, 150, 80);
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("+", 145, 165);


  //Bouton cycle manuel
  Display.fill(0x0055A5);
  Display.rect(275, 140, 250, 80);
  Display.stroke(0xFFFFFF);
  Display.textSize(2);
  Display.text("CYCLE MANUEL", 320, 170);


  //Bouton MOINS à droite
  Display.fill(0xB22222);  // Rouge
  Display.rect(570, 140, 150, 80);
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("-", 635, 165);



  //Si l'utilisateur a cliqué sur "Cycle manuel", on dessine la pop-up par dessus

  if (confirmationEnCours) {
    dessinerFenetreConfirmation();
  }

  Display.endDraw();
}


void dessinerFenetreConfirmation() {

  // Fond gris de la Pop-up au centre (Largeur 500, Hauteur 240)
  Display.fill(0x2D2D2D);
  Display.rect(150, 120, 500, 240);

  // Bordure blanche
  Display.stroke(0xFFFFFF);
  Display.rect(150, 120, 500, 240);

  // Message
  Display.textSize(2);
  Display.text("LANCER UN CYCLE MANUEL ?", 220, 160);

  // Bouton OUI (Vert) à gauche dans la pop-up
  Display.fill(0x228B22);
  Display.rect(200, 240, 160, 60);
  Display.stroke(0xFFFFFF);
  Display.text("OUI", 260, 260);

  // Bouton NON (Rouge) à droite dans la pop-up
  Display.fill(0xB22222);
  Display.rect(440, 240, 160, 60);
  Display.stroke(0xFFFFFF);
  Display.text("NON", 500, 260);
}


void dessinerEcranStats() {
  etatActuel = ECRAN_STATS;
  Display.beginDraw();
  Display.background(0x0A2F1D);  // Fond vert nuit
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
  Display.background(0x000000);  // Fond noir complet pour la vidéo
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
    if (x >= 100 && x <= 700 && y >= 120 && y <= 200) {

      dessinerEcranCycles();


    } else if (x >= 100 && x <= 700 && y >= 230 && y <= 310) {
      dessinerEcranStats();
    } else if (x >= 100 && x <= 700 && y >= 340 && y <= 420) {
      dessinerEcranCamera();
    }
  } else if (etatActuel == ECRAN_CYCLES) {
    //Cas A : La fenêtre de confirmation est ouverte
    if (confirmationEnCours) {
      //Clic sur OUI
      if (x >= 200 && x <= 360 && y >= 240 && y <= 300) {
        Serial.println("Action : Lancement du cycle manuel !");
        confirmationEnCours = false;
        // C'est ici qu'on placera plus tard le code pour activer le vérin pneumatique
        dessinerEcranCycles();
      }
      // Clic sur NON (X: 440 à 600, Y: 240 à 300)
      else if (x >= 440 && x <= 600 && y >= 240 && y <= 300) {
        confirmationEnCours = false;
        dessinerEcranCycles();  // On ferme juste la pop-up
      }


    }



    // CAS B : Utilisation normale de l'écran des cycles
    else {
      // Bouton RETOUR
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
        dessinerMenuPrincipal();
      }

      // Zone des 3 boutons de réglage (Y entre 140 et 220)
      else if (y >= 140 && y <= 220) {
        //millis pour gérer les appuis longs

        unsigned long currentMillis = previousMillis;
        currentMillis = millis();
        Serial.println(F("lancement de l'horloge"));
        Serial.println(currentMillis - previousMillis);


        // 1. Bouton PLUS à gauche (X: 80 à 230)
        if (x >= 80 && x <= 230) {

          // Si on fait un appui long, on augmente de 100, sinon de 10
          if (currentMillis - previousMillis >= intervalle_long) {
            Serial.println(F("fin de l'horloge"));
            nombreCycles += 100;


          } else {
            nombreCycles += 10;
          }

          if (nombreCycles > 9999) nombreCycles = 9999;  // Limite max optionnelle
          dessinerEcranCycles();
          previousMillis = currentMillis;
        }

        // 2. Bouton CYCLE MANUEL au milieu (X: 275 à 525)
        else if (x >= 275 && x <= 525) {
          confirmationEnCours = true;
          dessinerEcranCycles();  // Va redessiner l'écran avec la Pop-up par-dessus
        }

        // 3. Bouton MOINS à droite (X: 570 à 720)
        else if (x >= 570 && x <= 720) {
          if (currentMillis - previousMillis >= intervalle_long) {
            nombreCycles -= 100;

          } else {
            nombreCycles -= 10;
          }

          if (nombreCycles < 0) nombreCycles = 0;  // Empêche d'aller en négatif
          previousMillis = currentMillis;
          dessinerEcranCycles();
        }
      }
    }
  }


  // S'IL EST DANS N'IMPORTE QUEL SOUS-MENU, bouton d'erreur affiché
  else {
    // Vérification du bouton "RETOUR" (X entre 10 et 130, Y entre 10 et 50)
    if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
      dessinerMenuPrincipal();
    }
  }
}
