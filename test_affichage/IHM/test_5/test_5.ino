// Cette version a pour but de gérer l'implémentation et la logique des capteurs ILS, (!!!!pas encore testé)
// implémentation du clavier numérique pour le choix du nombre de cycles à faire
//ajour de fonction de pause délibérée

#include "Arduino_H7_Video.h"             //gère l'affichage vidéo
#include "ArduinoGraphics.h"              //gère les fonctions pour afficher du texte ou autre
#include "Arduino_GigaDisplayTouch.h"     //gère les appuis tactiles
#include <Servo.h>
#include <HX711.h>
//####CONSTANTES####


const unsigned long intervalle_long = 900;
const int deb = 7;
const int miseEnTensionPin = 50;
const int FC = 39;
const int btnPin = 47;
const int redLedPin = 35;
const int yellowLedPin = 31;
const int greenLedPin = 27;
const int dataPin = 34;
const int clockPin = 38;
const int intervalleToggle = 250;
//un cycle en 4 secondes
const int dureeInsertion = 2000;
const int dureeDesinsertion = 2000;
const int32_t weight = 143;
const int ILSInPin = 44;
const int ILSOutPin = 46;
const int masseRef = 20;



//####VARIABLES####

unsigned long previousMillis;
unsigned long previousAppuiBtn;
unsigned long previousServo;
unsigned long previousClignotement;
unsigned long previousBtn;
unsigned long previousToggleLed;
unsigned long previousAction;
int clignottement = 1000;
int decompte = 10000;
int dureePause = 1000;
uint8_t contacts;
int cyclesEffectues;
int cyclesAFaire;
int tempo;
String photos;
uint16_t x, y;
uint16_t x_ancien, y_ancien;
bool appuiPrecedent;
bool confirmationEnCours;
bool isPressed;
bool automateActif;
bool appuiConfirme;
bool allume;
bool toggleAllume;
bool etatPrecedentAllume;
bool ancienneValeurContact;
long temporisationCycle;

bool btnValeur;
bool ancienneValeur;
volatile bool isBtnPressed;
volatile int compteur = 0;
bool rafraichir = 0;

bool toggleLed;

volatile bool AU;

bool eteindre;

bool erreur;

bool demanderAcquittement;

bool demarrer;

float valuePoids;
int32_t offset = 0;

bool estEntre;
bool estSorti;

bool estEntrePrecedent;
bool estSortiPrecedent;

bool pauseDeliberee;

bool choixNumeros;
// #####################
//####Structures####
//#####################


struct Button { int x; int y; int w; int h; };
//Structure pour accéder facilement aux infos des boutons numériques


//Bouton d'arrêt d'urgence
Button btnArretUrgence = {50, 330, 400, 90};
// Un bouton pour les statistiques à droite
Button btnVoirStats = {500, 340, 250, 70};

//#############################################
//#####Configuration de base des boutons#####
//#############################################

const int B_W = 200; // Largeur standard d'un bouton
const int B_WPetit = 100; // Petite largeur de bouton

const int B_H = 80;  // Hauteur standard d'un bouton
const int MARGE = 30; // Espace par rapport aux bords de l'écran

//boutons larges (2 boutons normaux)
const int Blarge_W = 400; // Largeur standard d'un bouton
const int Blarge_H = 160;  // Hauteur standard d'un bouton


// --- Calcul des lignes et colonnes (Origine Haut-Gauche) ---
const int COL_GAUCHE = MARGE;
const int COL_MILIEU = (800 - B_W) / 2;
const int COL_DROITE = 800 - MARGE - B_W;

const int LIG_HAUT   = MARGE;
const int LIG_MILIEU = (480 - B_H) / 2;
const int LIG_BAS    = 480 - MARGE - B_H;


// --- Calcul des lignes et colonnes (Origine Haut-Gauche) pour des plus petits boutons
const int COL_EXTREME_GAUCHE = MARGE;
const int COL_GAUCHE_CENTRE = (COL_DROITE - B_WPetit ) / 3;

const int COL_DROITE_CENTRE = (COL_DROITE + 3*B_WPetit) /3 ;
const int COL_EXTREME_DROITE = COL_DROITE - MARGE - B_WPetit;






// --- LIGNE DU HAUT ---
Button btnHautGauche = { COL_GAUCHE, LIG_HAUT, B_W, B_H };
Button btnHautMilieu = { COL_MILIEU, LIG_HAUT, B_W, B_H };
Button btnHautDroit  = { COL_DROITE, LIG_HAUT, B_W, B_H };

//Boutons numéros
Button btnHautExtremeGauche = { COL_EXTREME_GAUCHE, LIG_HAUT, B_WPetit, B_H };
Button btnHautGaucheCentre = { COL_GAUCHE_CENTRE, LIG_HAUT, B_WPetit, B_H };
Button btnHautDroitCentre = { COL_DROITE_CENTRE, LIG_HAUT, B_WPetit, B_H };
Button btnHautExtremeDroite = { COL_EXTREME_DROITE, LIG_HAUT, B_WPetit, B_H };




// --- LIGNE DU MILIEU ---
Button btnMilieuGauche = { COL_GAUCHE, LIG_MILIEU, B_W, B_H };
Button btnPleinCentre  = { COL_MILIEU, LIG_MILIEU, B_W, B_H }; // Le "Milieu Milieu"
Button btnMilieuDroit  = { COL_DROITE, LIG_MILIEU, B_W, B_H };

//Boutons numéros
Button btnMilieuExtremeGauche = { COL_EXTREME_GAUCHE, LIG_MILIEU, B_WPetit, B_H };
Button btnMilieuGaucheCentre = { COL_GAUCHE_CENTRE, LIG_MILIEU, B_WPetit, B_H };
Button btnMilieuDroitCentre = { COL_DROITE_CENTRE, LIG_MILIEU, B_WPetit, B_H };
Button btnMilieuExtremeDroite = { COL_EXTREME_DROITE, LIG_MILIEU, B_WPetit, B_H };



// --- LIGNE DU BAS ---
Button btnBasGauche  = { COL_GAUCHE, LIG_BAS, B_W, B_H };
Button btnBasMilieu  = { COL_MILIEU, LIG_BAS, B_W, B_H };
Button btnBasDroit   = { COL_DROITE, LIG_BAS, B_W, B_H };

//Boutons numéros
Button btnBasExtremeGauche = { COL_EXTREME_GAUCHE, LIG_BAS, B_WPetit, B_H };
Button btnBasGaucheCentre = { COL_GAUCHE_CENTRE, LIG_BAS, B_WPetit, B_H };
Button btnBasDroitCentre = { COL_DROITE_CENTRE, LIG_BAS, B_WPetit, B_H };
Button btnBasExtremeDroite = { COL_EXTREME_DROITE, LIG_BAS, B_WPetit, B_H };


Button btnSupprimer = {(COL_DROITE + B_WPetit) / 2, LIG_BAS, B_WPetit, B_H};


Button tableauNumeros [10] = {btnBasGaucheCentre,btnHautExtremeGauche, btnHautGaucheCentre, btnHautDroitCentre,
               btnHautExtremeDroite, btnMilieuExtremeGauche, btnMilieuGaucheCentre, btnMilieuDroitCentre, btnMilieuExtremeDroite, btnBasExtremeGauche};
//#########################
//COULEURS
//#####################################



uint32_t cadetblue = 0x64f3;
uint32_t chartreuse	= 0x7fe0;
uint32_t chocolate = 0xd344;	
uint32_t coral =	0xfbea;
uint32_t cornflowerblue =	0x64bd;	
uint32_t cornsilk	= 0xffbb;	
uint32_t crimson =		0xd8a7;	
uint32_t cyan =	0x07ff;	
uint32_t darkblue  =		0x0011;	
uint32_t darkcyan	=	0x0451;	
uint32_t darkgoldenrod	=	0xb421;	


uint32_t bleuFonce = 0x1A55FF;
uint32_t grisClair = 0xCEFB;
uint32_t bleuCiel = 0x2C6FBB;



//####ETATS DES MACHINES####

enum ecranAffiche {
  ECRAN_FONCTIONNEMENT,
  ECRAN_BASE,
  MENU_PRINCIPAL,
  ECRAN_CYCLES,
  ECRAN_STATS,
  ECRAN_ALBUM,
  ECRAN_TEMPORISATIONS,
  ECRAN_PHOTOS,
  ECRAN_RECAP,
  ECRAN_DEBUT
};

enum etatsMachine {
  ETEINT,
  AVANCE,
  RECULE,
  PAUSE,
  ERREUR
};


//largeur (x), hauteur(y), de l'écran, source d'affichage
Arduino_H7_Video Display(800,480, GigaDisplayShield); 
//crée la classe
Arduino_GigaDisplayTouch touch;

//création des structures des machines à état
ecranAffiche ecranActuel;
etatsMachine actionActuelle = ETEINT;
etatsMachine actionAvant = ETEINT;
//crée l'objet pour le servomoteur
Servo myServo;

//interface capteur de force
HX711 scale;

void setup() {
  Serial.begin(115200);
  while(!Serial);
  //Serial.print("ok");
  pinMode(deb,OUTPUT);
  pinMode(btnPin, INPUT);
  pinMode(miseEnTensionPin, INPUT);
  pinMode(redLedPin, OUTPUT);
  pinMode(yellowLedPin, OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  pinMode(ILSInPin, INPUT);
  pinMode(ILSOutPin, INPUT);
  

  myServo.attach(33);
  //attention bloquante
  /*
  scale.begin(dataPin, clockPin);
  */
  //Interruption pour l'AU
  //attachInterrupt(digitalPinToInterrupt(btnPin),arretUrgence,RISING);
  
  //capteur de force et calibration
  
  scale.set_offset(18816);
  scale.calibrate_scale(masseRef, 10);
  Serial.print("ok");
  
  //scale.set_average_mode();
  //Initialisation du décodage graphique et vidéo de l'écran
  if(!Display.begin()) {
    Serial.println(F("Erreur lors de l'initialisation de l'écran "));
  }
    
  if(touch.begin()) {
  }
  else{
    Serial.println(F("Erreur lors de l'initialisation du module de contacts"));
  }
  

  appuiPrecedent = false;
  confirmationEnCours = false;
  previousMillis = 0;
  automateActif = false;
  isPressed = false;
  appuiConfirme = false;
  ecranActuel = ECRAN_BASE;
  cyclesAFaire = 90;
  allume = false;
  etatPrecedentAllume = 0;
  toggleAllume = 0;
  previousAppuiBtn = 0;
  previousServo = 0;
  previousClignotement = 0;

  ancienneValeur = 0;
  btnValeur = 0;
  isBtnPressed = 0;
  cyclesEffectues = 0;
  
  toggleLed = 0;
  previousToggleLed = 0;

  previousAction = 0;

  AU = 0;

  erreur = 0;

  demanderAcquittement = 0;

  demarrer = 1;

  estEntre = 0;
  estSorti = 0;

  estEntrePrecedent = 0;
  estSortiPrecedent = 0;

  pauseDeliberee = 0;

  choixNumeros = 0;
  Serial.println(tableauNumeros[0].x);
}

void loop() {
  //Serial.println(choixNumeros);
  unsigned long currentMillis = millis();
  /*if (AU) {
    Display.clear();
  }*/
  btnValeur = digitalRead(btnPin);
  if(btnValeur && !ancienneValeur) {
    isBtnPressed = 1;
  }
  
  /*if(!btnValeur && ancienneValeur) {
    //Serial.println("relaché");
    if(currentMillis - previousAppuiBtn >= 50) {
      if(isBtnPressed && automateActif) {
  
        
        isBtnPressed = false;
        
        
      }
      
    }previousAppuiBtn = currentMillis;
  }
  ancienneValeur = btnValeur;
  */
  
  //Serial.println(ecranActuel);
  
  //gérer la mise en tension

  //myServo.write(45);
  //Serial.println(isPressed);
  //structure pour le contact
  GDTpoint_t points[5];
  contacts = touch.getTouchPoints(points);
  uint8_t appuiActuel = (contacts > 0);
  //Serial.println(appuiActuel);
  if(appuiActuel) {
    isPressed = true; 
    x = points[0].y;
    y = 480 - points[0].x;
    //Serial.print(x);
    //Serial.print(" ");
    //Serial.println(y);
    
  }
  else if (!appuiActuel) {
    if(currentMillis - previousMillis >= 50) {
      previousMillis = currentMillis;
      if(!appuiPrecedent && isPressed) {
        isPressed = false;
        if( x != x_ancien || y!= y_ancien) {
          //Serial.println("Clic");
          x = points[0].y;
          y = 480 - points[0].x;
          //Serial.println(x);
          //Serial.print(" ");
          //Serial.println(y);
          x_ancien = x;
          y_ancien = y;
          
          appuiConfirme = true;
        }
      }
    }
    appuiPrecedent = appuiActuel;
  }
  appuiPrecedent = appuiActuel;
  
  if(appuiConfirme) {
    Serial.println("appuiConfirme");
    gererClic();
    appuiConfirme = false;

  }
  
  else if (automateActif) {
    
    if(demarrer) {
      actionActuelle = AVANCE;
      demarrer = 0;
      
    }
    estEntre = digitalRead(ILSInPin);
    estSorti = digitalRead(ILSOutPin);
    //gererFinDeCourse();
    gererLeds();
    

    if(currentMillis - previousToggleLed >= intervalleToggle) {
      toggleLed = !toggleLed;
      previousToggleLed = currentMillis;

    }
    
    //Attention bloquant
    //valuePoids = scale.get_units(1);
    
  }
  actionAvant = actionActuelle;
  
  //Serial.println("ok");
}


void gererClic() {


  switch(ecranActuel) {
    
    case MENU_PRINCIPAL :
      dessinerMenuPrincipal();
      if (x >= 100 && x <= 700 && y >= 120 && y <= 200) {
        dessinerEcranCycles();
        break;
      } 
      else if (x >= 100 && x <= 700 && y >= 230 && y <= 310) {
        dessinerEcranStats();
        break;
      } 
      else if (x >= 100 && x <= 700 && y >= 340 && y <= 420) {
        dessinerEcranCamera();
        break;
      }
      break;
    
    case ECRAN_STATS : 
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
        if (automateActif) {
          dessinerEcranFonctionnement(); 
        }
        else {
          dessinerMenuPrincipal();
        }
      } 
      break;
    
    case ECRAN_CYCLES : 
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
      else if (choixNumeros && !confirmationEnCours) { 
        Serial.print("dans choix numéros");
        for (int boutons = 0; boutons <10; boutons++) {
          if(x >= tableauNumeros[boutons].x && y >= tableauNumeros[boutons].y && x <= (tableauNumeros[boutons].w +tableauNumeros[boutons].x) && y <= (tableauNumeros[boutons].h + tableauNumeros[boutons].y)) {
            cyclesAFaire *=10;
            cyclesAFaire = cyclesAFaire + boutons;
            Serial.print("Incrémenté de : ");
            Serial.println(boutons);
            dessinerEcranChoixNumeros();
            break;
          }
        }
        if (x >= btnSupprimer.x && y >= btnSupprimer.y && x <= (btnSupprimer.w + btnSupprimer.x) && y <= (btnSupprimer.h + btnSupprimer.y)) {
          cyclesAFaire /= 10;
          cyclesAFaire = floor(cyclesAFaire);
          dessinerEcranChoixNumeros();
          break;
        }
        else if (x >= btnBasDroit.x && y >= btnBasDroit.y && x <= (btnBasDroit.w + btnBasDroit.x) && y <= (btnBasDroit.h + btnBasDroit.y)){
          choixNumeros = 0;
          dessinerEcranCycles();
          break;
        }
      
      }
      // CAS B : Utilisation normale de l'écran des cycles
      else {
        // Bouton RETOUR
        if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
          dessinerMenuPrincipal();
        }

        //zone du bouton de gestion des temporisations
        else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
          Serial.println("Ecran tempo");
          dessinerEcranTemporisations();
        }
        
        
        // Zone des 3 boutons de réglage (Y entre 140 et 220)
        else if (y >= 120 && y <= 220) {
          //millis pour gérer les appuis longs

          unsigned long currentMillis = previousMillis;
          currentMillis = millis();
          //Serial.println(F("lancement de l'horloge"));
          //Serial.println(currentMillis - previousMillis);


          // 1. Bouton PLUS à gauche (X: 80 à 230)
          if (x >= 80 && x <= 230) {

            // Si on fait un appui long, on augmente de 100, sinon de 10
            if (currentMillis - previousMillis >= intervalle_long) {
              //Serial.println(F("fin de l'horloge"));
              cyclesAFaire += 100;


            } 
            else {
              cyclesAFaire += 10;
            }

            if (cyclesAFaire > 9999) cyclesAFaire = 9999;  // Limite max optionnelle
            dessinerEcranCycles();
            //Serial.println("r");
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
              cyclesAFaire -= 100;

            } else {
              cyclesAFaire -= 10;
            }

            if (cyclesAFaire < 0) cyclesAFaire = 0;  // Empêche d'aller en négatif
            previousMillis = currentMillis;
            dessinerEcranCycles();
          }
        }
        else if (!choixNumeros && x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
          choixNumeros = 1;
          dessinerEcranCycles();
          break;
        }
      }
      break;
    

    case ECRAN_ALBUM : 
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
        dessinerMenuPrincipal();
      } 
      break;
    case ECRAN_FONCTIONNEMENT : 
      Serial.println("écran de fonctionnement");
      //automateActif = 1;
      //Serial.println("Rafraîchissement");
      if(x >= btnVoirStats.x && y >= btnVoirStats.y && x <= (btnVoirStats.w +btnVoirStats.x) && y <= (btnVoirStats.h + btnVoirStats.y)) {
        dessinerEcranStats();
      }
      else if(x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        erreur = 1;
        dessinerEcranFonctionnement();
      }
      else if(erreur) {
        if(x >= btnBasGauche.x && y >= btnBasGauche.y && x <= (btnBasGauche.w +btnBasGauche.x) && y <= (btnBasGauche.h + btnBasGauche.y)) {
          demanderAcquittement = 0;
          erreur = 0;
          dessinerEcranFonctionnement();
        }
      }
      else if(x >= btnBasGauche.x && y >= btnBasGauche.y && x <= (btnBasGauche.w +btnBasGauche.x) && y <= (btnBasGauche.h + btnBasGauche.y)) {
        pauseDeliberee = !pauseDeliberee;
        dessinerEcranFonctionnement();
        
      }
      
      break;
    
    case ECRAN_BASE : 
      //Serial.println("Ecran de base");
      dessinerEcranBase();  
      if (x >= btnBasGauche.x && y >= btnBasGauche.y && x <= (btnBasGauche.w +btnBasGauche.x) && y <= (btnBasGauche.h + btnBasGauche.y)) {
        dessinerEcranFonctionnement(); 
        automateActif = 1;    
      }
      else if (x >= btnMilieuDroit.x && y >= btnMilieuDroit.y && x <= (btnMilieuDroit.w +btnMilieuDroit.x) && y <= (btnMilieuDroit.h + btnMilieuDroit.y)) {
        dessinerMenuPrincipal();
      }
      break;

    case ECRAN_TEMPORISATIONS :
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
          dessinerEcranCycles();
        } 
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranPhotos();
      }
      else if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        tempo = 5;
        dessinerEcranPhotos();
      }
      
      break;
    
    case ECRAN_PHOTOS : 
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
        dessinerEcranTemporisations();
      } 
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranRecap();
      }
      else if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        photos = "Tous les 10 cycles";
        dessinerEcranRecap();
      }
      break;
    case ECRAN_RECAP : 
      if (x >= btnBasDroit.x && y >= btnBasDroit.y && x <= (btnBasDroit.w +btnBasDroit.x) && y <= (btnBasDroit.h + btnBasDroit.y)) {
        dessinerEcranFonctionnement();
        automateActif = 1;
      }
      else if (x >= btnHautMilieu.x && y >= btnHautMilieu.y && x <= (btnHautMilieu.w +btnHautMilieu.x) && y <= (btnHautMilieu.h + btnHautMilieu.y)) {
        dessinerEcranCycles();
      } 
      else if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        dessinerEcranTemporisations();
      } 
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranPhotos();
      }
      break;
    case ECRAN_DEBUT :
      //dessinerEcranFonctionnement();
      break;

  }
  
}


void dessinerEcranCamera() {
  ecranActuel = ECRAN_ALBUM;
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



void dessinerEcranCycles() {
  ecranActuel = ECRAN_CYCLES;
  if (choixNumeros) {
    dessinerEcranChoixNumeros();
    
  }
  else {
    Display.beginDraw();
    Display.background(0x001F3F);  // bleu
    Display.clear();
    afficherBoutonRetour();
    //Titre
    Display.stroke(0xFFFFFF);
    Display.textSize(3);
    Display.text("MENU CYCLES", 300, 50);

    //Affichage du nombre de cyces actuel
    //Display.textSize(4);
    //Display.text(String(cyclesAFaire), 340, 280);


    //Bouton PLUS à gauche
    Display.fill(0X228B22);
    Display.rect(80, 120, 150, 80);
    Display.stroke(0xFFFFFF);
    Display.textSize(3);
    Display.text("+", 145, 145);


    //Bouton cycle manuel
    Display.fill(0x0055A5);
    Display.rect(275, 120, 250, 80);
    Display.stroke(0xFFFFFF);
    Display.textSize(2);
    Display.text("CYCLE MANUEL", 320, 150);


    //Bouton MOINS à droite
    Display.fill(0xB22222);  // Rouge
    Display.rect(570, 120, 150, 80);
    Display.stroke(0xFFFFFF);
    Display.textSize(3);
    Display.text("-", 635, 145);

    dessinerBouton(btnPleinCentre,String(cyclesAFaire),bleuCiel);


    //Bouton pour gérer les temporisations de cycle en bas

    dessinerBouton(btnBasMilieu,"TEMPORISATIONS", darkgoldenrod);




    //Si l'utilisateur a cliqué sur "Cycle manuel", on dessine la pop-up par dessus

    if (confirmationEnCours) {
      dessinerFenetreConfirmation();
    }
    
    Display.endDraw();
  }
}


void afficherBoutonRetour() {

  Display.fill(0xB22222);  //Rouge
  Display.rect(10, 10, 120, 40);
  Display.stroke(0xFFFFFF);
  Display.textSize(1);
  Display.text("RETOUR", 35, 22);
}


void dessinerMenuPrincipal() {

  ecranActuel = MENU_PRINCIPAL;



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


void dessinerEcranBase() {

  ecranActuel = ECRAN_BASE;



  //Fond d'écran
  Display.beginDraw();
  Display.background(0x1A1A1A);  // gris
  Display.clear();

  //Bouton 1 : Démarrer le cycle 

  dessinerBouton(btnBasGauche, "LANCER LE CYCLE", 0X1BAB11);


  // 2. En-tête / Titre
  Display.stroke(255, 255, 255);
  Display.fill(255, 255, 255);
  Display.textSize(3);
  Display.text("ECRAN DE BASE", 50, 30);
  
  // Petite ligne blanche de séparation sous le titre
  Display.rect(50, 65, 350, 2);

  // 3. Zone des compteurs (Affichage central)
  Display.textSize(4);
  Display.text("Nombre de cycles : ", 80, 120);

  // Gros chiffres pour une lecture rapide dans l'atelier
  Display.textSize(6);
  String texteCompteur = String(cyclesAFaire);
  Display.text(texteCompteur, 80, 160);
  
  // Bouton 2 : Ecran du menu

  dessinerBouton(btnMilieuDroit,"RETOUR AU MENU PRINCIPAL", chartreuse );

  Display.endDraw();
}

void dessinerBouton(Button b, String texte, uint32_t couleur) {
  Display.fill(couleur);
  Display.rect(b.x, b.y, b.w, b.h);
  
  // Petit calcul auto pour centrer le texte dans le bouton
  Display.stroke(255, 255, 255);
  Display.textSize(2);
  Display.text(texte.c_str(), b.x + 20, b.y + (b.h / 2) - 10);
}



void dessinerEcranFonctionnement() {
  ecranActuel = ECRAN_FONCTIONNEMENT;
  
  // 1. Reset de l'écran (Fond gris très foncé pour économiser les yeux)
  //Serial.println("ok");
  Display.beginDraw();
  Display.clear();
  Display.background(30, 30, 30);

  // 2. En-tête / Titre
  Display.stroke(255, 255, 255);
  Display.fill(255, 255, 255);
  Display.textSize(3);
  Display.text("BANQUET D'ESSAIS : TEST EN COURS", 50, 30);
  
  // Petite ligne blanche de séparation sous le titre
  Display.rect(50, 65, 700, 2);

  // 3. Zone des compteurs (Affichage central)
  Display.textSize(2);
  Display.text("Progression de l'insertion :", 80, 120);

  // Gros chiffres pour une lecture rapide dans l'atelier
  Display.textSize(6);
  String texteCompteur = String(cyclesEffectues) + " / " + String(cyclesAFaire);
  Display.text(texteCompteur.c_str(), 80, 160);

  // BARRE DE PROGRESSION VISUELLE (Le petit plus pour le rapport de stage)
  int largeurMaxBarre = 640;
  // On calcule la taille de la jauge proportionnellement aux cycles faits
  int largeurJauge = map(cyclesEffectues, 0, cyclesAFaire, 0, largeurMaxBarre);
  
  Display.stroke(100, 100, 100);
  Display.noFill();
  Display.rect(80, 240, largeurMaxBarre, 30); // Cadre de la barre
  
  Display.fill(0, 255, 0); // Remplissage en vert
  Display.rect(80, 240, largeurJauge, 30);  // Jauge active

  // 5. Dessin du Bouton STATISTIQUES (Bleu/Gris industriel)
  Display.stroke(100, 150, 255);
  Display.fill(40, 70, 120);
  Display.rect(btnVoirStats.x, btnVoirStats.y, btnVoirStats.w, btnVoirStats.h);
  
  // Texte du bouton Stats
  Display.stroke(255, 255, 255);
  Display.fill(255, 255, 255);
  Display.textSize(2);
  Display.text("VOIR STATS", btnVoirStats.x + 55, btnVoirStats.y + 25);
  
  if (erreur) {
    dessinerBouton(btnBasGauche,"Acquittement", bleuCiel);
    demanderAcquittement = 1;
  }
  dessinerBouton(btnBasMilieu, "Provoquer erreur", bleuCiel);
  
  if(pauseDeliberee && !erreur) {
    dessinerBouton(btnBasGauche,"Reprendre", bleuCiel);
    Display.textSize(6);
    Display.stroke(coral);
    Display.text("PAUSE", 480, 160);
  }
  
  if(!pauseDeliberee && !erreur) {
    dessinerBouton(btnBasGauche, "Mettre en pause", bleuCiel);
    Serial.println("Ok");
  }
  Display.endDraw();
  
  automateActif = 1;
  
}
  


void dessinerEcranStats() {
  ecranActuel = ECRAN_STATS;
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



void dessinerEcranTemporisations() {
  ecranActuel = ECRAN_TEMPORISATIONS;
  Serial.println("Normalement dessiné");
  Display.beginDraw();
  Display.background(0x1A1A1A); 
  Display.clear();

  afficherBoutonRetour();

  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("TEMPORISATIONS", 220, 100);
  //tempo de base
  dessinerBouton(btnMilieuGauche,"Par défaut",darkcyan);
  //tempo un peu plus longue 
  dessinerBouton(btnPleinCentre,"5s",darkcyan);
  //tempo personnalisée
  dessinerBouton(btnMilieuDroit,"Personnalisé",darkcyan);

  //bouton gestion des Photos
  dessinerBouton(btnBasMilieu,"PHOTOS",darkcyan);

  Display.endDraw();
}

void dessinerEcranPhotos() {
  ecranActuel = ECRAN_PHOTOS;
  Display.beginDraw();
  Display.background(0x1A1A1A); 
  Display.clear();

  afficherBoutonRetour();

  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("PHOTOS", 220, 100);
  //tempo de base
  dessinerBouton(btnMilieuGauche,"Normal - échec du cycle",darkcyan);
  //tempo un peu plus longue 
  dessinerBouton(btnPleinCentre,"Tous les 10 cycles",darkcyan);
  //tempo personnalisée
  dessinerBouton(btnMilieuDroit,"Personnalisé",darkcyan);

  //bouton gestion des Photos
  dessinerBouton(btnBasMilieu,"RECAP ",darkcyan);

  Display.endDraw();
}



void dessinerEcranRecap() {
  ecranActuel = ECRAN_RECAP;
  Display.beginDraw();
  Display.background(0x1A1A1A); 
  Display.clear();
  String choixNombreCycles = String(cyclesAFaire) + " " + "cycle(s)";
  String choixTempo = String(tempo) + " " + "seconde(s)";
  String choixPhotos =  String(photos);
  
  Serial.print(choixPhotos);
   
  //nombre de cycles 
  dessinerBouton(btnHautGauche,choixNombreCycles.c_str(),0x1A1A1A);
  //tempos
  dessinerBouton(btnMilieuGauche,choixTempo.c_str(),0x1A1A1A);
  //photos
  dessinerBouton(btnBasGauche,choixPhotos.c_str(),0x1A1A1A);

  //boutons pour revenir aux paramètres
  dessinerBouton(btnHautMilieu,"Modififer",darkcyan);
  dessinerBouton(btnPleinCentre,"Modifier",darkcyan);
  dessinerBouton(btnBasMilieu,"Modifier",darkcyan);


  Display.stroke(0xFFFFFF);
  Display.textSize(6);
  Display.text("RECAPITULATIF", 480, 90);


  //bouton gestion des Photos
  dessinerBouton(btnBasDroit,"LANCER LE TEST",darkcyan);

  Display.endDraw();

}










/*void dessinerEcranDebut() {
  ecranActuel = ECRAN_DEBUT;
  int delai = decompte;
  unsigned long currentMillis = millis();
  for (int i = 0; i = 5; i++) {
    Serial.println(currentMillis);
    if(currentMillis - previousClignotement <=clignottement) {
      Display.beginDraw();
      Display.clear();
      Display.background(0xFFFFFF);
      Display.stroke(0x000000);
      Display.textSize(6);
      Display.text(String(delai-2*i), 400, 240);
      
    }
    previousClignotement = currentMillis;
    Display.endDraw();
    if(currentMillis - previousClignotement <=clignottement) {
      Display.beginDraw();
      Display.clear();
      Display.background(0x000000);
      Display.stroke(crimson);
      Display.textSize(6);
      Display.text(String(delai-2*i+1), 400, 240);
    }
    previousClignotement = currentMillis;
    Display.endDraw();
      
  }




}
*/

/*void dessinerRafraichir() {

}
*/



void gererLeds() {
  unsigned long currentMillis = millis();
  switch(actionActuelle) {

    case ETEINT : 
      digitalWrite(redLedPin, LOW);
      digitalWrite(yellowLedPin, LOW);
      digitalWrite(greenLedPin, LOW);
      
      break;
    case AVANCE : 
      if (erreur) {
        actionActuelle = ERREUR;
        break;
      }
      if(pauseDeliberee) {
        actionActuelle = PAUSE;
        break;
      }
      else if(currentMillis - previousAction >= dureeInsertion ) {
        actionActuelle = ERREUR;
        previousAction = currentMillis;
        break;
      }
      Serial.println(valuePoids);
      digitalWrite(redLedPin, LOW);
      digitalWrite(yellowLedPin, LOW);
      digitalWrite(greenLedPin, toggleLed);
    
      break;
    case RECULE : 
      if (erreur) {
        actionActuelle = ERREUR;
        break;
      }
      if(pauseDeliberee) {
        actionActuelle = PAUSE;
        break;
      }
      else if(currentMillis - previousAction >= dureeDesinsertion ) {
        actionActuelle = ERREUR;
        previousAction = currentMillis;
        break;
      }
      
      Serial.println(valuePoids);
      digitalWrite(redLedPin, LOW);
      digitalWrite(yellowLedPin, toggleLed);
      digitalWrite(greenLedPin, toggleLed);
      
      break;
    case PAUSE : 
      if (erreur) {
        actionActuelle = ERREUR;
        break;
      }
      if (!pauseDeliberee && actionAvant == AVANCE) {
        if(currentMillis - previousAction >= 1000) {
          actionActuelle = RECULE;
          previousAction = currentMillis;
        }
      }
      if (!pauseDeliberee && actionAvant==RECULE) {
        if(currentMillis - previousAction >= 1000) {
          actionActuelle = AVANCE;
          previousAction = currentMillis;
        }
      }
      digitalWrite(redLedPin, LOW);
      digitalWrite(yellowLedPin, HIGH);
      digitalWrite(greenLedPin, LOW);
      break;
    case ERREUR : 
      if(actionAvant == ERREUR && !demanderAcquittement){
        actionActuelle = AVANCE;
        break;
      }
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, LOW);
      digitalWrite(greenLedPin, LOW);
      break;
  }
}



void arretUrgence () {
  AU =1;
}



void gererFinDeCourse() {
  if(estEntre) {
    actionActuelle = RECULE;


  }
  else if(estSorti) {
    actionActuelle = AVANCE;
  }
  Serial.println("dans gérer fin de course");
}



void dessinerEcranChoixNumeros () {

  
  Display.beginDraw();
  

  dessinerBouton(btnHautExtremeGauche, "1", darkcyan);
  dessinerBouton(btnHautGaucheCentre, "2", darkcyan);
  dessinerBouton(btnHautDroitCentre, "3", darkcyan);
  dessinerBouton(btnHautExtremeDroite, "4", darkcyan);
  dessinerBouton(btnMilieuExtremeGauche, "5", darkcyan);
  dessinerBouton(btnMilieuGaucheCentre, "6", darkcyan);
  dessinerBouton(btnMilieuDroitCentre, "7", darkcyan);
  dessinerBouton(btnMilieuExtremeDroite, "8", darkcyan);
  dessinerBouton(btnBasExtremeGauche, "9", darkcyan);
  dessinerBouton(btnBasGaucheCentre, "0", darkcyan);
  dessinerBouton(btnSupprimer, "X", darkcyan);

  dessinerBouton(btnMilieuDroit, String(cyclesAFaire), bleuCiel);
  dessinerBouton(btnBasDroit, "OK", darkcyan);
  Display.endDraw();
  
  
}