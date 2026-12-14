// Cette version est un remaniement de la v8, notamment la création de toutes les objets dans le setup (donc une seule fois), la création de helpers pour créer des objets récurrents avec moins de répétition, et une fonction rafraîchissant l'écran tous les 200 ms, selon l'écran affiché
//L'ajout de la captation des valeurs de force ainsi que leur écriture dans la SDRAM (pour ne pas saturer la SRAM)
// SDRAM de (0xC0000000) à (0xC07FFFFF) dont 2 Mo pour l'affichage DSI, donc 6 M0
#include "HX711.h"
#include "lvgl.h"

#include <SDRAM.h>      // 8 Mo pour écrire les les fichiers CSV
#include <FATFileSystem.h>    //pour la clé USB
#include "Arduino_H7_Video.h"
#include "Arduino_GigaDisplayTouch.h"
#define TAILLE_MOYENNE 5    // la moyenne glissante se fait sur 5 échantillons
#define TAILLE_BUFFER_SDRAM 1000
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
unsigned long    decompte        = 0;
String idTest          = "Test 1";
int    nbrPhotos       = 0;
int    nbrDonnees      = 0;
int    nbrMoyenne      = 10;

struct DureePause    { int option; String texte; };
struct CadencePhotos { int option; String texte; };
struct ErreurTest    { int code;   String raison; };

DureePause    choixPause   = {0, "Normale"};
CadencePhotos choixPhotos  = {0, "A chaque erreur"};
ErreurTest    erreurTest   = {0, "Aucune"};

float choixIntervalleMin = 0.0;
float choixIntervalleMax = 500.0;
String choixPrise         = "Prise Avion";



long   dureeCycle         = 4; // secondes

///SCALE

//paramètres de la balance à stocker dans l'EPROM
float offset = 0;
float calibration = 0; 
// la formule prévue est masse = get_scale() * raw + get_tare()

//calibrer avec un poids comparable aux tests


//buffers pour les moyennes glissantes, celui pour l'écriture sera déclaré plus bas, après l'initialisation de l'écran

float *moyenneGlissanteInsertion = (float*)malloc(TAILLE_MOYENNE*sizeof(float));
float *moyenneGlissanteDesinsertion = (float*)malloc(TAILLE_MOYENNE*sizeof(float));
// valeur raw donnée par le capteur
float valeurCapteur        = 0.0;
float force = 0;  // pour afficher le capteur
// lecture raw pour la SDRAM plus rapide, sans unité 
float valeurInsertion = 0;
float valeurDesinsertion = 0;
//valeurs à afficher à l'écran, peut être, en Newton
float forceMaxCycleInsertion = 0;
float forceMinCycleDesInsertion = 0;

//max, min et moyenne du test pour afficher à l'écran, en Newton
//sans unité pour la rapidité de calcul
float valeurMaxTestInsertion = 0;
float valeurMaxTestDesinsertion = 0;
float valeurMinTestInsertion = 0;
float valeurMinTestDesinsertion = 0;
//moyenne
float valeurMoyenneTestInsertion = 0;
float valeurMoyenneTestDesinsertion = 0;

//en Newton pour afficher
float forceMaxTestInsertion = 0;
float forceMaxTestDesinsertion = 0;
float forceMinTestInsertion = 0;
float forceMinTestDesinsertion = 0;
//moyenne
float forceMoyenneTestInsertion = 0;
float forceMoyenneTestDesinsertion = 0;
//cycles pendant lesquels les pics ont été atteints

int cycleMaxInsertion;
int cycleMaxDesinsertion;
int cycleMinInsertion;
int cycleMinDesinsertion;

//flags pour les rafraîchissements et calculer les valeurs en Newton

bool flagMaxIns = 0;
bool flagMinIns = 0;

bool flagMaxDes = 0;
bool flagMinDes = 0;



// marge d'erreur
float epsErreur = 0;



//canaris
uint32_t canari1 = 0xDEADBEEF;



bool   flagAutomateActif   = false;
bool   pauseDeliberee  = false;
// au début, le vérin recule à la position de base
bool demarrer = 0;



//pour le clignotement des leds
bool toggleLed = 0;

//ILS - Passe à 1 si détecté, revient à 0 quand bouge (bouton)
volatile bool estEntre = 0;
volatile bool estSorti = 0;
volatile bool estEntreStable = 0;
volatile bool estSortiStable = 0;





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

// ════════════════════════════════════════════════════════════════
// POINTEURS ÉCRANS — déclarés globalement
// ════════════════════════════════════════════════════════════════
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

// ════════════════════════════════════════════════════════════════
// POINTEURS WIDGETS DYNAMIQUES — mis à jour dans mettreAJourAffichage()
// ════════════════════════════════════════════════════════════════

// Récapitulatif paramètres
lv_obj_t *lbl_recap_cycles;
lv_obj_t *lbl_recap_pause;
lv_obj_t *lbl_recap_photos;
lv_obj_t *lbl_recap_force;

// Paramètres cycle
lv_obj_t *lbl_cycles_valeur;
lv_obj_t *lbl_pause_valeur;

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



// Erreur
lv_obj_t *lbl_raison_erreur;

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
void mettreAJourAffichage();
lv_obj_t *creer_grille_2x2(lv_obj_t **ptr_scr);
lv_obj_t *creer_tuile_btn(lv_obj_t *parent, int col, int row, const char *texte, lv_color_t couleur);
lv_obj_t *creer_zone_flex_colonne(lv_obj_t *parent, int col, int row, int col_span, int row_span);

/*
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
*/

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
// ════════════════════════════════════════════════════════════════
// SETUP — initialisation unique
// ════════════════════════════════════════════════════════════════


// Création des objets 

//HX711 scale;

void setup() {
  Serial.begin(115200);
  //scale.begin(dataPin,clockPin);
  

  Display.begin();
  touch.begin();
  //lv_init();

  // Couleurs — après lv_init()
  blanc_casse = lv_color_hex(0xF5F5F0);
  bleu_fonce  = lv_color_hex(0x1A55FF);
  bleu_ciel   = lv_color_hex(0x2C6FBB);
  rouge_err   = lv_color_hex(0xD32F2F);
  vert_ok     = lv_color_hex(0x388E3C);
  gris_clair  = lv_color_hex(0xCEFBFF);

  // ── Création unique de tous les écrans ──────────────────────
  creer_scr_menu();
  afficherMemoireLVGL();

  creer_scr_cycles();
  afficherMemoireLVGL();

  creer_scr_parametres();
  afficherMemoireLVGL();

  creer_scr_parametres_cycle();
  afficherMemoireLVGL();

  creer_scr_parametres_donnees();
  afficherMemoireLVGL();

  creer_scr_tare();
  afficherMemoireLVGL();

  creer_scr_debut();
  afficherMemoireLVGL();

  creer_scr_fonctionnement();
  afficherMemoireLVGL();

  creer_scr_photos();
  afficherMemoireLVGL();

  creer_scr_donnees();
  afficherMemoireLVGL();

  creer_scr_erreur();
  afficherMemoireLVGL();

  creer_scr_donnees_live();
  afficherMemoireLVGL();

  // etat Machine
  actionActuelle = ETEINT;

  //ISR des capteurs de fin de course
  attachInterrupt(digitalPinToInterrupt(ILSInPin),ILSIn,CHANGE);
  attachInterrupt(digitalPinToInterrupt(ILSOutPin),ILSOut,CHANGE);
  


  // Afficher le menu au démarrage
 // while(!scale.is_ready()) {
    ;
 // }
  lv_scr_load(scr_menu);

  //On réserve toujours la place pour le buffer après
  //Allocation mémoire pour le buffer
  float *bufferMesures = (float*)SDRAM.malloc(TAILLE_BUFFER_SDRAM*sizeof(float));
  //retourne l'adresse du pointeur du buffer dans la SDRAM
 
  if(bufferMesures == nullptr) {
    Serial.println("SDRAM.malloc échoué -plus de mémoire disponible");
  }
  
  //### faire un message d'erreur sur l'écran

}


void loop() {
  static unsigned long dernierLVGL  = 0;
  static unsigned long dernierUI    = 0;
  unsigned long        maintenant   = millis();

  //Serial.println("AVANT lv_timer_handler()");
  lv_timer_handler();
  //Serial.println("APRES lv_timer_handler()");
  
  // LVGL — toutes les 5ms sans bloquer
  if (maintenant - dernierLVGL >= 5) {
    
    dernierLVGL = maintenant;
  }

  // Tes fonctions machine — non bloquantes
  // gererMachine();
  // lectureFinDeCourse();

  // Mise à jour IHM — toutes les 200ms
  else if (maintenant - dernierUI >= 2000) {
    mettreAJourAffichage();
    afficherMemoireLVGL();
    if (canari1 != 0xDEADBEEF) {
    Serial.println("!!! CORRUPTION CANARI 1 !!!");
    }

    dernierUI = maintenant;
  }
  else if(flagAutomateActif) {
    //gererMachine();
  }
  
  
}

// ════════════════════════════════════════════════════════════════
// MISE À JOUR — ne jamais recréer de widgets ici
// ════════════════════════════════════════════════════════════════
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
    lv_label_set_text_fmt(lbl_force_tare, "%.2f N", force);
  }

  if (scr_actif == scr_debut) {
    static unsigned long debutChrono = maintenant;
    decompte = maintenant- debutChrono;
    //Serial.println(decompte);
    lv_bar_set_value(barre_decompte, decompte, LV_ANIM_ON);
    lv_label_set_text_fmt(lbl_decompte, "Démarrage dans %ld s...", DELAI_DEBUT - decompte);
    if (maintenant - debutChrono >= DELAI_DEBUT) {
      flagAutomateActif = true;
      demarrer = 1;
      lv_scr_load_anim(scr_fonctionnement, LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
    }
  }

  if (scr_actif == scr_parametres) {
    lv_label_set_text_fmt(lbl_recap_cycles, "Nombre de cycles :\n %ld", cyclesAFaire);
    lv_label_set_text_fmt(lbl_recap_pause,  "Durée des pauses :\n %s",  choixPause.texte.c_str());
    lv_label_set_text_fmt(lbl_recap_photos, "Cadence des photos :\n %s", choixPhotos.texte.c_str());
    lv_label_set_text_fmt(lbl_recap_force,
                          "Intervalle de force :\n %.2f N — %.2f N",
                          choixIntervalleMin, choixIntervalleMax);
  }
  
  if (scr_actif == scr_donnees_live) {
    //max
    lv_label_set_text_fmt(lbl_force_max_test_insertion, "%.2f N", forceMaxTestInsertion);
    lv_label_set_text_fmt(lbl_force_max_test_desinsertion, "%.2f N", forceMaxTestDesinsertion);
    // au cycle
    lv_label_set_text_fmt(lbl_cycle_max_insertion, " Au cycle :  %d ",  cycleMaxInsertion);
    lv_label_set_text_fmt(lbl_cycle_max_desinsertion, " %d",  cycleMaxDesinsertion);
    
    //min
    lv_label_set_text_fmt(lbl_force_min_test_insertion, " %.2f",  forceMinTestInsertion);
    lv_label_set_text_fmt(lbl_force_min_test_desinsertion, "%.2f",  forceMinTestDesinsertion);
    //au cycle
    lv_label_set_text_fmt(lbl_cycle_min_insertion, " %d",  cycleMinInsertion);
    lv_label_set_text_fmt(lbl_cycle_min_desinsertion, " %d",  cycleMinDesinsertion);
    //moyenne
    lv_label_set_text_fmt(lbl_moyenne_insertion,   "%.2f N", forceMoyenneTestInsertion);
    lv_label_set_text_fmt(lbl_moyenne_desinsertion,   "%.2f N", forceMoyenneTestDesinsertion);  
  }
  
}


// ════════════════════════════════════════════════════════════════
// HELPERS — évite la répétition
// ════════════════════════════════════════════════════════════════

// Crée un écran vierge en grille 2×2, le stocke dans *ptr_scr
lv_obj_t *creer_grille_2x2(lv_obj_t **ptr_scr) {
  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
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
  lv_label_set_text_fmt(lbl_recap_photos, "Photos :\n %s", choixPhotos.texte.c_str());
  lv_obj_set_style_text_color(lbl_recap_photos, lv_color_white(), 0);

  lbl_recap_force = lv_label_create(zone_cycle);
  lv_label_set_text_fmt(lbl_recap_force,
    "Force :\n %.2f N — %.2f N", choixIntervalleMin, choixIntervalleMax);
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

  lv_obj_t *lbl_s_photos = lv_label_create(zone_donnees);
  lv_label_set_text(lbl_s_photos, "Photos : --");
  lv_obj_set_style_text_color(lbl_s_photos, lv_color_white(), 0);

  lv_obj_t *lbl_s_donnees = lv_label_create(zone_donnees);
  lv_label_set_text(lbl_s_donnees, "Données : --");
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

  static lv_coord_t col_dsc[] = {220, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_parametres_cycle, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_parametres_cycle, col_dsc, row_dsc);
  lv_obj_set_style_pad_all(scr_parametres_cycle, 8, 0);
  lv_obj_set_style_pad_gap(scr_parametres_cycle, 8, 0);

  // Bouton RETOUR — bas gauche
  lv_obj_t *btn_retour = creer_tuile_btn(scr_parametres_cycle, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(btn_retour, [](lv_event_t *e) {
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Zone scrollable droite — occupe 2 rows
  lv_obj_t *zone = creer_zone_flex_colonne(scr_parametres_cycle, 1, 0, 1, 2);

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
    // TODO : ouvrir pavé numérique
  }, LV_EVENT_CLICKED, NULL);

  // ── Bloc pause ──────────────────────────────────────────────
  lv_obj_t *lbl_pause_titre = lv_label_create(zone);
  lv_label_set_text(lbl_pause_titre, "Durée des pauses :");

  lv_obj_t *bloc_pause = lv_obj_create(zone);
  lv_obj_set_size(bloc_pause, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_all(bloc_pause, 4, 0);
  lv_obj_set_layout(bloc_pause, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_pause, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_flex_align(bloc_pause,
    LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(bloc_pause, 8, 0);

  lbl_pause_valeur = lv_label_create(zone); // ← dynamique
  lv_label_set_text(lbl_pause_valeur, choixPause.texte.c_str());

  static const char *options_pause[] = {"Normale", "1 s", "2 s", "5 s"};
  for (int i = 0; i < 4; i++) {
    lv_obj_t *btn_p = lv_btn_create(bloc_pause);
    lv_obj_set_style_bg_color(btn_p, bleu_ciel, 0);
    lv_obj_t *lbl_p = lv_label_create(btn_p);
    lv_label_set_text(lbl_p, options_pause[i]);
    lv_obj_set_user_data(btn_p, (void *)options_pause[i]);
    lv_obj_add_event_cb(btn_p, [](lv_event_t *e) {
      const char *opt = (const char *)lv_event_get_user_data(e);
      choixPause.texte = String(opt);
      lv_label_set_text(lbl_pause_valeur, opt);
    }, LV_EVENT_CLICKED, (void *)options_pause[i]);
  }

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
  lv_obj_t *lbl_val_min = lv_label_create(btn_min);
  lv_label_set_text_fmt(lbl_val_min, "%.2f N", choixIntervalleMin);
  lv_obj_add_event_cb(btn_min, [](lv_event_t *e) {
    // TODO : ouvrir clavier numérique pour choixIntervalleMin
  }, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lbl_max = lv_label_create(bloc_force);
  lv_label_set_text(lbl_max, "Max :");

  lv_obj_t *btn_max = lv_btn_create(bloc_force);
  lv_obj_set_style_bg_color(btn_max, bleu_ciel, 0);
  lv_obj_t *lbl_val_max = lv_label_create(btn_max);
  lv_label_set_text_fmt(lbl_val_max, "%.2f N", choixIntervalleMax);
  lv_obj_add_event_cb(btn_max, [](lv_event_t *e) {
    // TODO : ouvrir clavier numérique pour choixIntervalleMax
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

  static lv_coord_t col_dsc[] = {220, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_parametres_donnees, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_parametres_donnees, col_dsc, row_dsc);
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

  lv_obj_t *cb_photos_serveur = lv_checkbox_create(zone);
  lv_checkbox_set_text(cb_photos_serveur, "Serveur");
  lv_obj_set_style_bg_color(cb_photos_serveur, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);

  lv_obj_t *cb_photos_usb = lv_checkbox_create(zone);
  lv_checkbox_set_text(cb_photos_usb, "Clé USB");
  lv_obj_set_style_bg_color(cb_photos_usb, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);

  lv_obj_t *lbl_donnees = lv_label_create(zone);
  lv_label_set_text(lbl_donnees, "Stockage des données :");

  lv_obj_t *cb_donnees_serveur = lv_checkbox_create(zone);
  lv_checkbox_set_text(cb_donnees_serveur, "Serveur");
  lv_obj_set_style_bg_color(cb_donnees_serveur, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);

  lv_obj_t *cb_donnees_usb = lv_checkbox_create(zone);
  lv_checkbox_set_text(cb_donnees_usb, "Clé USB");
  lv_obj_set_style_bg_color(cb_donnees_usb, bleu_ciel,
    LV_PART_INDICATOR | LV_STATE_CHECKED);
}

// ── TARE ─────────────────────────────────────────────────────────
void creer_scr_tare() {
  creer_grille_2x2(&scr_tare);

  // Haut gauche — instructions
  lv_obj_t *zone_inst = creer_tuile_btn(scr_tare, 0, 0, "TARER\n\n Vérifiez que la prise\nest montée sur le banc",bleu_fonce);
  lv_obj_set_flex_align(zone_inst,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_titre = lv_label_create(zone_inst);
  lv_label_set_text(lbl_titre, "TARER");
  lv_obj_t *lbl_rappel = lv_label_create(zone_inst);
  //lv_label_set_text(lbl_rappel, "Vérifiez que la prise\nest montée sur le banc");
  lv_label_set_long_mode(lbl_rappel, LV_LABEL_LONG_WRAP);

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
    lv_scr_load_anim(scr_parametres, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
  }, LV_EVENT_CLICKED, NULL);

  // Bas droite — LANCER
  lv_obj_t *btn_lancer = creer_tuile_btn(scr_tare, 1, 1, "LANCER", vert_ok);
  lv_obj_add_event_cb(btn_lancer, [](lv_event_t *e) {
    flagAutomateActif = 1;
    demarrer = 1;
    decompte = 0;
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
    /*
    for(int i = 0; i <indice; i++) {
      Serial.print(valeurs[i]);
    }
    */
    decompte = 0;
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

  lv_obj_add_event_cb(btn_pause, [](lv_event_t *e) {
    pauseDeliberee = !pauseDeliberee;
    lv_label_set_text(lbl_btn_pause, pauseDeliberee ? "REPRENDRE" : "PAUSE / ARRÊTER");
    // TODO : ouvrir msgbox confirmation arrêt si besoin
  }, LV_EVENT_CLICKED, NULL);
}

// ── PHOTOS ───────────────────────────────────────────────────────
void creer_scr_photos() {
  creer_grille_2x2(&scr_photos);

  // Haut gauche — info test
  lv_obj_t *zone_info = creer_zone_flex_colonne(scr_photos, 0, 0, 1, 1);
  lv_obj_set_flex_align(zone_info,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_nom = lv_label_create(zone_info);
  lv_label_set_text_fmt(lbl_nom, "TEST %s", idTest.c_str());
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
  lv_label_set_text_fmt(lbl_nom, "TEST %s", idTest.c_str());
  lv_obj_t *lbl_nb = lv_label_create(zone_info);
  lv_label_set_text_fmt(lbl_nb, "%d données", nbrDonnees);
  lv_obj_t *lbl_nav = lv_label_create(zone_info);
  lv_label_set_text(lbl_nav, "Appuyer pour d'autres tests");

  creer_tuile_btn(scr_donnees, 1, 0, "CLÉ USB", bleu_ciel);

  lv_obj_t *t = creer_tuile_btn(scr_donnees, 0, 1, "RETOUR", rouge_err);
  lv_obj_add_event_cb(t, [](lv_event_t *e) {
    lv_scr_load_anim(scr_menu, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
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

  lbl_raison_erreur = lv_label_create(zone_msg); // ← dynamique
  lv_label_set_text(lbl_raison_erreur, erreurTest.raison.c_str()); // ✅ %s, pas %d
  lv_label_set_long_mode(lbl_raison_erreur, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_color(lbl_raison_erreur, lv_color_white(), 0);

  // Haut droite — acquittement
  lv_obj_t *btn_ack = creer_tuile_btn(scr_erreur, 1, 0, "ACQUITTER", vert_ok);
  lv_obj_add_event_cb(btn_ack, [](lv_event_t *e) {
    erreurTest = {0, "Aucune"};
    lv_label_set_text(lbl_raison_erreur, "Aucune");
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
  lv_label_set_text_fmt(lbl_force_max_test_insertion, " Insertion : %.2f N", forceMaxTestInsertion); 
  lbl_cycle_max_insertion  = lv_label_create(zone_max);
  lv_label_set_text_fmt(lbl_cycle_max_insertion, "Au cycle %d", cycleMaxInsertion);
  //desinsertion
  lbl_force_max_test_desinsertion  = lv_label_create(zone_max); 
  lv_label_set_text_fmt(lbl_force_max_test_desinsertion, " Desinsertion : %.2f N", forceMaxTestDesinsertion); 
  lbl_cycle_max_desinsertion  = lv_label_create(zone_max);
  lv_label_set_text_fmt(lbl_cycle_max_desinsertion, "Au cycle %d", cycleMaxDesinsertion);

  // Haut droite — moyenne
  lv_obj_t *zone_moy = creer_zone_flex_colonne(scr_donnees_live, 1, 0, 1, 1);
  lv_obj_set_flex_align(zone_moy,
    LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lbl_moy_titre = lv_label_create(zone_moy);
  lv_label_set_text_fmt(lbl_moy_titre, "MOYENNE (%d cycles)", nbrMoyenne);
  //insertion
  lbl_moyenne_insertion = lv_label_create(zone_moy);
  lv_label_set_text_fmt(lbl_moyenne_insertion,"Insertion :  %.2f N", forceMoyenneTestInsertion); 
  //desinsertion
  lbl_moyenne_desinsertion = lv_label_create(zone_moy); 
  lv_label_set_text_fmt(lbl_moyenne_desinsertion, "Desinsertion : %.2f N", forceMoyenneTestDesinsertion); 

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
  lv_label_set_text_fmt(lbl_force_min_test_insertion, " Insertion : %.2f N", forceMinTestInsertion); 
  lbl_cycle_min_insertion  = lv_label_create(zone_min);
  lv_label_set_text_fmt(lbl_cycle_min_insertion, "Au cycle %d", cycleMinInsertion);
  //desinsertion
  lbl_force_min_test_desinsertion  = lv_label_create(zone_min); 
  lv_label_set_text_fmt(lbl_force_min_test_desinsertion, " Desinsertion : %.2f N", forceMinTestDesinsertion); 
  lbl_cycle_min_desinsertion  = lv_label_create(zone_min);
  lv_label_set_text_fmt(lbl_cycle_min_desinsertion, "Au cycle %d", cycleMinDesinsertion);
}

void 



//fonction pour gérer les leds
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


//pause entre les avance et recule
void pauseIdle() {
  //le relais s'active à l'état bas
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
}

//pause délibéréen, ou activée si erreur ou demande d'arrêt
void pauseNormale() {
  //le relais s'active à l'état bas
  digitalWrite(verinIn, HIGH);
  digitalWrite(verinOut, HIGH);
}



void avancer () {
  digitalWrite(verinOut, LOW);
  digitalWrite(verinIn, HIGH);
}

void reculer () {
  digitalWrite(verinIn, LOW);
  digitalWrite(verinOut, HIGH);

}
/*
void effectuerCycle() {
  avancer();
  cycle = 1;
}

*/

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
  static long unsigned currentMillis = millis();
  if (pauseDeliberee) {
    //  pauseNormale();
    actionActuelle = PAUSE;
  }
  else if(!flagAutomateActif) {
    arreter();
    actionActuelle = ETEINT;
  }
  switch(actionActuelle) { 
    case(ETEINT) : 
      // au démarrage
      if(flagAutomateActif && demarrer) {
        demarrage();
        actionActuelle = IDLE;
        break;
      }
      break;
    case (IDLE) :
      if(demarrer) {
        reculer();
        actionActuelle = RECULE;
        demarrer = 0;
        break;
      }
      break;
    
    case(AVANCE) : 
      break;


    case(RECULE) : 
      if(estEntreStable)  {
        estEntreStable = 0;
        arreter();
        flagAutomateActif = 0;
        actionActuelle = ETEINT;
      }
      break;
  }
}



void gererValeurs() {
  //pour l'insertion
  if(actionActuelle == AVANCE) {
    if(valeurCapteur - valeurInsertion > epsErreur) {
      valeurInsertion = valeurCapteur;
    }
  }
  else if (actionActuelle == RECULE) {
    if(valeurCapteur - valeurDesinsertion > -epsErreur) {
      valeurDesinsertion = valeurCapteur;
    }
  }

  
}
float calculForce(float valeurRaw) {
  //prend en compte le signe des floats
  return abs(valeurRaw*calibration + offset);  
}

void gererMinMaxTest() {
  //valeurs sans unité 
  //insertion
  if(actionActuelle == AVANCE ) {
    //max
    if(valeurInsertion - valeurMaxTestInsertion > epsErreur ) {
    valeurMaxTestInsertion = valeurInsertion;
    flagMaxIns = 1;
    cycleMaxInsertion = cyclesEffectues;
    }
    //min
    else if (valeurMinTestInsertion - valeurInsertion > epsErreur) {
      valeurMinTestInsertion = valeurInsertion;
      flagMinIns = 1;
      cycleMinInsertion = cyclesEffectues;

    }
    
  } 
  
  //desinsertion
  else if (actionActuelle == RECULE) {
    //max
    if(valeurMaxTestInsertion - valeurInsertion > epsErreur ) {
    valeurMaxTestInsertion = valeurInsertion;
    flagMaxDes = 1;
    cycleMaxDesinsertion = cyclesEffectues;

    }
    //min
    else if (valeurInsertion - valeurMinTestInsertion > epsErreur) {
      valeurMinTestInsertion = valeurInsertion;
      flagMinDes = 1;
      cycleMaxDesinsertion = cyclesEffectues;

    }
  }
}

void gererMoyenneTest() {
  static  int indice = 0;
  //faire attention au débordements, remettre l'indice à 0
  //insertion
  moyenneGlissanteInsertion[indice] = valeurInsertion;
  //desinsertion
  moyenneGlissanteDesinsertion[indice] = valeurDesinsertion;
  indice++;
  

}
void gererValeursSDRAM() {
  //écrire les valeurs de force tous les cycles si elle changent(qui viennent de gererValeursClean)
  
  // tous les n cycles, rappatrier le tableau de la SDRAM pour le formater et l'écrire sur le fichier CSV sur la clé USB
  //on efface le buffer et ainsi de suite

}
void creerFichierTexte() {

}




// ISR pour les capteurs ILS

void ILSIn() {
  estEntre = !estEntre;
  estEntreStable = 1;
}

void ILSOut() { 
  estSorti =! estSorti;
  estSortiStable = 1;
}

void afficherMemoireLVGL()
{
    lv_mem_monitor_t moniteur;

    lv_mem_monitor(&moniteur);

    Serial.print("LVGL RAM utilisee : ");
    Serial.print(moniteur.used_pct);
    Serial.println("%");

    Serial.print("LVGL RAM libre : ");
    Serial.println(moniteur.free_size);

    Serial.print("Plus gros bloc libre : ");
    Serial.println(moniteur.free_biggest_size);

    Serial.print("Fragmentation : ");
    Serial.print(moniteur.frag_pct);
    Serial.println("%");

    Serial.println("--------------------");
}

//se lance au début du programme
void initialiserSDRAM() {
  //adresse de départ
  SDRAM.begin(adresse);
  //afficher l'adresse de détail
  

}