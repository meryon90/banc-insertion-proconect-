// Ce test a pour but de rajouter les fonctionnalités manquantes


#include "Arduino_H7_Video.h"             //gère l'affichage vidéo
#include "ArduinoGraphics.h"              //gère les fonctions pour afficher du texte ou autre
#include "Arduino_GigaDisplayTouch.h"     //gère les appuis tactiles

// pour le dual-core, Mè ici est le client qui va demander la lecture des fin de course
#include "Arduino.h"
#include "RPC.h"

#include <Servo.h>
#include <HX711.h>
#include <lvgl.h>
//####CONSTANTES####


const unsigned long intervalle_long = 900;
const int deb = 7;
const int miseEnTensionPin = 50;
const int btnPin = 47;
const int redLedPin = 31;
const int yellowLedPin = 35;
const int greenLedPin = 39;
const int buzzerPin = 27;
const int dataPin = 34;
const int clockPin = 38;
const int intervalleToggle = 1000;
//un cycle en 4 secondes
const int dureeInsertion = 6000;
const int dureeDesinsertion = 6000;
const int32_t weight = 143;
const int ILSInPin = 44;
const int ILSOutPin = 46;
const int masseRef = 20;


const int verinIn = 41;
const int verinOut = 43;
const int ev22 = 45;

const int alimAU = 23;
const int AUPin = 51;



//####VARIABLES####

unsigned long previousMillis;
unsigned long previousAppuiBtn;
unsigned long previousServo;
unsigned long previousClignotement;
unsigned long previousBtn;
unsigned long previousToggleLed;
unsigned long previousAction;
unsigned long previousActionMillis;
unsigned long previousPause;
int clignotement = 1000;
int decompte = 10000;
int dureePause = 1000;
int TempsDemarrage = 10000;
uint8_t contacts;
int cyclesEffectues;
int cyclesAFaire;
int tmpNombre = cyclesAFaire;
int tempo;
String prise;
String photos;
String prises;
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


bool confirmationArretEnCours;


bool ILSPrecedent = 0;

bool annulationDebut = 0;

bool estEntreToggle = 0;
bool estSortiToggle = 0;

bool cycle = 0;

bool nCycles = 0;

bool autresParametres = 0;

bool modeManuel = 0;

bool finDecompte = 0;


bool avancerManuel =0;

bool reculerManuel = 0;

bool ecranDebut = 0;

bool pauseForcee = 0;
// #####################
//####Structures####
//#####################


struct Button { int x; int y; int w; int h; };

struct Texte {int x ; int y; };

struct PhotosOptions {String option; int cadence;};
struct TemposOptions {String option; int cadence;};
struct PrisesOptions {String option; int min; int max;};


//Structure pour accéder facilement aux infos des boutons numériques

PhotosOptions PhotosNormale = {"A chaque erreur",1};
PhotosOptions Photos100 = {"Tous les 100", 100};
PhotosOptions PhotosPerso = {"Personnalise", 2};

PrisesOptions choixPrise; 

TemposOptions tempo0 = {"Pas de pause", 0};
TemposOptions tempoNormale = {"Normale", 1};
TemposOptions tempoPerso = {"Personnalisé", 2};


PrisesOptions prisex = {"Prises x",200, 300};
PrisesOptions priseAvion = {"Prise avion ",200, 300};
PrisesOptions prisey = {"Prise y",200, 300};

//Bouton d'arrêt d'urgence
Button btnArretUrgence = {50, 330, 400, 90};
// Un bouton pour les statistiques à droite
Button btnVoirStats = {500, 340, 250, 70};

//Bouton pour les écrans de confirmation

Button btnConfirmationOui = {200,240,160,60};
Button btnConfirmationNon= {440,240,160,260};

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

//Bouton pour suppr imer les nombres 
Button btnSupprimer = {(COL_DROITE + B_WPetit) / 2, LIG_BAS, B_WPetit, B_H};


Button tableauNumeros [10] = {btnBasGaucheCentre,btnHautExtremeGauche, btnHautGaucheCentre, btnHautDroitCentre,
               btnHautExtremeDroite, btnMilieuExtremeGauche, btnMilieuGaucheCentre, btnMilieuDroitCentre, btnMilieuExtremeDroite, btnBasExtremeGauche};


Button btnReculer = {80, 120, 150, 80};
Button btnAvancer = {570, 120, 150, 80};

Texte txtHautGauche = {COL_GAUCHE + 20, LIG_HAUT + (B_H / 2) - 10};
Texte txtHautMilieu = {COL_MILIEU + 20, LIG_HAUT + (B_H / 2) - 10};
Texte txtHautDroit = {COL_DROITE + 20, LIG_HAUT + (B_H / 2) - 10};

Texte txtMilieuGauche = {COL_GAUCHE + 20, LIG_MILIEU + (B_H / 2) - 10};
Texte txtPleinCentre = {COL_MILIEU + 20, LIG_MILIEU + (B_H / 2) - 10};
Texte txtMilieuDroit = {COL_DROITE + 20, LIG_MILIEU + (B_H / 2) - 10};


Texte txtBasGauche = {COL_GAUCHE + 20, LIG_BAS + (B_H / 2) - 10};
Texte txtBasMilieu = {COL_MILIEU + 20, LIG_BAS + (B_H / 2) - 10};
Texte txtBasDroit = {COL_DROITE + 20, LIG_BAS + (B_H / 2) - 10};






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
  ECRAN_DEBUT,
  ECRAN_ERREUR,
  ECRAN_FIN,
  ECRAN_PRISES,
  ECRAN_MANUEL
};

enum etatsMachine {
  ETEINT,
  AVANCE,
  RECULE,
  PAUSE,
  IDLE,
  ERREUR
};


//largeur (x), hauteur(y), de l'écran, source d'affichage
Arduino_H7_Video Display(800,480, GigaDisplayShield); 
//crée la classe
Arduino_GigaDisplayTouch touch;

using namespace rtos;
// crée le thread qui permettra la lecture des fin de course par le M4
Thread sensorThread;
//création des structures des machines à état
ecranAffiche ecranActuel;
etatsMachine actionActuelle = ETEINT;
etatsMachine actionAvant = ETEINT;
//crée l'objet pour le servomoteur
Servo myServo;

//interface capteur de force
HX711 scale;

void setup() {
  RPC.begin();
  //sensorThread.start(requestReading);
  Serial.begin(115200);
  while(!Serial);
  //Serial.print("ok");
  pinMode(deb,OUTPUT);
  pinMode(btnPin, INPUT);
  pinMode(miseEnTensionPin, INPUT);
  pinMode(redLedPin, OUTPUT);
  pinMode(yellowLedPin, OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  pinMode(buzzerPin,OUTPUT);
  pinMode(ILSInPin, INPUT);
  pinMode(ILSOutPin, INPUT);
  pinMode(alimAU, OUTPUT);
  pinMode(verinIn, OUTPUT);
  pinMode(verinOut, OUTPUT);
  pinMode(AUPin,OUTPUT);
  pinMode(ev22, OUTPUT);
 

  // éteint le buzzer
  digitalWrite(buzzerPin,HIGH);
  myServo.attach(33);
  //attention bloquante
  /*
  scale.begin(dataPin, clockPin);
  */
  //Interruption pour l'AU
  //attachInterrupt(digitalPinToInterrupt(AUPin),arretUrgence,RISING);
  //attachInterrupt(digitalPinToInterrupt(ILSIn),gererFinDeCourse,RISING);
  //attachInterrupt(digitalPinToInterrupt(ILSOut),gererFinDeCourse,RISING);
  
  
  //capteur de force et calibration
  
  scale.set_offset(18816);
  scale.calibrate_scale(masseRef, 10);
  //Serial.print("ok");
  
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

  erreur = 0;

  demanderAcquittement = 0;

  demarrer = 0;

  estEntre = 0;
  estSorti = 0;

  estEntrePrecedent = 0;
  estSortiPrecedent = 0;

  pauseDeliberee = 0;

  choixNumeros = 0;

  confirmationArretEnCours  = 0;
  
  previousPause = 0;

  previousActionMillis = 0;

  choixPrise = priseAvion;

  arreter();
}

void loop() {
  unsigned long currentMillis = millis();
  //Serial.println(ecranActuel);
  //Serial.print(pauseDeliberee);
  lectureFinDeCourse();
  //Serial.println(pauseForcee);
  //Serial.print(estEntreToggle);
  //Serial.print("  ");
  //Serial.println(estSortiToggle);
  //Serial.println(ecranActuel);
  //Serial.println(actionActuelle);
  //Serial.print(digitalRead(ILSInPin));
  //Serial.print("  ");
  //Serial.println(digitalRead(ILSOutPin));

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
    
  }
  else if (!appuiActuel) {
    if(currentMillis - previousMillis >= 50) {
      previousMillis = currentMillis;
      if(!appuiPrecedent && isPressed) {
        isPressed = false;
        if( x != x_ancien || y!= y_ancien) {
          x = points[0].y;
          y = 480 - points[0].x;
          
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
  //lectureFinDeCourse();
  //gère le mouvement des vérins et des capteurs 
  gererMachine();
    // gère les leds 
  gererLeds();
  if (automateActif) {
    
    dessinerEcranFonctionnement();
    //lectureFinDeCourse();
    if(currentMillis - previousToggleLed >= intervalleToggle) {
      toggleLed = !toggleLed;
      previousToggleLed = currentMillis;

    }
    
    //Attention bloquant
    //valuePoids = scale.get_units(1);
    
  }
  actionAvant = actionActuelle;
  
  //Serial.println("ok");
  estEntrePrecedent = estEntre;
  estSortiPrecedent = estSorti;
  if(ecranActuel == ECRAN_DEBUT) {
    dessinerEcranDebut();
    // au bout du décompte, on lance la machine
    if(finDecompte) {
      dessinerEcranFonctionnement();
      automateActif = 1;
      demarrer = 1;
    }
  }
  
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
      tmpNombre = cyclesAFaire;
      //Cas A : La fenêtre de confirmation est ouverte
      if (confirmationEnCours) {
        //Clic sur OUI
        if (x >= 200 && x <= 360 && y >= 240 && y <= 300) {
          Serial.println("Action : Lancement du cycle manuel !");
          confirmationEnCours = false;
          // C'est ici qu'on placera plus tard le code pour activer le vérin pneumatique
          dessinerEcranManuel();
          break;
        }
        // Clic sur NON (X: 440 à 600, Y: 240 à 300)
        else if (x >= 440 && x <= 600 && y >= 240 && y <= 300) {
          confirmationEnCours = false;
          dessinerEcranCycles();  // On ferme juste la pop-up
          break;
        }
      }
      if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w + btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        choixNumeros = 1;
        dessinerEcranChoixNumeros();
        break;
      }
      else if (choixNumeros && !confirmationEnCours) {
        //Serial.print("dans choix numéros");
        for (int boutons = 0; boutons <10; boutons++) {
          if(x >= tableauNumeros[boutons].x && y >= tableauNumeros[boutons].y && x <= (tableauNumeros[boutons].w +tableauNumeros[boutons].x) && y <= (tableauNumeros[boutons].h + tableauNumeros[boutons].y)) {
            tmpNombre *=10;
            tmpNombre = tmpNombre + boutons;
            if (tmpNombre <= 2147483647 && tmpNombre >= 0) {
              //Serial.print("tmp : ");
              //Serial.print(tmpNombre);
              //Serial.print(" ");
              //Serial.print(cyclesAFaire);
              //Serial.print(" ");
              //Serial.println(boutons);
              cyclesAFaire = tmpNombre;
            }
            //Serial.print("tmp : ");
            //Serial.print(tmpNombre);
            tmpNombre = cyclesAFaire;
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
          //Serial.println("Ecran tempo");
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
              tmpNombre += 100;
            } 
            else {
              tmpNombre += 10;
            }
            if (tmpNombre <= 2147483647 && tmpNombre >= 0) {
              cyclesAFaire = tmpNombre;
            }
            tmpNombre = cyclesAFaire;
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
              tmpNombre -= 100;

            } else {
              tmpNombre -= 10;
            }
            if (tmpNombre <= 2147483647 && tmpNombre >= 0) {
              cyclesAFaire = tmpNombre;
            }
            tmpNombre = cyclesAFaire;
            if (cyclesAFaire < 0) cyclesAFaire = 0;  // Empêche d'aller en négatif
            previousMillis = currentMillis;
            dessinerEcranCycles();
          }
        }
        else if (!choixNumeros && x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
          choixNumeros = 1;
          dessinerEcranFonctionnement();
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
      
      if (confirmationArretEnCours) {
        if(x >= btnConfirmationOui.x && y >= btnConfirmationOui.y && x <= (btnConfirmationOui.w +btnConfirmationOui.x) && y <= (btnConfirmationOui.h + btnConfirmationOui.y)) {
          automateActif = 0;
          confirmationArretEnCours = 0;
          pauseForcee = 0;
          dessinerEcranBase();
          break;
          
          
        }
        else if(x >= btnConfirmationNon.x && y >= btnConfirmationNon.y && x <= (btnConfirmationNon.w +btnConfirmationNon.x) && y <= (btnConfirmationNon.h + btnConfirmationNon.y)) {
          confirmationArretEnCours = 0;
          dessinerEcranFonctionnement();
          //demande une sécurité en plus en le bouton de cessation de pause plus un décompte
          break;
        } 
       
      }
      //automateActif = 1;
      //Serial.println("Rafraîchissement");
      if(x >= btnVoirStats.x && y >= btnVoirStats.y && x <= (btnVoirStats.w +btnVoirStats.x) && y <= (btnVoirStats.h + btnVoirStats.y) && !confirmationArretEnCours) {
        dessinerEcranStats();
        break;
      }
      else if(x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        erreur = 1;
        dessinerEcranFonctionnement();
      }
      else if(erreur) {
        if(x >= btnBasGauche.x && y >= btnBasGauche.y && x <= (btnBasGauche.w +btnBasGauche.x) && y <= (btnBasGauche.h + btnBasGauche.y)) {
          demanderAcquittement = 0;
          erreur = 0;
          pauseForcee = 1;
          dessinerEcranFonctionnement();
          break;
        }
      }
      // il faut vérifier que l'utilisateur n'est pas en train de demander l'arrêt du test
      else if((x >= btnBasGauche.x && y >= btnBasGauche.y && x <= (btnBasGauche.w +btnBasGauche.x) && y <= (btnBasGauche.h + btnBasGauche.y)) && !confirmationArretEnCours) {
        pauseDeliberee = !pauseDeliberee;
        dessinerEcranFonctionnement();
        break;
        
      }
      else if(x >= btnHautDroit.x && y >= btnHautDroit.y && x <= (btnHautDroit.w +btnHautDroit.x) && y <= (btnHautDroit.h + btnHautDroit.y)) {
        confirmationArretEnCours = 1;
        // met en pause le test par sécurité
        pauseForcee = 1;
        dessinerEcranFonctionnement();
        break;
      }
      
      break;
    
    case ECRAN_BASE : 
      //Serial.println("Ecran de base");
      dessinerEcranBase();  
      if (x >= btnBasGauche.x && y >= btnBasGauche.y && x <= (btnBasGauche.w +btnBasGauche.x) && y <= (btnBasGauche.h + btnBasGauche.y)) {
        dessinerEcranDebut(); 
        
        break;
      }
      else if (x >= btnMilieuDroit.x && y >= btnMilieuDroit.y && x <= (btnMilieuDroit.w +btnMilieuDroit.x) && y <= (btnMilieuDroit.h + btnMilieuDroit.y)) {
        dessinerMenuPrincipal();
        break;
      }

      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranManuel();
        automateActif = 1;
        demarrer = 1;
        modeManuel = 1;
        break;
      }
      break;


    case ECRAN_TEMPORISATIONS :
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
          dessinerEcranCycles();
          break;
        } 
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranPhotos();
        break;
      }
      else if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        tempo = 5;
        dessinerEcranPhotos();
        break;
      }
      
      break;
    
    case ECRAN_PHOTOS : 
      if (x >= 10 && x <= 130 && y >= 10 && y <= 50) {
        dessinerEcranTemporisations();
      } 
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranPrises();
        break;
      }
      else if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        photos = "Tous les 10 cycles";
        dessinerEcranRecap();
        break;
      }
         
      break;




    case ECRAN_PRISES : 
      
      if(x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        choixPrise = priseAvion;
        dessinerEcranRecap();
        break;
      }
      else if(x >= 10 && x <= 130 && y >= 10 && y <= 50) {
        dessinerEcranPhotos();
        break;
      }
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranRecap();
        break;
      }
      
      break;

    case ECRAN_RECAP : 
      if (autresParametres) {
        if (x >= btnMilieuGauche.x && y >= btnMilieuGauche.y && x <= (btnMilieuGauche.w +btnMilieuGauche.x) && y <= (btnMilieuGauche.h + btnMilieuGauche.y)) {
          autresParametres = 0;
          dessinerEcranRecap();
          break;
        }
        if (x >= btnHautDroit.x && y >= btnHautDroit.y && x <= (btnHautDroit.w +btnHautDroit.x) && y <= (btnHautDroit.h + btnHautDroit.y)) {
          dessinerEcranPrises();
          autresParametres = 0;
          break;

        }
      }
      else if (x >= btnBasDroit.x && y >= btnBasDroit.y && x <= (btnBasDroit.w +btnBasDroit.x) && y <= (btnBasDroit.h + btnBasDroit.y)) {
        dessinerEcranDebut();
        break;
      }
      else if (x >= btnHautMilieu.x && y >= btnHautMilieu.y && x <= (btnHautMilieu.w +btnHautMilieu.x) && y <= (btnHautMilieu.h + btnHautMilieu.y)) {
        dessinerEcranCycles();
        break;
      } 
      else if (x >= btnPleinCentre.x && y >= btnPleinCentre.y && x <= (btnPleinCentre.w +btnPleinCentre.x) && y <= (btnPleinCentre.h + btnPleinCentre.y)) {
        dessinerEcranTemporisations();
        break;
      } 
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        dessinerEcranPhotos();
        break;
      }
      else if (x >= btnMilieuDroit.x && y >= btnMilieuDroit.y && x <= (btnMilieuDroit.w +btnMilieuDroit.x) && y <= (btnMilieuDroit.h + btnMilieuDroit.y)) {
        autresParametres = 1;
        dessinerEcranRecap();
        break;
      }
      break;
    case ECRAN_DEBUT :
    
      
      //Serial.println("Dans écran début");
      if (x >= btnHautGauche.x && y >= btnHautGauche.y && x <= (btnHautGauche.w +btnHautGauche.x) && y <= (btnHautGauche.h + btnHautGauche.y)) {
        dessinerEcranBase();
        annulationDebut = 1;
        break;
      
      }
      break;
    

    case ECRAN_MANUEL : 
      if(!isPressed) {
        reculerManuel = 0;
        avancerManuel = 0;
      }
      else if (x >= btnReculer.x && y >= btnReculer.y && x <= (btnReculer.w +btnReculer.x) && y <= (btnReculer.h + btnReculer.y)) {
        reculerManuel = 1;
        break;
      }
      else if (x >= btnAvancer.x && y >= btnAvancer.y && x <= (btnAvancer.w +btnAvancer.x) && y <= (btnAvancer.h + btnAvancer.y)) {
        avancerManuel = 1;
        break;
      }
      else if (x >= btnBasMilieu.x && y >= btnBasMilieu.y && x <= (btnBasMilieu.w +btnBasMilieu.x) && y <= (btnBasMilieu.h + btnBasMilieu.y)) {
        demarrer = 0;
        modeManuel = 0;
        automateActif = 0;
        dessinerEcranBase();
        break;
      }
    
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

  dessinerBouton(btnBasGauche, "LANCER LE TEST", 0X1BAB11);


  // 2. En-tête / Titre
  Display.stroke(255, 255, 255);
  Display.fill(255, 255, 255);
  Display.textSize(3);
  Display.text("ECRAN DE BASE", 50, 30);
  
  // Petite ligne blanche de séparation sous le titre
  Display.rect(50, 65, 350, 2);

  // 3. Zone des compteurs (Affichage central)
  Display.textSize(4);
  Display.text("Nombre de cycles : ", 80, 110);



  // Gros chiffres pour une lecture rapide dans l'atelier
  Display.textSize(6);
  String texteCompteur = String(cyclesAFaire);
  Display.text(texteCompteur, 80, 150);

  String choixTempo = String(tempo) + " " + "seconde(s)";
  String choixPhotos =  String(photos);
  Display.textSize(4);
  Display.text("Temporisations :  ", 80, 200);
  Display.textSize(6);
  Display.text(choixTempo, 80, 240);
  
  dessinerBouton(btnBasMilieu,"Commande mannuelle", darkcyan);
  Display.textSize(4);
  Display.text("Photos :", 80, 280);
  Display.textSize(6);
  Display.text(choixPhotos, 80, 320);
  
  // Bouton 2 : Ecran du menu

  dessinerBouton(btnMilieuDroit,"MENU PRINCIPAL", chartreuse );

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
  static int largeurMaxBarre = 640;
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
  dessinerBouton(btnHautDroit,"Arreter le test", bleuCiel);
  
  if (erreur) {
    dessinerBouton(btnBasGauche,"Acquittement", bleuCiel);
    demanderAcquittement = 1;
  }
  dessinerBouton(btnBasMilieu, "Provoquer erreur", bleuCiel);
  
  if((pauseDeliberee || pauseForcee) && !erreur && !confirmationArretEnCours ) {
    dessinerBouton(btnBasGauche,"Reprendre", bleuCiel);
    Display.textSize(6);
    Display.stroke(coral);
    Display.text("PAUSE", 480, 160);
  }
  
  if(!pauseDeliberee || !erreur || !pauseForcee) {
    dessinerBouton(btnBasGauche, "Mettre en pause", bleuCiel);
    //Serial.println("là");
  }
  
  // pas possible d'arrêter le test s'il on a pas encore acquitté l'erreur en cours
  if (confirmationArretEnCours && !erreur) {
    dessinerEcranConfirmationArret();
  }
  Display.endDraw();
  
  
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
  dessinerBouton(btnBasMilieu,"PRISES ",darkcyan);

  Display.endDraw();
}



void dessinerEcranRecap() {
  ecranActuel = ECRAN_RECAP;
  String choixNombreCycles = String(cyclesAFaire) + " " + "cycle(s)";
  String choixTempo = String(tempo) + " " + "seconde(s)";
  String choixPhotos =  String(photos);
  String choixPrises = choixPrise.option;  
  Display.beginDraw();

  if (autresParametres) {
    Display.stroke(100, 100, 100);
    dessinerBouton(btnHautMilieu,choixPrises,darkcyan);
    dessinerBouton(btnHautDroit,"Modifier", darkcyan);
    dessinerBouton(btnMilieuGauche,"Parametres", darkcyan);
  }
  else {

    Display.background(0x1A1A1A); 
    Display.clear();
     
    
    //Serial.print(choixPhotos);
    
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
    Display.textSize(3);
    Display.text("RECAPITULATIF", 480, 90);

    // bouton pour accéder aux autres paramètres
    dessinerBouton(btnMilieuDroit,"Autres Parametres", darkcyan);
    //bouton gestion des Photos
    dessinerBouton(btnBasDroit,"LANCER LE TEST",darkcyan);
    
  }
  Display.endDraw();

}










void dessinerEcranDebut() {
  ecranActuel = ECRAN_DEBUT;
  static int delai = decompte;
  static int incrementation = 0;
  static int largeurMaxBarre = 640;
  
  static long previousClignotement = 0;
  Display.beginDraw();
  Display.background(0x000000); 
  Display.clear();
  Display.textSize(5);
  Display.text("Debut du test . . .", 80, 120);
  Display.stroke(100, 100, 100);
  Display.noFill();
  Display.rect(80, 240, largeurMaxBarre, 30); // Cadre de la barre
  dessinerBouton(btnHautGauche,"ANNULER", darkcyan);
  //Display.endDraw();
  if (ecranActuel == ECRAN_BASE ) {
    incrementation = 0;
    Serial.println(ecranActuel);
  }
  unsigned long currentMillis = millis();
  if(currentMillis - previousClignotement >= clignotement) {
    //Serial.println("Incrémentation");
    incrementation++;
    //Serial.println(incrementation);
    previousClignotement = currentMillis;
  }
  
  //Display.beginDraw();
  // On calcule la taille de la jauge proportionnellement aux cycles faits
  int largeurJauge = map(incrementation,0, 10, 0, largeurMaxBarre);
  Display.fill(0, 255, 0); // Remplissage en vert
  Display.rect(80, 240, largeurJauge, 30);  // Jauge active 
  //Serial.println("Dans début");
  Display.endDraw();
  // au bout du décompte met en route l'automate
  if(incrementation == 10) {
    finDecompte = 1;
    incrementation = 0;
  }
  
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




void dessinerEcranConfirmationArret () {

  // Fond gris de la Pop-up au centre (Largeur 500, Hauteur 240)
  Display.fill(0x2D2D2D);
  Display.rect(150, 120, 500, 240);

  // Bordure blanche
  Display.stroke(0xFFFFFF);
  Display.rect(150, 120, 500, 240);

  // Message
  Display.textSize(2);
  Display.text("ARRETER LE TEST?", 220, 160);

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




void actualiserCompteur() {
  Display.beginDraw();
  Display.textSize(6);
  String texteCompteur = String(cyclesEffectues) + " / " + String(cyclesAFaire);
  Display.text(texteCompteur.c_str(), 80, 160);
  // BARRE DE PROGRESSION VISUELLE (Le petit plus pour le rapport de stage)
  int largeurMaxBarre = 640;
  // On calcule la taille de la jauge proportionnellement aux cycles faits
  int largeurJauge = map(cyclesEffectues, 0, cyclesAFaire, 0, largeurMaxBarre);
  
  Display.fill(0, 255, 0); // Remplissage en vert
  Display.rect(80, 240, largeurJauge, 30);  // Jauge active
  Display.endDraw();
}




void dessinerEcranPrises () {
  ecranActuel = ECRAN_PRISES;
  Display.beginDraw();
  Display.background(0x000000); 
  Display.clear();
  Display.textSize(6);
  Display.text("Choix de la prise",txtHautGauche.x, txtHautGauche.y);
  Display.stroke(100, 100, 100);
  afficherBoutonRetour();
  dessinerBouton(btnMilieuGauche,"Prise x", darkcyan);
  dessinerBouton(btnPleinCentre,"Prise Avion", darkcyan);
  dessinerBouton(btnMilieuDroit,"Prise y", darkcyan);

  dessinerBouton(btnBasMilieu,"Recap",darkcyan);

  Display.endDraw();
    
}



void dessinerEcranManuel() {
  ecranActuel = ECRAN_MANUEL;
  Display.beginDraw();
  Display.clear();
  Display.textSize(4);
  Display.text("Commmande manuelle",txtHautMilieu.x, txtHautMilieu.y);
  Display.stroke(100, 100, 100);
  //Bouton PLUS à gauche
  Display.fill(0X228B22);
  Display.rect(80, 120, 150, 80);
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("RECULER", 145, 145);

  
  dessinerBouton(btnBasMilieu,"Retour", darkcyan);
  //Bouton MOINS à droite
  Display.fill(0xB22222);  // Rouge
  Display.rect(570, 120, 150, 80);
  Display.stroke(0xFFFFFF);
  Display.textSize(3);
  Display.text("AVANCER", 635, 145);
  Display.endDraw();
}


void gererLeds() {
  switch(actionActuelle) {

    case ETEINT : 
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, HIGH);
      digitalWrite(greenLedPin, HIGH);
      
      break;
    case AVANCE : 
      
//Serial.println(valuePoids);
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, HIGH);
      digitalWrite(greenLedPin, toggleLed);
    
      break;
    case RECULE : 
      //Serial.println(valuePoids);
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, toggleLed);
      digitalWrite(greenLedPin, toggleLed);
      
      break;
    case PAUSE : 
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, LOW);
      digitalWrite(greenLedPin, HIGH);
      break;
    case ERREUR : 
      digitalWrite(redLedPin, LOW);
      digitalWrite(yellowLedPin, HIGH);
      digitalWrite(greenLedPin, HIGH);
      break;
  }
}

void pauseIdle(int pause = dureePause) {
  actionActuelle = IDLE;
  //le relais s'active à l'état bas
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
}
void pauseNormale() {
  actionActuelle = PAUSE;
  //le relais s'active à l'état bas
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
}


void lectureFinDeCourse() {
  //met en 1 si contact
  estEntre = (digitalRead(ILSInPin) == 0);
  estSorti = (digitalRead(ILSOutPin) == 0); 
}

void avancer () {
  actionActuelle = AVANCE;
  digitalWrite(verinOut, LOW);
  digitalWrite(verinIn, HIGH);
}

void reculer () {
  actionActuelle = RECULE;
  digitalWrite(verinIn, LOW);
  digitalWrite(verinOut, HIGH);

}

void effectuerCycle() {
  avancer();
  cycle = 1;
}
// palcer les ILS etc
void cycleManuel () {
  
}
void demarrage() {
  //armement des 2/2
  //Serial.println("das");
  digitalWrite(ev22, LOW);
  pauseIdle();
}

void gestionErreur () {
  actionActuelle = ERREUR;
  erreur = 1;
  digitalWrite(verinOut, HIGH);
  digitalWrite(verinIn, HIGH);
}




void arreter() {
  actionActuelle = ETEINT;
  digitalWrite(ev22, HIGH);
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
  
}
void gererMachine() {
  long unsigned currentMillis = millis();
  if (pauseDeliberee) {
    pauseNormale();
  }
  else if(!automateActif) {
    arreter();
  }
  switch(actionActuelle) {
    case(ETEINT) : 
      // au démarrage

      if(automateActif && demarrer) {
        demarrage();
        break;
      }
      break;
    case(IDLE) : 
      //Serial.println("Dans idle");
      //lectureFinDeCourse();
      //si l'utilisateur demande d'annuler le début du test
      if(demarrer && annulationDebut) {
        demarrer = 0;
        actionActuelle = ETEINT;
        annulationDebut = 0;
        break;
      }
      // fin des cycles à faire, vérifie qu'on est bien à la position de base
      else if (cyclesEffectues == cyclesAFaire && estEntreToggle) {
        automateActif = 0;
        estEntreToggle = 0;
        arreter();
        break;
      }
      
      // si le test a bien commencé, le vérin recule à la position de base si ce n'est pas déjà fait
      else if(demarrer && (currentMillis - previousActionMillis >= 1000)) {
        reculer();
        previousActionMillis = currentMillis;
        break;
      }
      // gère le mode manuel
      else if (modeManuel && !demarrer) {
        
        digitalWrite(verinOut,HIGH);
        digitalWrite(verinIn,HIGH);
        if(avancerManuel && isPressed) {
          actionActuelle = AVANCE;
          digitalWrite(verinOut, LOW);
          digitalWrite(verinIn, HIGH);
          break;
        }
        else if (reculerManuel && isPressed) {
          actionActuelle = RECULE;
          digitalWrite(verinOut, HIGH);
          digitalWrite(verinIn, LOW);
          break;
        }
        break;
      }
      //si le vérin est rentré, on peut démarrer / continuer les n cycles à faire, finit la phase de démarrage si besoin
      else if (estEntreToggle) {
        if(demarrer) {
          demarrer = 0;
          //Serial.println("plus dans démarrage");
        }
        // finit le cycle seul
        else if(cycle) {
          cycle = 0;
          arreter();
          break;
        }
        estEntreToggle = 0;
        //vérifie si on vient pas de débuter
        if (!demarrer &&currentMillis - previousActionMillis >= tempoNormale.cadence ) {
          cyclesEffectues++;
          avancer();
          previousActionMillis = currentMillis;
          break;
        }
      }
      // on regarde l'autre ILS
      else if(estSortiToggle) {
        estSortiToggle = 0;
        if (currentMillis - previousActionMillis >= tempoNormale.cadence ) {
          reculer();
          previousActionMillis = currentMillis;
          break;
        }
        break;
      }
      break;
    case(AVANCE) : 
      // lit les capteurs ILS et lève les flags
      //lectureFinDeCourse();
      // si les temps de désinsertion max ne sont pas respectés, lève une erreur
      if(!demarrer && (currentMillis - previousActionMillis >= dureeDesinsertion)) {
        erreur = 1;
        gestionErreur();
        previousActionMillis = currentMillis;
        break;
      }
      //gère l'avance manuelle, les fin de course sont exclus
      else if(modeManuel) {
        if(!isPressed) {
          actionActuelle = IDLE;
          avancerManuel = 0;
          digitalWrite(verinOut, HIGH);
          digitalWrite(verinIn, HIGH);
          break;
        }
        else {
          digitalWrite(verinOut, LOW);
          digitalWrite(verinIn, HIGH);
          break;
        }  
      }
      else if(estSorti) {
        estSortiToggle = 1;
        pauseIdle();
        previousActionMillis = currentMillis;
        break;
      }
      break;
    case(RECULE) :
      //lectureFinDeCourse();
      if(!demarrer && (currentMillis - previousActionMillis >= dureeDesinsertion)) {       
        erreur = 1;     // lève le flag d'erreur pour l'IHM
        gestionErreur();
        previousActionMillis = currentMillis;
        break;
      }
      //gère l'avance manuelle, les fin de course sont exclus
      else if(modeManuel) {
        if(!isPressed) {
          reculerManuel = 0;
          actionActuelle = IDLE;
          digitalWrite(verinOut, HIGH);
          digitalWrite(verinIn, HIGH);
          break;
        }
        else {
          digitalWrite(verinOut, HIGH);
          digitalWrite(verinIn, LOW);
          break;
        }
      }
      else if(estEntre) {
        estEntreToggle = 1;
        pauseIdle();
        previousActionMillis = currentMillis;
        break;
      }
      break;
    case(ERREUR) : 
      // vérifie si l'acquittement à été fait, met la machine en en pause délibérée
      if(!demanderAcquittement && !erreur) {
        pauseNormale();
        previousActionMillis = currentMillis;
        break;
      }
      break;

    case (PAUSE) :
      if(!pauseForcee || !pauseDeliberee) {
        demarrage();
        break;
      }
      
      break;
      
    
  }
}


void requestReading() {
  while (true) {
    auto result = RPC.call("sensorRead").as<int>();
    RPC.println(String(result));
  }
}

