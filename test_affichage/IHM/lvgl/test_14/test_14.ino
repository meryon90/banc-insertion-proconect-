// Cette version se concentre sur l'écriture en SDRAM, sur la copie et l'écriture sur la clé USB, le remaniement des fonctions minMax et moyenne ainsi que la création d'une fonction de gestion de erreurs
// Ajout du helper pour les message box - la scale ne fonctionne pas 
// SDRAM de (0xC0000000) à (0xC07FFFFF) dont 2 Mo pour l'affichage DSI, donc 6 M0

#include "HX711.h"
#include "lvgl.h"
#include <SDRAM.h>      // 8 Mo pour écrire les les fichiers CSV
#include <Arduino_USBHostMbed5.h>
#include <FATFileSystem.h>    //pour la clé USB
#include "Arduino_H7_Video.h"
#include "Arduino_GigaDisplayTouch.h"
#include <Wire.h>   
#include "RTClib.h"
//permet de pointer directement sur le fichier header de la librairie lvgl
#define LV_CONF_INCLUDE_SIMPLE 

#define TAILLE_MOYENNE 5    // la moyenne glissante se fait sur 5 échantillons
#define TAILLE_BUFFER_SDRAM (1024UL * 1024UL)     //1 Mo la taille du buffer dans la SDRAM
#define CHUNK_SIZE 4096     // taille du buffer d'écriture vers la clé USB
#define CALIBRATION -4361.54      //paramètre de calibration de la scale

#define VALEUR_REF_MIN 500    // valeur de ref pour calculer les mins et les max
// ######créer un pin pour mettre le pin rate du HX711 à 3,3V
//CONSTANTES
const int DELAI_DEBUT = 10000; // secondes avant démarrage
//PINS

//ILS
const int ILSInPin = 26;
const int ILSOutPin = 28;


//LEDS
const int redLedPin = 31;
const int yellowLedPin = 35;
const int greenLedPin = 39;
const int buzzerPin = 27;



//HX711
const int dataPin = 34;
const int clockPin = 38;
const int ratePIn = 36; // ou le mettre au 3,3V


//vérin
const int verinIn = 41; // fil noir, ou relais 1
const int verinOut = 43;    //fil blanc, ou relais 2
const int ev22 = 45;

// AU
const int alimAU = 23;
const int AUPin = 51;

//VARIABLES GLOBALES
long   cyclesAFaire    = 100;
long   cyclesEffectues = 0;
long     nbrAModifier;
unsigned long    decompte        = 0;

int    nbrPhotos       = 0;
int    nbrDonnees      = 0;
int    nbrMoyenne      = 10;
int   nbr_mesures = 0;


// chronos
unsigned long previousActionMillis = 0;

////////////////////////////////////////////
//STRUCTURES
/////////////////////////////////////////////////////


//le code ou le chiffre associé à l'option est là pour faciliter la gestion plus tard dans le test
struct DureePause    { int option; String texte;};
//TODO : faire en sorte que l'on puisse choisir plusieurs options
struct CadencePhotos { int option; String texte; };
struct ErreurTest    { int code;   String raison; };
struct StockagePhotos { int code; String stockage1; String stockage2;};
struct StockageDonnees {int code; String stockage1; String stockage2;};

struct DonneesTest {
  String id;
  long cyclesAFaire;
  long nbrValeurs;
  String TempoPause;
  String CadencePhotos;
  String StockagePhotos;
  String StockageDonnes;
  int borneInfForce;
  int borneSupForce;
  

;};


// code d'erreur 
enum codeErreur {
      ER_AUCUNE,
      ERR_TIMEOUT_AVANCE,
      ERR_TIMEOUT_RECULE,
      ERR_ILS_INCOHERENT,
      ERR_FORCE_HORS_BORNE,
      ERR_SDRAM_PLEINE
};
// le texte correspondanté
const char *texteErreur[] = {"Aucune", "Timeout avance", "Timeout recule", "ILS Incohérent", "Force hors bornes", "SDRAM pleine"};




DonneesTest   TestActuel;
DureePause    choixPause   = {0, "Normale - 1000 ms"};
CadencePhotos choixPhotos  = {0, "A chaque erreur"};
ErreurTest    erreurTest   = {0, "Aucune"};
StockagePhotos choixStockagePhotos = {0, ""};
StockageDonnees choixStockageDonnees = {0, ""};



long choixIntervalleMin = 0.0;
long choixIntervalleMax = 500.0;
String choixPrise         = "Prise Avion";



long   dureeCycle         = 4000; // milli seconde
int dureeInsertion = 2000;
int dureeDesinsertion = 2000;

///SCALE


// la formule prévue est masse = get_scale() * raw + get_tare()

//calibrer avec un poids comparable aux tests


//buffers pour les moyennes glissantes, celui pour l'écriture sera déclaré plus bas, après l'initialisation de l'écran

long *moyenneGlissanteInsertion = (long*)malloc(TAILLE_MOYENNE*sizeof(long));   //tableaux stockés dans la SRAM, pas enregistrés dans la SDRAM pour le fichier CSV
long *moyenneGlissanteDesinsertion = (long*)malloc(TAILLE_MOYENNE*sizeof(long));
// valeur raw donnée par le capteur
long valeurCapteur        = 0.0;
long force = 0;  // pour afficher le capteur
/*
// lecture raw pour la SDRAM plus rapide, sans unité 
long valeurInsertion = 0;
long valeurDesinsertion = 0;
//valeurs à afficher à l'écran, peut être, en Newton
long forceMaxCycleInsertion = 0;
long forceMinCycleDesInsertion = 0;
*/

/*
//max, min et moyenne du test pour afficher à l'écran, en Newton
//sans unité pour la rapidité de calcul
long valeurMaxTestInsertion = 0;
long valeurMaxTestDesinsertion = 0;
long valeurMinTestInsertion = 0;
long valeurMinTestDesinsertion = 0;
*/


//moyenne
long valeurMoyenneTestInsertion = 0;
long valeurMoyenneTestDesinsertion = 0;
// buffer à alimenter pour calculer la moyenne
long totalMoyenneInsertion;
long totalMoyenneDesinsertion;

//en Newton pour afficher
long forceMaxTestInsertion = 0;
long forceMaxTestDesinsertion = 0;
long forceMinTestInsertion = VALEUR_REF_MIN;
long forceMinTestDesinsertion = VALEUR_REF_MIN;

unsigned long intervalleToggle = 500;

//
long forceInsertion = 0;
long forceDesinsertion = 0;
//moyenne
long forceMoyenneTestInsertion = 0;
long forceMoyenneTestDesinsertion = 0;
//cycles pendant lesquels les pics ont été atteints

int cycleMaxInsertion;
int cycleMaxDesinsertion;
int cycleMinInsertion;
int cycleMinDesinsertion;


//date 

int jour; 
int mois;
int annee;
String fichierCSV = "";


// fichier
FILE* f;

//flags pour les rafraîchissements et calculer les valeurs en Newton

bool flagMaxIns = 0;
bool flagMinIns = 0;

bool flagMaxDes = 0;
bool flagMinDes = 0;

bool flagClavierNum = 0;
bool flagModifierCycles = 0;
bool flagModifierBorneInf = 0;
bool flagModifierBorneSup = 0;
bool flagModifierPause = 0;
//scale 
bool flagTarer = 0;
bool flagDemandeTarer = 0;

//début du décompte 
bool flagDebutChrono = 0;
bool flagChrono = 0;

bool flagCreerSDRAM = 0;
bool flagErreurSDRAM = 0;


//
bool flagDemandeAnnulation = 0;
bool flagFinTest = 0;
bool modeManuel = 0;
bool cycleUnique = 0;
bool avanceManuelle = 0;

// marge d'erreur
long epsErreur = 0;

bool flagMessage = 0;

bool   flagAutomateActif   = false;
bool   pauseDeliberee  = false;


bool flagErreur = 0;
bool demanderAcquittement = 0;
// au début, le vérin recule à la position de base
bool demarrer = 0;
// notifier de la fin de cycle et démarrer les process d'écriture
bool flagFinCycle = 0;


//USB
bool flagTransfertUSB = 0;

//fichier CSV
bool flagFinEcriture = 0;

//pour le clignotement des leds
bool toggleLed = 0;
unsigned long previousToggleLed = 0;
//ILS - Passe à 1 si détecté,

volatile bool estEntreStable = 0;
volatile bool estSortiStable = 0;

// buffer SDRAM
char *bufferMesures = nullptr;       // buffer stocké en SDRAM
size_t sdramLen = 0;  // taille de ce qu'il y a en SDRAM dans le buffer
//TODO : remettre à 0 à la fin du test et effacer le buffer mesures
static uint8_t chunk[CHUNK_SIZE];     // buffer pour SDRAM -> USB



//chronos
unsigned long debutChrono;





// ── COULEURS ─────────────────────────────────────────────────────
// Initialisées dans setup() après lv_init()
lv_color_t blanc_casse;
lv_color_t bleu_fonce;
lv_color_t bleu_ciel;
lv_color_t rouge_err;
lv_color_t vert_ok;
lv_color_t gris_clair;

// ── HARDWARE ─────────────────────────────────────────────────────
Arduino_H7_Video         Display(800, 480, GigaDisplayShield);
Arduino_GigaDisplayTouch touch;

USBHostMSD  msd;
mbed::FATFileSystem usb("usb");     

//////////////////////////////////////
// POINTEURS ÉCRANS 
///////////////////////////////////
lv_obj_t *scr_menu;
lv_obj_t *scr_cycles;
lv_obj_t *scr_parametres;
lv_obj_t *scr_parametres_cycle;
lv_obj_t *scr_parametres_donnees;
lv_obj_t *scr_tare; 
lv_obj_t *scr_debut;
lv_obj_t *scr_fonctionnement;
lv_obj_t *scr_photos;
lv_obj_t *scr_donnees;
lv_obj_t *scr_erreur;
lv_obj_t *scr_donnees_live;
lv_obj_t *scr_fin_test;


///////////////////////////////////
// POINTEURS WIDGETS DYNAMIQUES — mis à jour dans mettreAJourAffichage()
///////////////////////////////////

// Récapitulatif paramètres
lv_obj_t *lbl_recap_cycles;
lv_obj_t *lbl_recap_pause;
lv_obj_t *lbl_recap_photos;
lv_obj_t *lbl_recap_force;
lv_obj_t *lbl_s_photos;
lv_obj_t *lbl_s_donnees;

// Paramètres cycle
lv_obj_t *lbl_cycles_valeur;
lv_obj_t *lbl_pause_valeur;

// Paramètres force
lv_obj_t *lbl_val_min;
lv_obj_t *lbl_val_max;


// Tare
lv_obj_t *lbl_force_tare;

// Début (décompte)
lv_obj_t *barre_decompte;
lv_obj_t *lbl_decompte;

// Fonctionnement
lv_obj_t *lbl_compteur;
lv_obj_t *barre_progression;
lv_obj_t *lbl_temps_restant;
lv_obj_t *lbl_btn_pause;

// Données live
//les labels pour l'affichage
lv_obj_t *lbl_force_max_test_insertion;
lv_obj_t *lbl_force_max_test_desinsertion;
lv_obj_t *lbl_force_min_test_insertion;
lv_obj_t *lbl_force_min_test_desinsertion;
lv_obj_t *lbl_moyenne_insertion;
lv_obj_t *lbl_moyenne_desinsertion;

// le cycle dans lequel le pic a été atteint
lv_obj_t *lbl_cycle_max_insertion;
lv_obj_t *lbl_cycle_max_desinsertion;

lv_obj_t *lbl_cycle_min_insertion;
lv_obj_t *lbl_cycle_min_desinsertion;

//clavier numérique
lv_obj_t *lbl_titre_clavier;
lv_obj_t *lbl_variable_modifiee;
// Erreur
lv_obj_t *lbl_raison_erreur;




// variables globales pour les callbacks
lv_obj_t *clavier;
//pour le reste des paramètres
lv_obj_t *tuile_soeur;     //tuile soeur à celle du clavier dans le callback de la fonction qui créee le clavier numérique
lv_obj_t *zone;     //tuile soeur à celle du clavier dans le callback de la fonction parametres
lv_obj_t *zone_clavier; //même chose
// pour la fenêtre de confirmation
lv_obj_t *mbox;
static const char *options[] = {"OUI", "NON", ""};


//stockage 

lv_obj_t *cb_photos_serveur;
lv_obj_t *cb_photos_usb;
lv_obj_t *cb_donnees_serveur;
lv_obj_t *cb_donnees_usb;


//donnéees
lv_obj_t *lbl_message_detecte;
lv_obj_t *lbl_message_non_detecte;
lv_obj_t *lbl_message_succes_telecharge;
lv_obj_t *lbl_message_erreur_telecharge;
//styles

static lv_style_t style_checkbox;
static lv_style_t style_clignotant;
static lv_style_t style_titre1;
static lv_style_t style_sous_titre;





//tableaux
static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};

static lv_coord_t col_dsc_special[] = {220, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
static lv_coord_t row_dsc_special[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};


static const int ms_pause [] = {1000, 1000, 2000, 5000};

// ── Prototypes ───────────────────────────────────────────────────
void creer_scr_menu();
void creer_scr_cycles();
void creer_scr_parametres();
void creer_scr_parametres_cycle();
void creer_scr_parametres_donnees();
void creer_scr_tare();
void creer_scr_debut();
void creer_scr_fonctionnement();
void creer_scr_photos();
void creer_scr_donnees();
void creer_scr_erreur();
void creer_scr_donnees_live();
void creer_scr_donnees_live();
void creer_scr_fin_test();
void mettreAJourAffichage();
lv_obj_t *creer_grille_2x2(lv_obj_t **ptr_scr);
lv_obj_t *creer_tuile_btn(lv_obj_t *parent, int col, int row, const char *texte, lv_color_t couleur);
lv_obj_t *creer_zone_flex_colonne(lv_obj_t *parent, int col, int row, int col_span, int row_span);
void afficherMsg(const char *titre, const char *texte, uint32_t dureeMs = 3000);
void ILSOut();
void ILSIn();
void tarer();
void gererValeurs();
void gererMoyenneTest();
void gererMinMaxTest();
bool initialiserSDRAM();
bool creerCSVDRAM();
void ecrireCSVDRAM();
void calculerMoyenneTest();
bool monterUSB();
bool creerCSVUSB();
bool ecrireCSVUSB();
bool verifierFichierCSV();
bool placeSuffisante ();

//Machine
void gererLeds();
void pauseIdle ();
void avancer ();
void reculer();
void effectuerCycle();
void cycleManuel();
void demarrage();
void gestionErreur();
void arreter();
void gererMachine();
void ILSIn();
void ILSOut();
void changerEtat();

// ETATS MACHINES


enum etatsMachine {
  ETEINT,
  AVANCE,
  RECULE,
  PAUSE,
  IDLE,
  ERREUR
};

etatsMachine actionActuelle;
etatsMachine actionPrecedente;
// ════════════════════════════════════════════════════════════════
// SETUP — initialisation unique
// ════════════════════════════════════════════════════════════════


// Création des objets 
//scale
HX711 scale;

//date
RTC_DS3231 rtc;



void setup() {
  Serial.begin(115200);

  Display.begin();
  

  // on démarre l'initialisation du capteur de force
  scale.begin(dataPin,clockPin);
    
  
  touch.begin();
  // config des pins
  pinMode(verinIn, OUTPUT);
  pinMode(verinOut, OUTPUT);
  pinMode(ev22, OUTPUT);
  pinMode(ILSInPin, INPUT);
  pinMode(ILSOutPin, INPUT);
  pinMode(redLedPin, OUTPUT);
  pinMode(yellowLedPin, OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);


  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
  digitalWrite(e22, HIGH);
  digitalWrite(redLedPin, HIGH);
  digitalWrite(yellowLedPin, HIGH);
  digitalWrite(greenLedPin, HIGH);
  
  
  


  // Couleurs — après lv_init()
  blanc_casse = lv_color_hex(0xF5F5F0);
  bleu_fonce  = lv_color_hex(0x1A55FF);
  bleu_ciel   = lv_color_hex(0x2C6FBB);
  rouge_err   = lv_color_hex(0xD32F2F);
  vert_ok     = lv_color_hex(0x388E3C);
  gris_clair  = lv_color_hex(0xCEFBFF);

  // ── Création unique de tous les écrans ──────────────────────
  creer_scr_menu();
  

  creer_scr_cycles();
  

  creer_scr_parametres();
  

  creer_scr_parametres_cycle();
  

  creer_scr_parametres_donnees();
  

  creer_scr_tare();
  

  creer_scr_debut();
  

  creer_scr_fonctionnement();
  

  creer_scr_photos();
  

  creer_scr_donnees();
  

  creer_scr_erreur();
  

  creer_scr_donnees_live();
  

  creer_scr_fin_test();
  

  

  // etat Machine
  actionActuelle = ETEINT;

  //ISR des capteurs de fin de course
  attachInterrupt(digitalPinToInterrupt(ILSInPin),ILSIn,RISING);
  attachInterrupt(digitalPinToInterrupt(ILSOutPin),ILSOut,RISING);
 


  if (!scale.is_ready()) {

    afficherMsg("Scale","Calibration de la scale");
  }
  //on applique le paramètre de calibration
  scale.set_scale(CALIBRATION);
  //Initialisation RTC - non bloquant
  if(!rtc.begin()) {
    afficherMsg("RTC","Initialisation de la RTC");
  }
  
  // on définit la date par rapport à l'éxécution du programme
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  DateTime now = rtc.now();
  // buffer pour rajouter les zeros devant les chiffres
  char buf [24];
  snprintf(buf,sizeof(buf), "%02d_%02d_%02d_%04d",
            now.hour(), now.day(), now.month(), now.year());
  //pour l'instant on le met ici
  TestActuel.id = buf;
  fichierCSV = "/usb/"+TestActuel.id+".csv";
  //jour, mois, année

  
  
  //Initialisation de la SDRAM
  if(!SDRAM.begin()) {
    afficherMsg("SDRAM", "Initialisation de la SDRAM");
  }
  
  // TODO : peut- être le mettre en bloquant
  lv_scr_load(scr_menu);
  
  //### faire un message d'erreur sur l'écran
  
}








void loop() {
  // Serial.print(actionActuelle);
  // Serial.print("  ");
  // Serial.println(demarrer);
  //Serial.println(actionActuelle);
  // Serial.println(digitalRead(ILSInPin));
  // Serial.print(digitalRead(yellowLedPin));
  // Serial.println(digitalRead(greenLedPin));
  
  static unsigned long dernierLVGL  = 0;
  static unsigned long dernierUI    = 0;
  unsigned long        maintenant   = millis();
  //on affiche l'écran d'erreur
  
  if (maintenant - dernierUI >= 200) {
    mettreAJourAffichage();
    //
    dernierUI = maintenant;
  }
  //si l'écran taré est demandé ou si l'automate est actif
  if(scale.is_ready()) {
    if(flagTarer || flagAutomateActif) {
      force = scale.get_units();  
      if(flagDemandeTarer) {
        tarer();
        flagDemandeTarer = 0;
      }
    }
  }
  
  
  // LVGL — toutes les 5ms sans bloquer
  if (maintenant - dernierLVGL >= 5) {
    lv_timer_handler();
    dernierLVGL = maintenant;
  }
  // quand on lance le décompte de début de test
 
  //fonctionnement normal de la machine (hors démarrage ou redémarrage)
  if(flagAutomateActif && !demarrer) {
    //on prend le max de la force sur le cycle
    gererValeurs();
    if(flagFinCycle) {
      gererMoyenneTest();
      calculerMoyenneTest();
      gererMinMaxTest();
      //on écrit dans la SDRAM la ligne 
      ecrireCSVDRAM();    
      flagFinCycle = 0;
    }
  }
  // On commence la séquence de transfert des données à la clé USB
  if(flagTransfertUSB) {      // le flag va rester tant que le transfert USB n'est pas terminé
    flagTransfertUSB = 0;
    if(monterUSB()) {      //si la détection de la clé ainsi que son montage est réussi
      // on crée le fichier CSV dans la clé
      if(creerCSVUSB() && ecrireCSVUSB() && verifierFichierCSV()) {
        ;
      } 
      //on ferme le fichier
      fclose(f);
      // on démonte la clé
      usb.unmount();
      afficherMsg("USB", "Veuillez retirer la clé");
    }  
    Serial.println("USb fini");
  }
  
  if(flagDemandeAnnulation) {
    // on remet le pointeur à 0
    if (bufferMesures) {
      SDRAM.free(bufferMesures);
      bufferMesures = nullptr;
    }
    sdramLen = 0;
  
  }
  //début du chrono avant celui du test
  else if(flagDebutChrono) {
    // on met à jour les données du test actuel 
    cyclesEffectues = 0;
    forceMaxTestInsertion = 0;
    forceMinTestInsertion = 0;
    forceMoyenneTestInsertion = 0;
    forceMoyenneTestDesinsertion = 0;
    cycleMaxInsertion = 0;
    cycleMaxDesinsertion = 0;
    cycleMinInsertion = 0;
    cycleMinDesinsertion = 0;
    
    
    erreurTest.code = 0;
    erreurTest.raison = "Aucune";
    TestActuel.cyclesAFaire   = cyclesAFaire;
    TestActuel.TempoPause     = choixPause.texte;
    TestActuel.borneInfForce  = choixIntervalleMin;
    TestActuel.borneSupForce  = choixIntervalleMax;
    bool ok = true;
    // s'il 1Mo ne suffisent pas
    if(!placeSuffisante()) {
      char msg[64];
      afficherMsg("Mémoire", "Pas assez de place allouée en SDRAM");
      // on affiche la place restante
      // TODO : gérer la concatenation avec snprintf ou wathevs
      snprintf(msg, sizeof(msg), "Disponible : %lu octets", (unsigned long)placeRestante());
      afficherMsg("Mémoire", msg);
      ok = false;
    }
    else {
      // si le buffer est rempli, on le vide pour éviter les fuites
      if(bufferMesures != nullptr) {
        // on remet l'offset du pointeur à 0
        sdramLen = 0;
        SDRAM.free(bufferMesures);
        bufferMesures = nullptr;
      }
      // on lance l'allocation de la SDRAM
      if(!initialiserSDRAM()) {
        afficherMsg("SDRAM", "Allocation SDRAM impossible- Vérifier l'espace restant");
        // on crée l'entête
        ok = false;
      }
      else if (!creerCSVDRAM()) {
        ok = false;
      }
    }
    if(!ok) {
      // si un des tests a échoué on revient à l'écran de paramètres et on refait le test
      flagChrono = 0;
      lv_scr_load(scr_parametres);
    }
    flagDebutChrono = 0;

  }
    
  
  gererMachine();
  if(flagErreur) {
    // on affiche la raison de l'erreur
    lv_label_set_text_fmt(lbl_raison_erreur, "%s\n", erreurTest.raison.c_str());
    lv_scr_load(scr_erreur);
  }
  if(flagAutomateActif) {
    if(maintenant - previousToggleLed >= intervalleToggle) {
      toggleLed = !toggleLed;
      previousToggleLed = maintenant;

    }
    gererLeds();
  }
  
  if(flagFinTest) {
    //TODO : tout remettre à 0
    // On load l'écran de fin
    lv_scr_load_anim(scr_fin_test, LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
    flagFinTest = 0;
    
  }
 
  
}

////////////////////////
//MISE A JOUR DES WIDGETS
/////////////////////
void mettreAJourAffichage() {
  long unsigned maintenant = millis();
  
  lv_obj_t *scr_actif = lv_scr_act();

  if (scr_actif == scr_fonctionnement) {
    lv_label_set_text_fmt(lbl_compteur, "%ld / %ld", cyclesEffectues, cyclesAFaire);
    if (cyclesAFaire > 0)
      lv_bar_set_value(barre_progression,
                       (int)map(cyclesEffectues, 0, cyclesAFaire, 0, 100),
                       LV_ANIM_ON);
    long sec = (cyclesAFaire - cyclesEffectues) * dureeCycle;
    lv_label_set_text_fmt(lbl_temps_restant, "Temps restant : ~%ld s", sec);
  }

  if (scr_actif == scr_tare) {
    lv_label_set_text_fmt(lbl_force_tare, "%ld N", force);
  }

  if (scr_actif == scr_debut) {
    if(flagChrono) {
      debutChrono= maintenant;
      flagChrono = 0;
    }
    
    decompte = maintenant- debutChrono;
    long decompte_valeur = DELAI_DEBUT - decompte;
    decompte_valeur /= 1000;
    
    lv_bar_set_value(barre_decompte, decompte, LV_ANIM_ON);
    lv_label_set_text_fmt(lbl_decompte, "Démarrage dans %ld s...", decompte_valeur );
    if (maintenant - debutChrono >= DELAI_DEBUT) {
      flagChrono = 0;
      flagAutomateActif = true;
      demarrer = 1;
      Serial.print("debut");
      lv_scr_load_anim(scr_fonctionnement, LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
    }
  }

  if (scr_actif == scr_parametres) {
    lv_label_set_text_fmt(lbl_recap_cycles, "Nombre de cycles :\n %ld", cyclesAFaire);
    lv_label_set_text_fmt(lbl_recap_pause,  "Durée des pauses :\n %s",  choixPause.texte.c_str());
    lv_label_set_text_fmt(lbl_recap_photos, "Cadence des photos :\n %s", choixPhotos.texte.c_str());
    lv_label_set_text_fmt(lbl_recap_force,
                          "Intervalle de force :\n %ld N — %ld N",
                          choixIntervalleMin, choixIntervalleMax);

    lv_label_set_text_fmt(lbl_s_photos, "Photos : %s + %s", choixStockagePhotos.stockage1.c_str(),choixStockagePhotos.stockage2.c_str());
    lv_label_set_text_fmt(lbl_s_donnees, "Données : %s + %s", choixStockageDonnees.stockage1.c_str(),choixStockageDonnees.stockage2.c_str());    
  }

  
  if (scr_actif == scr_donnees_live) {
    
    //max
    lv_label_set_text_fmt(lbl_force_max_test_insertion, "Insertion : %ld N", forceMaxTestInsertion);
    lv_label_set_text_fmt(lbl_force_max_test_desinsertion, "Desinsertion : %ld N", forceMaxTestDesinsertion);
    // au cycle
    lv_label_set_text_fmt(lbl_cycle_max_insertion, " Au cycle :  %d ",  cycleMaxInsertion);
    lv_label_set_text_fmt(lbl_cycle_max_desinsertion, "Au cycle : %d",  cycleMaxDesinsertion);
    
    //min
    lv_label_set_text_fmt(lbl_force_min_test_insertion, "Insertion : %ld",  forceMinTestInsertion);
    lv_label_set_text_fmt(lbl_force_min_test_desinsertion, "Desinsertion : %ld",  forceMinTestDesinsertion);
    //au cycle
    lv_label_set_text_fmt(lbl_cycle_min_insertion, " Au cycle : %d",  cycleMinInsertion);
    lv_label_set_text_fmt(lbl_cycle_min_desinsertion, "Au cycle :  %d",  cycleMinDesinsertion);
    //moyenne
    lv_label_set_text_fmt(lbl_moyenne_insertion,   "Insertion : %ld N", forceMoyenneTestInsertion);
    lv_label_set_text_fmt(lbl_moyenne_desinsertion,   "Desinsertion : %ld N", forceMoyenneTestDesinsertion);  
  }
  else if (scr_actif == scr_parametres_cycle) {
    lv_label_set_text_fmt(lbl_cycles_valeur, "%ld", cyclesAFaire);    
    lv_label_set_text_fmt(lbl_pause_valeur,  "%s",  choixPause.texte.c_str());
    
    lv_label_set_text_fmt(lbl_val_min, "%ld N", choixIntervalleMin);
    lv_label_set_text_fmt(lbl_val_max, "%ld N", choixIntervalleMax);

    //si on est dans le clavier numérique 
    if(flagClavierNum) {

      if(flagModifierCycles) {
        lv_label_set_text_fmt(lbl_variable_modifiee,"%ld", nbrAModifier);
      }
      else if (flagModifierBorneInf) {
        lv_label_set_text_fmt(lbl_variable_modifiee,"%ld", nbrAModifier);
      }
      else if (flagModifierBorneSup) {
        lv_label_set_text_fmt(lbl_variable_modifiee,"%ld", nbrAModifier);
      }
      else if(flagModifierPause) {
        lv_label_set_text_fmt(lbl_variable_modifiee, "%ld", nbrAModifier);
      }
    }
  }
  else if(scr_actif == scr_fonctionnement) {

    if(flagErreur) {
      // on affiche la raison de l'erreur
      lv_label_set_text_fmt(lbl_raison_erreur, "%s\n", erreurTest.raison.c_str());
      lv_scr_load(scr_erreur);
    }
    if(pauseDeliberee) {
      lv_label_set_text(lbl_btn_pause,"REPRENDRE");
    }
  }

  else if(scr_actif == scr_donnees) {
    
  }
  
}


// ════════════════════════════════════════════════════════════════
// HELPERS — évite la répétition
// ════════════════════════════════════════════════════════════════

// Crée un écran vierge en grille 2×2, le stocke dans *ptr_scr
lv_obj_t *creer_grille_2x2(lv_obj_t **ptr_scr) {
  
  lv_obj_t *scr = lv_obj_create(NULL);
  lv_obj_set_size(scr, 800, 480);
  lv_obj_set_scroll_dir(scr, LV_DIR_NONE);
  lv_obj_set_style_bg_color(scr, blanc_casse, 0);
  lv_obj_set_layout(scr, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr, col_dsc, row_dsc);
  lv_obj_set_style_pad_all(scr, 8, 0);
  lv_obj_set_style_pad_gap(scr, 8, 0);
  *ptr_scr = scr;
  return scr;
}

// Crée un bouton stylisé dans une cellule de grille
lv_obj_t *creer_tuile_btn(lv_obj_t *parent, int col, int row,
                           const char *texte, lv_color_t couleur) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_grid_cell(btn,
    LV_GRID_ALIGN_STRETCH, col, 1,
    LV_GRID_ALIGN_STRETCH, row, 1);
  lv_obj_set_style_bg_color(btn, couleur, LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(btn, lv_color_darken(couleur, LV_OPA_20), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn, 12, 0);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, texte);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(lbl);
  return btn;
}

// Crée un conteneur flex colonne scrollable dans une cellule grille
lv_obj_t *creer_zone_flex_colonne(lv_obj_t *parent,
                                   int col, int row,
                                   int col_span, int row_span) {
  lv_obj_t *zone = lv_obj_create(parent);
  lv_obj_set_grid_cell(zone,
    LV_GRID_ALIGN_STRETCH, col, col_span,
    LV_GRID_ALIGN_STRETCH, row, row_span);
  lv_obj_set_layout(zone, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(zone, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(zone,
    LV_FLEX_ALIGN_START,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(zone, 14, 0);
  lv_obj_set_style_pad_all(zone, 10, 0);
  lv_obj_set_scroll_dir(zone, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(zone, LV_SCROLLBAR_MODE_AUTO);
  return zone;
}


lv_obj_t *creer_clavier_num(lv_obj_t *tuile_parent) {

        
  //faire un flag pour afficher ou non le clavier dans les callbacks
  // Disposition des touches
  static const char *touches_clavier[] = {
    "1", "2", "3", "\n",
    "4", "5", "6", "\n",
    "7", "8", "9", "\n",
    "+10", "0", "-10", "\n",
    LV_SYMBOL_BACKSPACE, "OK", ""
  };
  lbl_titre_clavier = lv_label_create(tuile_parent);

  if(flagModifierCycles) {
    lv_label_set_text( lbl_titre_clavier, "Cycles à faire");
  }
  else if(flagModifierBorneInf) {
    lv_label_set_text(lbl_titre_clavier, "Borne inférieure de force");
  }
  else if(flagModifierBorneSup) {
    lv_label_set_text(lbl_titre_clavier, "Borne supérieure de force");
  }
  else if(flagModifierPause) {
    lv_label_set_text(lbl_titre_clavier, "Pause (en ms)");
  }
  //label pour le chiffre
  lbl_variable_modifiee = lv_label_create(tuile_parent);
  

  clavier = lv_btnmatrix_create(tuile_parent);
  lv_btnmatrix_set_map(clavier, touches_clavier);
  lv_obj_center(clavier);
  lv_obj_set_size(clavier, 580, 380);   // on laisse de la marge pour le titre

  lv_obj_add_event_cb(clavier, [](lv_event_t *e) {
    
    lv_obj_t *bm = lv_event_get_target(e);    // prend les "coordonnées" de l'appui
    uint16_t idx = lv_btnmatrix_get_selected_btn(bm);    //fait correspondre l'appui avec le bouton sur l'écran pour l'affichage 
    const char *txt = lv_btnmatrix_get_btn_text(bm, idx);    //fait correspondre l'appui avec le texte du bouton, son identificateur

    if(strcmp(txt, LV_SYMBOL_BACKSPACE) == 0) { // permet de lier le bouton à son "action"
      nbrAModifier /=10;
    }
    else if(strcmp(txt,"+10") == 0) {
      nbrAModifier += 10;
    }
    else if(strcmp(txt,"-10") == 0) {
      nbrAModifier = max(0, nbrAModifier - 10);
    }
    else if(strcmp(txt,"OK") == 0) {
      //ici on remet la valeur globale modifiée à la variable correpondante
      if(flagModifierCycles) {
        cyclesAFaire = nbrAModifier;
      }
      else if(flagModifierBorneInf) {
        choixIntervalleMin = nbrAModifier;
      }
      else if(flagModifierBorneSup) {
        choixIntervalleMax = nbrAModifier;
      }
      else if(flagModifierPause) {
        choixPause.option = nbrAModifier;   // en ms
        choixPause. texte = String(nbrAModifier) + "ms";
      }
      //on remet les flags à 0 pour cacher le clavier - cf fonction parametres_cycle
      flagClavierNum = 0;
      flagModifierCycles = 0;
      flagModifierBorneInf = 0;
      flagModifierBorneSup = 0;
      flagModifierPause = 0;
      //cache effectivement le clavier 
      lv_obj_add_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN); 
      //affiche de nouveau les autres paramètres 
      lv_obj_clear_flag(tuile_soeur, LV_OBJ_FLAG_HIDDEN);
       
    }
    else {
      nbrAModifier = nbrAModifier * 10 + atoi(txt);
    }
  }, LV_EVENT_VALUE_CHANGED, NULL);

  return clavier;
}



// message box
void afficherMsg(const char *titre, const char *texte, uint32_t dureeMs) {
  // Un message est déjà affiché
  if (flagMessage) return;

  flagMessage = true;

  lv_obj_t *m = lv_msgbox_create(
    NULL, titre, texte, NULL, dureeMs == 0
  );

  lv_obj_center(m);

  // Libérer le verrou à la fermeture, automatique ou manuelle
  lv_obj_add_event_cb(m, [](lv_event_t *e) {
    flagMessage = false;
  }, LV_EVENT_DELETE, NULL);
  
    if (dureeMs > 0) {
    lv_timer_t *t = lv_timer_create([](lv_timer_t *t) {
      lv_obj_t *box = (lv_obj_t *)t->user_data;
      if (lv_obj_is_valid(box)) lv_msgbox_close(box);
      flagMessage = 0;
    }, dureeMs, m);
    lv_timer_set_repeat_count(t, 1);   // le timer se supprime tout seul
    }
  
  
}
  
// ════════════════════════════════════════════════════════════════
// CRÉATION DES ÉCRANS
// ════════════════════════════════════════════════════════════════

void creer_scr_menu() {
  creer_grille_2x2(&scr_menu);

  lv_obj_t *tuile;

  tuile = creer_tuile_btn(scr_menu, 0, 0, "LANCER DES TESTS", bleu_fonce);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    lv_scr_load_anim(scr_cycles, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  tuile = creer_tuile_btn(scr_menu, 1, 0, "PHOTOS", bleu_ciel);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    lv_scr_load_anim(scr_photos, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Tuile vide
  creer_tuile_btn(scr_menu, 0, 1, "", gris_clair);

  tuile = creer_tuile_btn(scr_menu, 1, 1, "DONNÉES", bleu_ciel);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    lv_scr_load_anim(scr_donnees, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);
}




// ── CHOIX DE CYCLE ───────────────────────────────────────────────
void creer_scr_cycles() {
  creer_grille_2x2(&scr_cycles);

  lv_obj_t *tuile;

  tuile = creer_tuile_btn(scr_cycles, 0, 0, "TEST COMPLET", bleu_fonce);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  tuile = creer_tuile_btn(scr_cycles, 1, 0, "CYCLE UNIQUE", bleu_ciel);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  tuile = creer_tuile_btn(scr_cycles, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    lv_scr_load_anim(scr_menu, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  tuile = creer_tuile_btn(scr_cycles, 1, 1, "CYCLE MANUEL", bleu_ciel);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
      modeManuel = 1;
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);
}

// ── RÉCAPITULATIF DES PARAMÈTRES ─────────────────────────────────
void creer_scr_parametres() {
  creer_grille_2x2(&scr_parametres);

  lv_obj_t *tuile;

  // Haut gauche — TARER
  tuile = creer_tuile_btn(scr_parametres, 0, 0, "TARER PUIS LANCER", vert_ok);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    flagTarer = 1;
    lv_scr_load_anim(scr_tare, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas gauche — RETOUR
  tuile = creer_tuile_btn(scr_parametres, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(tuile , [](lv_event_t *e) {
    lv_scr_load_anim(scr_cycles, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Haut droite — récap paramètres cycle (scrollable, dynamique)
  lv_obj_t *zone_cycle = creer_zone_flex_colonne(scr_parametres, 1, 0, 1, 1);
  lv_obj_set_style_bg_color(zone_cycle, bleu_ciel, 0);

  lv_obj_t *titre_c = lv_label_create(zone_cycle);
  lv_label_set_text(titre_c, "PARAMÈTRES DE CYCLE");  
  lv_obj_set_style_text_color(titre_c, lv_color_white(), 0);

  lbl_recap_cycles = lv_label_create(zone_cycle);
  lv_label_set_text_fmt(lbl_recap_cycles, "Cycles :\n %ld", cyclesAFaire);
  lv_obj_set_style_text_color(lbl_recap_cycles, lv_color_white(), 0);

  lbl_recap_pause = lv_label_create(zone_cycle);
  lv_label_set_text_fmt(lbl_recap_pause, "Pause :\n %s", choixPause.texte.c_str());
  lv_obj_set_style_text_color(lbl_recap_pause, lv_color_white(), 0);

  lbl_recap_photos = lv_label_create(zone_cycle);
  lv_label_set_text_fmt(lbl_recap_photos, "Photos : %s\n ", choixPhotos.texte.c_str());
  lv_obj_set_style_text_color(lbl_recap_photos, lv_color_white(), 0);

  lbl_recap_force = lv_label_create(zone_cycle);
  lv_label_set_text_fmt(lbl_recap_force,
    "Force :\n %ld N — %ld N", choixIntervalleMin, choixIntervalleMax);
  lv_obj_set_style_text_color(lbl_recap_force, lv_color_white(), 0);

  // Appui sur la zone → ouvre l'écran de modification
  lv_obj_add_flag(zone_cycle, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(zone_cycle, [](lv_event_t *e) {
    lv_scr_load_anim(scr_parametres_cycle, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — récap paramètres données (scrollable, dynamique)
  lv_obj_t *zone_donnees = creer_zone_flex_colonne(scr_parametres, 1, 1, 1, 1);
  lv_obj_set_style_bg_color(zone_donnees, bleu_ciel, 0);

  lv_obj_t *titre_d = lv_label_create(zone_donnees);
  lv_label_set_text(titre_d, "STOCKAGE");
  lv_obj_set_style_text_color(titre_d, lv_color_white(), 0);

  lbl_s_photos = lv_label_create(zone_donnees);
  lv_label_set_text_fmt(lbl_s_photos, "Photos : %s + %s",choixStockagePhotos.stockage1.c_str(),choixStockagePhotos.stockage2.c_str());
  lv_obj_set_style_text_color(lbl_s_photos, lv_color_white(), 0);

  lbl_s_donnees = lv_label_create(zone_donnees);
  lv_label_set_text_fmt(lbl_s_donnees, "Données : %s + %s", choixStockageDonnees.stockage1.c_str(),choixStockageDonnees.stockage2.c_str());
  lv_obj_set_style_text_color(lbl_s_donnees, lv_color_white(), 0);

  lv_obj_add_flag(zone_donnees, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(zone_donnees, [](lv_event_t *e) {
    lv_scr_load_anim(scr_parametres_donnees, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);
}

// ── PARAMÈTRES DE CYCLE (édition) ────────────────────────────────
void creer_scr_parametres_cycle() {
  scr_parametres_cycle = lv_obj_create(NULL);
  lv_obj_set_size(scr_parametres_cycle, 800, 480);
  lv_obj_set_scroll_dir(scr_parametres_cycle, LV_DIR_NONE);
  lv_obj_set_style_bg_color(scr_parametres_cycle, blanc_casse, 0);

  
  lv_obj_set_layout(scr_parametres_cycle, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_parametres_cycle, col_dsc_special, row_dsc_special);
  lv_obj_set_style_pad_all(scr_parametres_cycle, 8, 0);
  lv_obj_set_style_pad_gap(scr_parametres_cycle, 8, 0);

  // Zone scrollable droite — occupe 2 rows
  zone = creer_zone_flex_colonne(scr_parametres_cycle, 1, 0, 1, 2);

  // zone du clavier pour afficher ou non le reste de paramètres
  zone_clavier = creer_zone_flex_colonne(scr_parametres_cycle, 1, 0, 1, 2);


  // Bouton RETOUR — bas gauche
  lv_obj_t *btn_retour = creer_tuile_btn(scr_parametres_cycle, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    flagClavierNum = 0;
    flagModifierCycles = 0;
    flagModifierBorneInf = 0;
    flagModifierBorneSup = 0;
    flagModifierPause = 0;
    tuile_soeur = zone;
    //rend de nouveau visible les paramètres
    lv_obj_clear_flag(tuile_soeur, LV_OBJ_FLAG_HIDDEN);
    //cache effectivement le clavier 
    lv_obj_add_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN); 
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  

  // crée puis cache le clavier numérique
  creer_clavier_num(zone_clavier);
  //cache la zone clavier 
  lv_obj_add_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN);
  lv_obj_t *titre = lv_label_create(zone);
  lv_label_set_text(titre, "PARAMÈTRES DE CYCLE");

  // ── Bloc cycles ─────────────────────────────────────────────
  lv_obj_t *lbl_cycles = lv_label_create(zone);
  lv_label_set_text(lbl_cycles, "Nombre de cycles :");

  lv_obj_t *bloc_cycles = lv_obj_create(zone);
  lv_obj_set_size(bloc_cycles, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_all(bloc_cycles, 4, 0);
  lv_obj_set_layout(bloc_cycles, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_cycles, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_cycles,
    LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lbl_cycles_valeur = lv_label_create(bloc_cycles); // ← dynamique
  lv_label_set_text_fmt(lbl_cycles_valeur, "%ld", cyclesAFaire);

  lv_obj_t *btn_mod = lv_btn_create(bloc_cycles);
  lv_obj_set_style_bg_color(btn_mod, bleu_ciel, 0);
  lv_obj_t *lbl_mod = lv_label_create(btn_mod);
  lv_label_set_text(lbl_mod, "Modifier");
  lv_obj_add_event_cb(btn_mod, [](lv_event_t *e) {
    //on lève le flag pour afficher le clavier numérique
    flagClavierNum = 1;
    flagModifierCycles = 1;
    nbrAModifier = cyclesAFaire;
    tuile_soeur = zone;

    //révèle le clavier
    lv_obj_clear_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN);
    //cache les autres paramètres 
    lv_obj_add_flag(tuile_soeur, LV_OBJ_FLAG_HIDDEN);
    
    
    lv_label_set_text(lbl_titre_clavier, "Cycles à faire");
    lv_label_set_text_fmt(lbl_variable_modifiee, "%ld", cyclesAFaire);
  }, LV_EVENT_CLICKED, NULL);

  // ── Bloc pause ──────────────────────────────────────────────
  lv_obj_t *lbl_pause_titre = lv_label_create(zone);
  lv_label_set_text(lbl_pause_titre, "Durée des pauses ( en millisecondes):");

  lv_obj_t *bloc_pause = lv_obj_create(zone);
  lv_obj_set_size(bloc_pause, LV_PCT(100), LV_PCT(30));
  lv_obj_set_style_pad_all(bloc_pause, 4, 0);
  lv_obj_set_layout(bloc_pause, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_pause, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_flex_align(bloc_pause,
    LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(bloc_pause, 8, 0);

  lbl_pause_valeur = lv_label_create(zone); // ← dynamique
  lv_label_set_text(lbl_pause_valeur, choixPause.texte.c_str());

  static const char *options_pause[] = {"0", "1000", "2000", "5000 "};
  
  for (int i = 0; i < 4; i++) {
    lv_obj_t *btn_p = lv_btn_create(bloc_pause);
    lv_obj_set_style_bg_color(btn_p, bleu_ciel, 0);
    lv_obj_set_size(btn_p, LV_SIZE_CONTENT, LV_PCT(100));
    lv_obj_t *lbl_p = lv_label_create(btn_p);
    lv_label_set_text(lbl_p, options_pause[i]);
    lv_obj_set_user_data(btn_p, (void *)options_pause[i]);
    lv_obj_add_event_cb(btn_p, [](lv_event_t *e) {
      // si on tape sur le Perso, on ouvre le clavier
      

      //on prend le text direct sur l'écran
      const char *opt = (const char *)lv_event_get_user_data(e);
      choixPause.texte = String(opt);
      // On modifie aussi la valeur de la pause - On prend uniquement le chiffre dans la char et on le convertit en ms
      choixPause.option = atoi(opt);
      lv_label_set_text(lbl_pause_valeur, opt);
    }, LV_EVENT_CLICKED, (void *)options_pause[i]);
  }


// à part pour l'option personnalisée
lv_obj_t *btn_p = lv_btn_create(bloc_pause);
  lv_obj_set_style_bg_color(btn_p, bleu_ciel, 0);
  lv_obj_set_size(btn_p, LV_SIZE_CONTENT, LV_PCT(100));
  lv_obj_t *lbl_p = lv_label_create(btn_p);
  lv_label_set_text(lbl_p, "Personnalisé");
  lv_obj_add_event_cb(btn_p, [](lv_event_t *e) {
    flagClavierNum = 1;
    flagModifierPause = 1;
    nbrAModifier = choixPause.option;
    tuile_soeur = zone;

    //révèle le clavier
    lv_obj_clear_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN);
    //cache les autres paramètres 
    lv_obj_add_flag(tuile_soeur, LV_OBJ_FLAG_HIDDEN);
    
    
    lv_label_set_text(lbl_titre_clavier, "Temps de pause (en ms)");
    lv_label_set_text_fmt(lbl_variable_modifiee, "%ld ms", nbrAModifier);      // unité à vérifier

  }, LV_EVENT_CLICKED, NULL);

  // ── Bloc photos — checkboxes ─────────────────────────────────
  lv_obj_t *lbl_photos_titre = lv_label_create(zone);
  lv_label_set_text(lbl_photos_titre, "Cadence des photos :");

  static const char *options_photos[] = {
    "A chaque erreur",
    "A chaque pic de force",
    "Tous les 100 cycles",
    "Tous les n cycles"
  };
  for (int i = 0; i < 4; i++) {
    lv_obj_t *cb = lv_checkbox_create(zone);
    lv_checkbox_set_text(cb, options_photos[i]);
    lv_obj_set_style_bg_color(cb, bleu_ciel, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_user_data(cb, (void *)options_photos[i]);
    lv_obj_add_event_cb(cb, [](lv_event_t *e) {
      lv_obj_t *obj = lv_event_get_target(e);
      if (lv_obj_has_state(obj, LV_STATE_CHECKED)) {
        const char *opt = (const char *)lv_event_get_user_data(e);
        choixPhotos.texte = String(opt);
      }
    }, LV_EVENT_VALUE_CHANGED, (void *)options_photos[i]);
  }

  // ── Bloc intervalle de force ─────────────────────────────────
  lv_obj_t *lbl_force_titre = lv_label_create(zone);
  lv_label_set_text(lbl_force_titre, "Intervalle de force :");

  lv_obj_t *bloc_force = lv_obj_create(zone);
  lv_obj_set_size(bloc_force, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_all(bloc_force, 4, 0);
  lv_obj_set_layout(bloc_force, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_force, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_force,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *lbl_min = lv_label_create(bloc_force);
  lv_label_set_text(lbl_min, "Min :");

  lv_obj_t *btn_min = lv_btn_create(bloc_force);
  lv_obj_set_style_bg_color(btn_min, bleu_ciel, 0);
  lbl_val_min = lv_label_create(btn_min);
  lv_label_set_text_fmt(lbl_val_min, "%ld N", choixIntervalleMin);
  lv_obj_add_event_cb(btn_min, [](lv_event_t *e) {
    //on affiche le clavier
    flagClavierNum = 1;
    //on modifie la borne inf
    flagModifierBorneInf = 1;
    //on passe en valeur de la variable qu'on veut modifier
    nbrAModifier = long(choixIntervalleMin); 
    //on définit la tuile 
    tuile_soeur = zone;
    //cache les autres paramètres
    lv_obj_add_flag(tuile_soeur, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lbl_titre_clavier, "Borne inférieure du seuil de force");
    lv_label_set_text_fmt(lbl_variable_modifiee, "%ld N", choixIntervalleMin);
    //affiche le clavier 
    lv_obj_clear_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN);

  }, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lbl_max = lv_label_create(bloc_force);
  lv_label_set_text(lbl_max, "Max :");

  lv_obj_t *btn_max = lv_btn_create(bloc_force);
  lv_obj_set_style_bg_color(btn_max, bleu_ciel, 0);
  lbl_val_max = lv_label_create(btn_max);
  lv_label_set_text_fmt(lbl_val_max, "%ld N", choixIntervalleMax);
  lv_obj_add_event_cb(btn_max, [](lv_event_t *e) {
    flagClavierNum = 1;
    flagModifierBorneSup = 1;
    //même chose, on passe par valeur 
    nbrAModifier = long(choixIntervalleMax);
     //cache les autres paramètres 
     tuile_soeur = zone;
    lv_obj_add_flag(tuile_soeur, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lbl_titre_clavier, "Borne supérieure du seuil de force");
    lv_label_set_text_fmt(lbl_variable_modifiee, "%ld N", choixIntervalleMax);
    lv_obj_clear_flag(zone_clavier, LV_OBJ_FLAG_HIDDEN);
  }, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lbl_rappel = lv_label_create(zone);
  lv_label_set_text(lbl_rappel, "Appuyez sur les boutons pour modifier les valeurs");
  lv_label_set_long_mode(lbl_rappel, LV_LABEL_LONG_WRAP);
}

// ── PARAMÈTRES DONNÉES (stockage) ────────────────────────────────
void creer_scr_parametres_donnees() {
  scr_parametres_donnees = lv_obj_create(NULL);
  lv_obj_set_size(scr_parametres_donnees, 800, 480);
  lv_obj_set_scroll_dir(scr_parametres_donnees, LV_DIR_NONE);
  lv_obj_set_style_bg_color(scr_parametres_donnees, blanc_casse, 0);


  lv_obj_set_layout(scr_parametres_donnees, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_parametres_donnees, col_dsc_special, row_dsc_special);
  lv_obj_set_style_pad_all(scr_parametres_donnees, 8, 0);
  lv_obj_set_style_pad_gap(scr_parametres_donnees, 8, 0);

  lv_obj_t *btn_retour = creer_tuile_btn(scr_parametres_donnees, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  lv_obj_t *zone = creer_zone_flex_colonne(scr_parametres_donnees, 1, 0, 1, 2);

  lv_obj_t *titre = lv_label_create(zone);
  lv_label_set_text(titre, "STOCKAGE DES DONNÉES");

  lv_obj_t *lbl_photos = lv_label_create(zone);
  lv_label_set_text(lbl_photos, "Stockage des photos :");
  //TODO: gérer si on ne veut pas stocker les données
  //options de stockage photos
  cb_photos_serveur = lv_checkbox_create(zone);
  
  lv_checkbox_set_text(cb_photos_serveur, "Serveur");
  lv_obj_set_style_bg_color(cb_photos_serveur, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);
  
  lv_obj_add_event_cb(cb_photos_serveur, [](lv_event_t *e) {
    //on regarde si elle es cochée ou non
    if(lv_obj_has_state(cb_photos_serveur, LV_STATE_CHECKED)) {
      //enregistre le choix
      choixStockagePhotos.stockage1 = "Serveur";
      //si l'autre option est aussi choisie, on change le code
      if(choixStockagePhotos.code == 1) {
        choixStockagePhotos.code = 2;
      }
      else if(!choixStockagePhotos.code == 1) {
        choixStockagePhotos.code = 0;
      }
    }
    //sinon
    else if (!lv_obj_has_state(cb_photos_serveur, LV_STATE_CHECKED)) {
      choixStockagePhotos.stockage1 = "";
      choixStockagePhotos.code == 1;
    }
  }, LV_EVENT_VALUE_CHANGED, NULL);
  cb_photos_usb = lv_checkbox_create(zone);
  //check d'office la case 
  lv_obj_add_state(cb_photos_usb, LV_STATE_CHECKED);

  lv_checkbox_set_text(cb_photos_usb, "Clé USB");
  lv_obj_set_style_bg_color(cb_photos_usb, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);
  //callback sur la checkbox quand son état a changé 
  lv_obj_add_event_cb(cb_photos_usb, [](lv_event_t *e) {
    //on regarde si elle es cochée ou non
    if(lv_obj_has_state(cb_photos_usb, LV_STATE_CHECKED)) {
      //enregistre le choix
      choixStockagePhotos.stockage2 = "Clé USB";
      //si l'autre option est aussi choisie, on change le code
      if(choixStockagePhotos.code == 0) {
        choixStockagePhotos.code = 2;
      }
      else if(!choixStockagePhotos.code == 0) {
        choixStockagePhotos.code = 1;
      }
    }
    //sinon
    else if (!lv_obj_has_state(cb_photos_usb, LV_STATE_CHECKED)) {
      choixStockagePhotos.stockage2 = "";
      choixStockagePhotos.code == 0;
    }
  }, LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_t *lbl_donnees = lv_label_create(zone);
  lv_label_set_text(lbl_donnees, "Stockage des données :");

  cb_donnees_serveur = lv_checkbox_create(zone);
  lv_checkbox_set_text(cb_donnees_serveur, "Serveur");
  lv_obj_set_style_bg_color(cb_donnees_serveur, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_add_event_cb(cb_photos_usb, [](lv_event_t *e) {    

    //on regarde si elle es cochée ou non
    if(lv_obj_has_state(cb_donnees_serveur, LV_STATE_CHECKED)) {
      //enregistre le choix
      choixStockageDonnees.stockage1 = "Serveur";
      //si l'autre option est aussi choisie, on change le code
      if(choixStockageDonnees.code == 1) {
        choixStockageDonnees.code = 2;
      }
      else if(choixStockageDonnees.code == 1) {
        choixStockageDonnees.code = 0;
      }
    }
    //sinon
    else if (!lv_obj_has_state(cb_donnees_serveur, LV_STATE_CHECKED)) {
      choixStockagePhotos.stockage1 = "";
      choixStockagePhotos.code == 1;
    }
  }, LV_EVENT_VALUE_CHANGED, NULL);
  

  cb_donnees_usb = lv_checkbox_create(zone);
  //check d'office la case
  lv_obj_add_state(cb_donnees_usb, LV_STATE_CHECKED);

  lv_checkbox_set_text(cb_donnees_usb, "Clé USB");
  lv_obj_set_style_bg_color(cb_donnees_usb, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);
  
  lv_obj_add_event_cb(cb_donnees_usb, [](lv_event_t *e) {    

    //on regarde si elle es cochée ou non
    if(lv_obj_has_state(cb_donnees_usb, LV_STATE_CHECKED)) {
      //enregistre le choix
      choixStockageDonnees.stockage2 = "Clé USB";
      //si l'autre option est aussi choisie, on change le code
      if(choixStockageDonnees.code == 0) {
        choixStockageDonnees.code = 2;
      }
      else if(choixStockageDonnees.code == 0) {
        choixStockageDonnees.code = 1;
      }
    }
    //sinon
    else if (!lv_obj_has_state(cb_donnees_usb, LV_STATE_CHECKED)) {
      choixStockagePhotos.stockage2 = "";
      choixStockagePhotos.code == 0;
    }
  }, LV_EVENT_VALUE_CHANGED, NULL);
}

// ── TARE ─────────────────────────────────────────────────────────
void creer_scr_tare() {
  creer_grille_2x2(&scr_tare);

  // Haut gauche — instructions
  lv_obj_t *zone_inst = creer_tuile_btn(scr_tare, 0, 0, "TARER",bleu_fonce);
  lv_obj_set_flex_align(zone_inst,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  
  lv_obj_t *lbl_rappel = lv_label_create(zone_inst);
  lv_label_set_text(lbl_rappel, "Vérifiez que la prise\nest montée sur le banc");
  lv_label_set_long_mode(lbl_rappel, LV_LABEL_LONG_WRAP);
  lv_obj_add_event_cb(zone_inst, [](lv_event_t *e) {
    flagDemandeTarer = 1;
  }, LV_EVENT_CLICKED, NULL);

  // Haut droite — valeur force en direct
  lv_obj_t *zone_force = creer_zone_flex_colonne(scr_tare, 1, 0, 1, 1);
  lv_obj_set_flex_align(zone_force,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *lbl_titre_force = lv_label_create(zone_force);
  lv_label_set_text(lbl_titre_force, "FORCE MESURÉE");
  lbl_force_tare = lv_label_create(zone_force); // ← dynamique
  lv_label_set_text(lbl_force_tare, "0.00 N");

  // Bas gauche — RETOUR
  lv_obj_t *btn_retour = creer_tuile_btn(scr_tare, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    flagTarer = 0;
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — LANCER
  lv_obj_t *btn_lancer = creer_tuile_btn(scr_tare, 1, 1, "LANCER", vert_ok);
  lv_obj_add_event_cb(btn_lancer, [](lv_event_t *e) {
    flagTarer = 0;
    flagChrono = 1;
    flagDebutChrono = 1;
    decompte = 0;
    //on vérifie la SDRAM
    lv_bar_set_value(barre_decompte, 0, LV_ANIM_OFF);
    lv_scr_load_anim(scr_debut, LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
  }, LV_EVENT_CLICKED, NULL);
}

// ── DÉCOMPTE AVANT DÉMARRAGE ────────────────────────────────────
void creer_scr_debut() {
  creer_grille_2x2(&scr_debut);

  // Haut gauche — texte + décompte
  lv_obj_t *zone_txt = creer_zone_flex_colonne(scr_debut, 0, 0, 1, 1);
  lv_obj_set_flex_align(zone_txt,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_init = lv_label_create(zone_txt);
  lv_label_set_text(lbl_init, "Initialisation...");
  lbl_decompte = lv_label_create(zone_txt); // ← dynamique
  lv_label_set_text_fmt(lbl_decompte, "Démarrage dans %d s...", DELAI_DEBUT);

  // Haut droite — barre de progression
  lv_obj_t *zone_barre = creer_zone_flex_colonne(scr_debut, 1, 0, 1, 1);
  lv_obj_set_flex_align(zone_barre,
    LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  barre_decompte = lv_bar_create(zone_barre); // ← dynamique
  lv_obj_set_size(barre_decompte, 280, 30);
  lv_bar_set_range(barre_decompte, 0, DELAI_DEBUT);
  lv_bar_set_value(barre_decompte, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(barre_decompte, vert_ok,     LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(barre_decompte, blanc_casse, LV_PART_MAIN);

  // Bas gauche — RETOUR
  lv_obj_t *btn_retour = creer_tuile_btn(scr_debut, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    decompte = 0;
    flagChrono = 0;
    flagDemandeAnnulation = 1;
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — vide
  lv_obj_t *zone_vide = lv_obj_create(scr_debut);
  lv_obj_set_grid_cell(zone_vide,
    LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
}

// ── TEST EN COURS ────────────────────────────────────────────────
void creer_scr_fonctionnement() {
  scr_fonctionnement = lv_obj_create(NULL);
  lv_obj_set_size(scr_fonctionnement, 800, 480);
  lv_obj_set_scroll_dir(scr_fonctionnement, LV_DIR_NONE);
  lv_obj_set_style_bg_color(scr_fonctionnement, blanc_casse, 0);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_fonctionnement, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_fonctionnement, col_dsc, row_dsc);
  lv_obj_set_style_pad_all(scr_fonctionnement, 8, 0);
  lv_obj_set_style_pad_gap(scr_fonctionnement, 8, 0);

  // Gauche — compteur (span 2 rows)
  lv_obj_t *zone_cpt = creer_zone_flex_colonne(scr_fonctionnement, 0, 0, 1, 2);
  lv_obj_set_flex_align(zone_cpt,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *titre = lv_label_create(zone_cpt);
  lv_label_set_text(titre, "Cycles effectués");

  lbl_compteur = lv_label_create(zone_cpt); // ← dynamique
  lv_label_set_text_fmt(lbl_compteur, "%ld / %ld", cyclesEffectues, cyclesAFaire);

  barre_progression = lv_bar_create(zone_cpt); // ← dynamique
  lv_obj_set_size(barre_progression, LV_PCT(90), 25);
  lv_bar_set_range(barre_progression, 0, 100);
  lv_bar_set_value(barre_progression, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(barre_progression, blanc_casse, LV_PART_MAIN);
  lv_obj_set_style_bg_color(barre_progression, vert_ok,     LV_PART_INDICATOR);

  lbl_temps_restant = lv_label_create(zone_cpt); // ← dynamique
  lv_label_set_text(lbl_temps_restant, "Temps restant : --");

  // Haut droite — données live
  lv_obj_t *btn_live = creer_tuile_btn(scr_fonctionnement, 1, 0, "DONNÉES LIVE", bleu_ciel);
  lv_obj_add_event_cb(btn_live, [](lv_event_t *e) {
    lv_scr_load_anim(scr_donnees_live, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — pause / arrêt
  lv_obj_t *btn_pause = lv_btn_create(scr_fonctionnement);
  lv_obj_set_grid_cell(btn_pause,
    LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
  lv_obj_set_style_bg_color(btn_pause, rouge_err, LV_STATE_DEFAULT);
  lv_obj_set_style_radius(btn_pause, 12, 0);

  lbl_btn_pause = lv_label_create(btn_pause); // ← dynamique (texte change)
  lv_label_set_text(lbl_btn_pause, "PAUSE / ARRÊTER");
  lv_label_set_long_mode(lbl_btn_pause, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(lbl_btn_pause, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(lbl_btn_pause);

  
    //callback pour le bouton de pause
  lv_obj_add_event_cb(btn_pause, [](lv_event_t *e) {
   
    lv_label_set_text(lbl_btn_pause, pauseDeliberee ? "REPRENDRE" : "PAUSE / ARRÊTER");
    //crée la fenêtre de confir
    mbox = lv_msgbox_create(NULL, "ARRETER LE TEST ?",
    "Cette action interrompra le test en cours (Vous êtes en pause).", options, true); 

    lv_obj_center(mbox);
    lv_obj_set_size(mbox, LV_PCT(60),LV_PCT(60)); 
    //callback pour la fenêtre de confirmation
    lv_obj_add_event_cb(mbox, [](lv_event_t *e) {
      //si on déjà en pause, on remet le cycle 
      if(pauseDeliberee) {
        pauseDeliberee = 0;
      }
      else  pauseDeliberee = 1;

      lv_obj_t *box = lv_event_get_current_target(e);
      const char *txt = lv_msgbox_get_active_btn_text(box);
      if(strcmp(txt , "OUI") == 0) {
        //éteint la machine
        flagAutomateActif = 0;
        flagFinTest = 1;
        demarrer = 0;
        lv_scr_load(scr_fin_test);
      }
      
      lv_msgbox_close(box);
    }, LV_EVENT_VALUE_CHANGED, NULL);
  }, LV_EVENT_CLICKED, NULL);
}
//TODO : faire un écran récap pour les données récoltées
// ── PHOTOS ───────────────────────────────────────────────────────
void creer_scr_photos() {
  creer_grille_2x2(&scr_photos);

  // Haut gauche — info test
  lv_obj_t *zone_info = creer_zone_flex_colonne(scr_photos, 0, 0, 1, 1);
  lv_obj_set_flex_align(zone_info,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_nom = lv_label_create(zone_info);
  lv_label_set_text_fmt(lbl_nom, "TEST %s", TestActuel.id.c_str());
  lv_obj_t *lbl_nb = lv_label_create(zone_info);
  lv_label_set_text_fmt(lbl_nb, "%d photos", nbrPhotos);
  lv_obj_t *lbl_nav = lv_label_create(zone_info);
  lv_label_set_text(lbl_nav, "Appuyer pour d'autres tests");

  creer_tuile_btn(scr_photos, 1, 0, "CLÉ USB", bleu_ciel);

  lv_obj_t *t = creer_tuile_btn(scr_photos, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(t, [](lv_event_t *e) {
    lv_scr_load_anim(scr_menu, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  creer_tuile_btn(scr_photos, 1, 1, "SERVEUR", bleu_ciel);
}

// ── DONNÉES ──────────────────────────────────────────────────────
void creer_scr_donnees() {
  creer_grille_2x2(&scr_donnees);

  lv_obj_t *zone_info = creer_zone_flex_colonne(scr_donnees, 0, 0, 1, 1);
  lv_obj_set_flex_align(zone_info,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_nom = lv_label_create(zone_info);
  lv_label_set_text_fmt(lbl_nom, "TEST %s", TestActuel.id.c_str());
  lv_obj_t *lbl_nb = lv_label_create(zone_info);
  lv_label_set_text_fmt(lbl_nb, "%d données", nbrDonnees);
  lv_obj_t *lbl_nav = lv_label_create(zone_info);
  lv_label_set_text(lbl_nav, "Appuyer pour d'autres tests");



  //si l'user choisit l'USB
  lv_obj_t *tuile_USB = creer_tuile_btn(scr_donnees, 1, 0, "CLÉ USB", bleu_ciel);
  lv_obj_add_event_cb(tuile_USB, [](lv_event_t *e) {
    //lance la détection et le montage de la clé usb, 
    flagTransfertUSB = 1;

  }, LV_EVENT_CLICKED, NULL);
  




  lv_obj_t *t = creer_tuile_btn(scr_donnees, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(t, [](lv_event_t *e) {
    // on abandonne la procédure USB
    flagTransfertUSB = 0;
    lv_scr_load_anim(scr_menu, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  creer_tuile_btn(scr_donnees, 1, 1, "SERVEUR", bleu_ciel);
}

// ── ERREUR ───────────────────────────────────────────────────────
void creer_scr_erreur() {
  scr_erreur = lv_obj_create(NULL);
  lv_obj_set_size(scr_erreur, 800, 480);
  lv_obj_set_scroll_dir(scr_erreur, LV_DIR_NONE);
  lv_obj_set_style_bg_color(scr_erreur, rouge_err, 0);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_erreur, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_erreur, col_dsc, row_dsc);
  lv_obj_set_style_pad_all(scr_erreur, 8, 0);
  lv_obj_set_style_pad_gap(scr_erreur, 8, 0);

  // Gauche — message erreur (span 2 rows)
  lv_obj_t *zone_msg = creer_zone_flex_colonne(scr_erreur, 0, 0, 1, 2);
  lv_obj_set_style_bg_color(zone_msg, lv_color_hex(0xAA0000), 0);
  lv_obj_set_flex_align(zone_msg,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *lbl_titre = lv_label_create(zone_msg);
  lv_label_set_text(lbl_titre, "ERREUR");
  lv_obj_set_style_text_color(lbl_titre, lv_color_white(), 0);
  //TODO : déterminer les codes d'erreur
  lbl_raison_erreur = lv_label_create(zone_msg); 
  lv_label_set_text(lbl_raison_erreur, erreurTest.raison.c_str()); 
  lv_label_set_long_mode(lbl_raison_erreur, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_color(lbl_raison_erreur, lv_color_white(), 0);

  // Haut droite — acquittement
  lv_obj_t *btn_acq = creer_tuile_btn(scr_erreur, 1, 0, "ACQUITTER", vert_ok);
  lv_obj_add_event_cb(btn_acq, [](lv_event_t *e) {
    demanderAcquittement = 0;
    flagErreur = 0;
    

    //la machine à étât va redémarrer en mettant le vérin dans la position basse (cf machine)
    //TODO : associer le code d'erreur avec le numéro du cycle
    lv_label_set_text(lbl_raison_erreur, "Erreur réglée");
    lv_scr_load_anim(scr_fonctionnement, LV_SCR_LOAD_ANIM_FADE_IN, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — vide (future option arrêt définitif)
  lv_obj_t *zone_vide = lv_obj_create(scr_erreur);
  lv_obj_set_grid_cell(zone_vide,
    LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
}

// ── DONNÉES LIVE ─────────────────────────────────────────────────
void creer_scr_donnees_live() {
  creer_grille_2x2(&scr_donnees_live);

  // Haut gauche — max
  lv_obj_t *zone_max = creer_zone_flex_colonne(scr_donnees_live, 0, 0, 1, 1);
  lv_obj_set_flex_align(zone_max,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_max_titre = lv_label_create(zone_max);
  lv_label_set_text(lbl_max_titre, "MAX");
  //insertion
  lbl_force_max_test_insertion  = lv_label_create(zone_max); 
  lv_label_set_text_fmt(lbl_force_max_test_insertion, " Insertion : %ld N", forceMaxTestInsertion); 
  lbl_cycle_max_insertion  = lv_label_create(zone_max);
  lv_label_set_text_fmt(lbl_cycle_max_insertion, "Au cycle %d", cycleMaxInsertion);
  //desinsertion
  lbl_force_max_test_desinsertion  = lv_label_create(zone_max); 
  lv_label_set_text_fmt(lbl_force_max_test_desinsertion, " Desinsertion : %ld N", forceMaxTestDesinsertion); 
  lbl_cycle_max_desinsertion  = lv_label_create(zone_max);

  // Haut droite — moyenne
  lv_obj_t *zone_moy = creer_zone_flex_colonne(scr_donnees_live, 1, 0, 1, 1);
  lv_obj_set_flex_align(zone_moy,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_moy_titre = lv_label_create(zone_moy);
  lv_label_set_text_fmt(lbl_moy_titre, "MOYENNE (%d cycles)", nbrMoyenne);
  //insertion
  lbl_moyenne_insertion = lv_label_create(zone_moy);
  lv_label_set_text_fmt(lbl_moyenne_insertion,"Insertion :  %ld N", forceMoyenneTestInsertion); 
  //desinsertion
  lbl_moyenne_desinsertion = lv_label_create(zone_moy); 
  lv_label_set_text_fmt(lbl_moyenne_desinsertion, "Desinsertion : %ld N", forceMoyenneTestDesinsertion); 

  // Bas gauche — retour
  lv_obj_t *btn_retour = creer_tuile_btn(scr_donnees_live, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    lv_scr_load_anim(scr_fonctionnement, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — min
  lv_obj_t *zone_min = creer_zone_flex_colonne(scr_donnees_live, 1, 1, 1, 1);
  lv_obj_set_flex_align(zone_min,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_min_titre = lv_label_create(zone_min);
  lv_label_set_text(lbl_min_titre, "MIN");
  //insertion
  lbl_force_min_test_insertion  = lv_label_create(zone_min); 
  lv_label_set_text_fmt(lbl_force_min_test_insertion, " Insertion : %ld N", forceMinTestInsertion); 
  lbl_cycle_min_insertion  = lv_label_create(zone_min);
  lv_label_set_text_fmt(lbl_cycle_min_insertion, "Au cycle %d", cycleMinInsertion);
  //desinsertion
  lbl_force_min_test_desinsertion  = lv_label_create(zone_min); 
  lv_label_set_text_fmt(lbl_force_min_test_desinsertion, " Desinsertion : %ld N", forceMinTestDesinsertion); 
  lbl_cycle_min_desinsertion  = lv_label_create(zone_min);
  lv_label_set_text_fmt(lbl_cycle_min_desinsertion, "Au cycle %d", cycleMinDesinsertion);
}



void creer_scr_fin_test() {
  scr_fin_test = lv_obj_create(NULL);
  lv_obj_set_size(scr_fin_test, 800, 480);
  lv_obj_set_scroll_dir(scr_fin_test, LV_DIR_NONE);
  lv_obj_set_style_bg_color(scr_fin_test, blanc_casse, 0);

  
  lv_obj_set_layout(scr_fin_test, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_fin_test, col_dsc_special, row_dsc_special);
  lv_obj_set_style_pad_all(scr_fin_test, 8, 0);
  lv_obj_set_style_pad_gap(scr_fin_test, 8, 0);

  // Zone pour afficher les infos
  lv_obj_t *zone_infos = creer_zone_flex_colonne(scr_fin_test, 1, 0, 1, 2);
  lv_obj_t *lbl_fin = lv_label_create(zone_infos);
  lv_label_set_text(lbl_fin, "FIN DE TEST \n Retrouvez les données dans le menu principal");
   // Bouton RETOUR — bas gauche
  lv_obj_t *btn_retour = creer_tuile_btn(scr_fin_test, 0, 1, "RETOUR AU MENU", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    lv_scr_load_anim(scr_menu, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

}

//fonction pour gérer les leds
void gererLeds() {
  switch(actionActuelle) {

    case ETEINT : 
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, HIGH);
      digitalWrite(greenLedPin, HIGH);
      
      break;
    case AVANCE : 
      digitalWrite(redLedPin, HIGH);
      digitalWrite(yellowLedPin, LOW);
      digitalWrite(greenLedPin, toggleLed);
    
      break;
    case RECULE : 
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


//pause entre les avance et recule
void pauseIdle() {
  //les MOS s'activent à l'état haut
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
}

//pause délibéréen, ou activée si erreur ou demande d'arrêt
void pauseNormale() {
  //le relais s'active à l'état bas
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
}



void avancer() {
  estEntreStable = false;
  estSortiStable = false;
  digitalWrite(verinOut, LOW);
  digitalWrite(verinIn, HIGH);
  
}

void reculer() {
  estEntreStable = false;
  estSortiStable = false;
  digitalWrite(verinIn, LOW);
  digitalWrite(verinOut, HIGH);
  
  
}

void effectuerCycle() {
  avancer();
  cycleUnique = 1;
}



void cycleManuel () {
  
}

//fonction qui sert au démarrage de la machine, doit revenir à la position basse, et armer les 2/2
void demarrage() {
  //armement des 2/2
  //Serial.println("das");
  digitalWrite(ev22, LOW);
  pauseIdle();
}


void gestionErreur () {
  
  digitalWrite(verinOut, HIGH);
  digitalWrite(verinIn, HIGH);
}




void arreter() {
  
  digitalWrite(ev22, HIGH);
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
  
}


// fonction pour gérer la machine, 
void gererMachine() {
  unsigned long currentMillis = millis();
  if (pauseDeliberee) {
    pauseNormale();
    changerEtat(PAUSE);
  }
  if(!flagAutomateActif || flagFinTest) {
    arreter();
    changerEtat(ETEINT);

  }
  //si l'utilisateur annule le lancement
      if(flagDemandeAnnulation) {
        demarrer = 0;
        changerEtat(ETEINT);
        flagDemandeAnnulation = 0;
        
      }
  switch(actionActuelle) {
    case(ETEINT) : 
      // au démarrage
      if(flagAutomateActif && demarrer) {
        demarrage();
        changerEtat(IDLE);
        break;
      }
      break;
    case(IDLE) : 
      
      // fin des cycles à faire, vérifie qu'on est bien à la position de base
      if (cyclesEffectues == cyclesAFaire  && actionPrecedente == RECULE) {
        flagAutomateActif = 0;
        flagFinTest = 1;
        arreter();
        changerEtat(ETEINT);  
        break;
      }
      
      //si le test vient de démarrer
      else if(demarrer) {

        if (estEntreStable) { 
          Serial.println("Entrée détectée");
          demarrer = 0;
          estEntreStable = false;
          avancer();
          changerEtat(AVANCE);
        }
        //on recule à la position basse si le test est lancé
        // on prend en compte le cas de l'action précédente étant l'erreur si on redémarre
        if((actionPrecedente == ETEINT && (currentMillis - previousActionMillis >= 1000)) || actionPrecedente == ERREUR || actionPrecedente == PAUSE) {
        estSortiStable = false;
        Serial.print("reculer");
        reculer();
        changerEtat(RECULE);
        break;
        }
        //si l'ILS n'a pas été détecté au premier recule
        else if (actionPrecedente == RECULE) {
          // on remet le flag à 0 au cas où d'une entrée périmée qui est restée bloquée
          
          estEntreStable = false;
          avancer();
          changerEtat(AVANCE);
        }
       
      }
      // finit le cycle seul
      else if(!demarrer && cycleUnique) {
        cycleUnique = 0;
        changerEtat(ETEINT);
        arreter();
        break;
      }
      //vérifie si on vient pas de débuter - cyle normal
      if (!demarrer && currentMillis - previousActionMillis >= choixPause.option ) {
        if(actionPrecedente == AVANCE) {
          estSortiStable = false;
          reculer();
          changerEtat(RECULE);
          break;
        }
        // // dans le cas ou on ferait sortir le vérin dans le démarrage, le cycle commence après avoir trouvé l'ILS
        // else if(actionPrecedente == AVANCE) {
        //   estEntreStable = false;
        //   demarrer = 0;
        //   avancer();
        //   changerEtat(AVANCE);
        //   break;
        // }
        break;
      }
      break;
    //TODO : vérifier le bon placement de flagFinCycle
    case(AVANCE) : 
      if(estSortiStable) {
        estSortiStable = false;
        pauseIdle();
        changerEtat(IDLE);
        break;
      }
      // si les temps de désinsertion max ne sont pas respectés, lève une erreur
      if(!demarrer && currentMillis - previousActionMillis >= dureeInsertion) {
        // on lève l'erreur et on fait parvenir le code à la raison - on active flagErreur
        leverErreur(ERR_TIMEOUT_AVANCE);
        gestionErreur();
        changerEtat(ERREUR);
        break;
      }
      else if (demarrer && estEntreStable) {
        // on consomme dans le IDLE
        pauseIdle();
        changerEtat(IDLE);

      }
      
      //gère l'avance manuelle, les fin de course sont exclus
      break;
    case(RECULE) :
      if(estEntreStable) {
        // si on est pas dans la phase de démarrage, on incrémente
        if(!demarrer) {
          flagFinCycle = 1;
          cyclesEffectues++;
        }
        
        //estEntreStable = false;
        pauseIdle();
        changerEtat(IDLE);
        break;
      }
      if(!demarrer && currentMillis - previousActionMillis >= dureeDesinsertion) {       
        leverErreur(ERR_TIMEOUT_RECULE);
        gestionErreur();
        changerEtat(ERREUR);
        break;
      }
      
      //au niveau du démarrage, si l'ILs n'a pas été détecté au bout de 2 secondes c'est que le vérin est déjà rentré, on le sort alors jusqu'à l'ILS 
      else if(demarrer && (currentMillis - previousActionMillis >= 2000)) {
        Serial.println("recul mais pas ILS");
        pauseIdle();
        changerEtat(IDLE);
      }      
      //gère l'avance manuelle
      
      break;
    case(ERREUR) : 
      // vérifie si l'acquittement à été fait, met la machine en en pause délibérée
      if(!demanderAcquittement && !flagErreur) {
        // on se met en pause et on atteint la fin de la pause pour reprendre le test
        changerEtat(PAUSE);
        break;
      }
      break;

    case (PAUSE) :
      if(!pauseDeliberee) {
        //recommence le cycle de démarrage pour mettre à la position basse
        demarrer = 1;
        demarrage();
        changerEtat(IDLE);
        break;
      }
      
      break;
      
    
  }
}


void changerEtat(etatsMachine e) {
  actionPrecedente = actionActuelle;
  actionActuelle = e;
  previousActionMillis = millis();
  Serial.println(e);
}
void gererValeurs() {
  //pour l'insertion
   
  if(actionActuelle == AVANCE) {
    if(force - forceInsertion > epsErreur) {
      forceInsertion  = force;
    }
  }
  else if (actionActuelle == RECULE) {
    long f = -force;
    if(f - forceDesinsertion > -epsErreur) {
      //la force de désinsertion est pour l'instant enregistrée positivement
      forceDesinsertion = f;    //on utilise pas abs, peut être gourmand
    }
  }

}



void gererMinMaxTest() {
  //Insertion
  //max
  if(forceInsertion - forceMaxTestInsertion > epsErreur ) {
  forceMaxTestInsertion = forceInsertion;
  flagMaxIns = 1;
  cycleMaxInsertion = cyclesEffectues;
  }
  //min
  else if (forceInsertion - forceMinTestInsertion < -epsErreur) {
    forceMinTestInsertion = forceInsertion;
    flagMinIns = 1;
    cycleMinInsertion = cyclesEffectues;
  }
    
  

  // Désinsertion
  //max
  if(forceDesinsertion - forceMaxTestDesinsertion > epsErreur ) {
  forceMaxTestDesinsertion = forceDesinsertion;
  flagMaxDes = 1;
  cycleMaxDesinsertion = cyclesEffectues;

  }
  //min
  else if (forceDesinsertion - forceMinTestDesinsertion < epsErreur) {
    forceMinTestDesinsertion = forceDesinsertion;
    flagMinDes = 1;
    cycleMinDesinsertion = cyclesEffectues;

  }

}

void gererMoyenneTest() {
  
  // à la fin de chaque cycle
  //faire attention au débordements, remettre l'indice à 0
  static int indice = 0;
  //servira à savoir si le tableau est déjà rempli
  static int n = 0;
  // si on vient de démarrer remettre les compteurs à 1
  if(demarrer) {
    indice = 0;
    n = 0;
  }
  //on ajoute la nouvelle au bout
  //insertion  
  if(n < TAILLE_MOYENNE) {
    moyenneGlissanteInsertion[indice] = forceInsertion ;
    //desinsertion
    moyenneGlissanteDesinsertion[indice] = forceDesinsertion;
    totalMoyenneInsertion += forceInsertion;
    totalMoyenneDesinsertion += forceDesinsertion;
  }
  //on pop la dernière (plus ancienne valeur si le tableau est plein)
  else if (n >= TAILLE_MOYENNE) {
    indice = indice % TAILLE_MOYENNE;
    // on enlève la valeur la plus ancienne
    totalMoyenneInsertion -= moyenneGlissanteInsertion[indice];
    totalMoyenneDesinsertion -= moyenneGlissanteDesinsertion[indice];
    
    // on la remplace par la nouvelle valeur
    moyenneGlissanteInsertion[indice] = forceInsertion;
    //desinsertion
    moyenneGlissanteDesinsertion[indice] = forceDesinsertion;
    // on incrémente le total
    totalMoyenneInsertion += forceInsertion;
    totalMoyenneDesinsertion += forceDesinsertion;
  }
  // on incrémente en bouclant sur TAILLE_MOYENNE 
  indice ++;
  n++;
  
}
// Faire un bandeau pour présenter les paramètres pendant le test
// 
void calculerMoyenneTest() {

  forceMoyenneTestInsertion = totalMoyenneInsertion/TAILLE_MOYENNE;
  forceMoyenneTestDesinsertion = totalMoyenneDesinsertion/TAILLE_MOYENNE;
  
}


// ISR pour les capteurs ILS

void ILSIn() {
  estEntreStable = 1;
}

void ILSOut() { 
  estSortiStable = 1;
}


//se lance au début du test
bool initialiserSDRAM() {
  
  bufferMesures = (char*)SDRAM.malloc(TAILLE_BUFFER_SDRAM);

  if(bufferMesures == nullptr) {
    return false;
  }
  return true;
  //TODO : afficher la place restante
  
}

/*
void verifierSDRAM() {

  //TODO : Vérifier que le setup de Display ne prenne pas de la SDRAM
  uint32_t debut_sdram    = 0x60000000;
  uint32_t fin_sdram      = 0x60800000;  // début + 8 Mo
  

  uint32_t total_sdram    = fin_sdram - debut_sdram;
  
  uint32_t dispo          = fin_sdram - debut_dispo;

  Serial.print("SDRAM totale       : ");
  Serial.print(total_sdram / 1024);
  Serial.println(" Ko");

  Serial.print("Réservé écran DSI  : ");
  Serial.print(reserve_ecran / 1024);
  Serial.println(" Ko");

  Serial.print("Disponible         : ");
  Serial.print(dispo / 1024);
  Serial.println(" Ko");

  Serial.print("Adresse de départ  : 0x");
  Serial.println(debut_dispo, HEX);
  //dis si il y a assez de place
  //cyclesAFaire *sizeof(long)*2 < place dispo 
}

*/
void tarer() {
  uint32_t offset;
  if(flagDemandeTarer) {
    
    scale.tare(100);
    //on récupère la donnée d'offset
    offset = scale.get_offset();
    //moins de 2 secondes de calcul
    //applique l'offset de tar
    scale.set_offset(offset);
  }
  //on applique l'offset de tare
  
}


void init_styles() {
  
  //chexkboxes
  lv_style_init(&style_checkbox);
  lv_style_set_radius(&style_checkbox, 10);

  //texte clignottant
}

//Montage USB - à mettre après la demande de téléchargement des données
bool monterUSB() {
  //montage du système de fichier
  const int TIMEOUT_MS = 15000;
  unsigned long debut = millis();
  
  //Attente détection
  while(!msd.connect()) {
    //sinon gèle et on ne voit pas le message
    lv_timer_handler();
    if(millis() - debut > TIMEOUT_MS) {
      afficherMsg("USB", "Veuillez insérer une clé USB");
      return false;
    }
  }
  afficherMsg("USB", "Clé USB détectée");


 // Montage du filesystem FAT32
  int err = usb.mount(&msd);

  if (err != 0) {
    afficherMsg("USB", "Echec du montage de la clé USB");

    return false;
  }

  Serial.println("FAT32 monté avec succès");
  return true;
}



bool csvAppend(const char* ligne) {
  size_t n = strlen(ligne);     // détermine la longueur en octects de la ligne 
  // vérifie si ça va pas dépasser la taille du buffer en SDRAM
  if(n + sdramLen >= TAILLE_BUFFER_SDRAM) {
    return false;
    //TODO : message d'erreur
  }
  //sinon on peut copier la ligne dans le buffer à la place pointeur + la place qu'occupe ce qui est déjà là)
  memcpy(bufferMesures + sdramLen, ligne, n);     // buffer, ligne, taille de la ligne
  // on actualise le pointeur
  sdramLen = sdramLen + n;
  return true;

}

// création du fichier CSV

// se lance au début du test 
bool creerCSVDRAM() { 

  char ligne[256];     //buffer pour écrire en formaté
  //on crée un buffer 
  //écrire l'entête avec cvsAppend
  csvAppend("Cycle N.o; Force_Insertion(N); Force_Desinsertion(N); nbrValeurs; Tempos pauses; Cadence_photos; Stockage_Photos; Stockage_Donnees; Borne_Inferieure_Force; Borne_Superieure_Force; ID\n");   //TODO : faire un ID basé sur la date de création du test (jours_mois_Annee)
  //Ecrire les métadonnées qu'on peut au début du test
  snprintf(ligne, sizeof(ligne),"%s; %s; %s; %ld; %s; %s; %s; %s; %ld; %ld; %s\n",
            "", "","",TestActuel.cyclesAFaire,TestActuel.TempoPause.c_str(), "", "", TestActuel.StockageDonnes.c_str(), TestActuel.borneInfForce, TestActuel.borneSupForce, TestActuel.id.c_str());
  //on copie le buffer dans la SDRAM
  if(!csvAppend(ligne)) {
    afficherMsg("SDRAM", "Echec de l'écriture de l'entête du test");
    return false;
  }
  return true;
}

void ecrireCSVDRAM() {
  //dès que le cycle est terminé, on écrit dans le buffer la ligne des données
  char ligne[96];     //buffer pour pouvoir écrire les données formatées
  snprintf(ligne,sizeof(ligne), "%ld; %ld; %ld; %s; %s; %s; %s; %s; %s; %s; %s\n",
            cyclesEffectues, forceInsertion, forceDesinsertion, "","","","","","","","");
  //on copie cette ligne dans le buffer SDRAM
  if(!csvAppend(ligne)) {
    afficherMsg("SDRAM", "Echec de l'écriture des valeurs du cycle");
  }
}


bool creerCSVUSB() {
  //on crée le fichier dans la clé avec son id pour nom
  f = fopen(fichierCSV.c_str(), "w");
  // si le fichier ne s'est pas créé
  if(f == nullptr) {
    return false;
    afficherMsg("USB", "Echec de la création du CSV ");
  }
  return true;
  afficherMsg("USB", "Succs de la création du CSV");
}

bool ecrireCSVUSB() {
  size_t ecrit = 0;
  size_t restant = 0;
  size_t nbBlocs = 0;
  
  // on copie le contenu de la SDRAM dans le buffer 
  while(ecrit < sdramLen) {
    // on crée une variable pour ce qui reste à écrire 
    size_t n = sdramLen - ecrit;
    // on fait la copie par bloc de taille CHUNK_SIZE
    if(n > CHUNK_SIZE) {
      n = CHUNK_SIZE;
    }
    memcpy(chunk, bufferMesures + ecrit, n);    // on écrit dans le buffer les n valeurs contenues à partir de ce qui a déjà été écris dans le buffer
    size_t w = fwrite(chunk, 1, n, f);      // on écrit dans le fichier les n 
    if(w != n) {
      fclose(f); 
      afficherMsg("USB", "Les données sont incomplètes ou corrompues");
      return false;
    }
    ecrit += n;   // on incrémente le nombre de caractères écrits
    nbBlocs++;

    }
  // on nettoie et on ferme
  fflush(f);
  fclose(f);
  return true;
  afficherMsg("USB", "Vous pouvez retirer la clé ");
  //on copie le contenu du buffer dans l'usb
}

bool verifierFichierCSV() {
  char premiereLigne[96];
  f = fopen(fichierCSV.c_str(), "r");
  if (f == nullptr) {
    afficherMsg("USB", "Fichier corrompu");
    return false;
  }
  fseek(f, 0, SEEK_END);     // on place à la fin
  long taille = ftell(f);     // on calcule la taille du fichier
  fseek(f, 0, SEEK_SET);

  if(fgets(premiereLigne, sizeof(premiereLigne), f) == nullptr) {
    afficherMsg("USB", "Fichier corrompu");
    return false;
  }
  
  // on regarde si la taille correspond
  if ((size_t)taille != sdramLen) {
    afficherMsg("USB", "Fichier corrompu");
    // on démonte la clé
    return false;
  }
  else if(sdramLen == 0) { 
    afficherMsg("USB", "Fichier vide - Abondon");
    return false;
  }
  return true;
}


// fonction pour avoir l'info sur la place dans la SDRAM
// on considère 40 octets max par ligne, +512 d'en-tête
bool placeSuffisante () {
  return (size_t)cyclesAFaire * 40 + 512 < TAILLE_BUFFER_SDRAM; 
}

// place restante
size_t placeRestante() {
  return TAILLE_BUFFER_SDRAM - sdramLen; 
}


// TODO : Mode manuel et cyle unique


void leverErreur(codeErreur c) {
  erreurTest.code = c;
  // va chercher dans le tableau la raison à la même place que le code erreur
  erreurTest.raison = texteErreur[c];
  //cycleErreur = cyleEffectues;
  flagErreur = 1;
}


// TODO : Choisir le nom du fichier
// TODO : Augmenter la taille de la police
//TODO : fix la date du RTC
//TODO : avertir que les données seront écrasées au début du nouveau test
  // put your main code here, to run repeatedly:

//TODO : faire les cas d'erreurs pour les ILS et le capteur de force
//TODO : écrire le code d'erreur dans le CSV

//TODO : fix le temps du test restant et du décompte
//TODO : fix les min et max des forces

//TODO : empêcher de lancer un test si on a pas taré