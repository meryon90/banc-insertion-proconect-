// intitialisation minimale pour lvgl

#include "lvgl.h"
#include "Arduino_H7_Video.h"
#include "Arduino_GigaDisplayTouch.h"

//######CONSTANTES########
const int delai_debut = 10000;


long cyclesAFaire;
long cyclesEffectues;
int decompte = 10;
String idTest = "Test 1";
int nbrPhotos = 0;
int nbrDonnees = 0;
int dureePauseNormale = 1000;
double intervalleMin = 0;
double intervalleMax = 1000;
int nbrMoyenne = 10;
struct dureePause {int option; String texte;};
struct cadencePhotos {int option; String texte;};
struct stockage {int option; String texte;};
struct erreur {int code; String raison;};
char choixStockagePhotos;
char choixStockageDonnees; 
erreur erreurTest;
stockage choixStockage;
cadencePhotos choixPhotos;
dureePause choixPause;

int optionsPause[] = {0, 1, 2, 5};
int t_pause[] = {1, 2, 5};
double choixIntervalleMin = 0;
double choixIntervalleMax = 0;
String choixPrise;
double valeurForce = 0;
double forceMin;
double forceMax;
double moyenneGlissante = 0;
//en seconde
long dureeCycle = 4;
long tempsRestant = (cyclesAFaire - cyclesEffectues) * dureeCycle;
int cycleMax =0;
int cycleMin = 0;
bool clavierNum = 0;


lv_color_t blanc_casse = lv_color_hex(0xF5F5F0);
lv_color_t bleu_fonce  = lv_color_hex(0x1A55FF);
lv_color_t gris_clair  = lv_color_hex(0xCEFBFF); // CEFB en RGB565
lv_color_t bleu_ciel   = lv_color_hex(0x2C6FBB);
lv_color_t rouge_err   = lv_color_hex(0xD32F2F);
lv_color_t vert_ok     = lv_color_hex(0x388E3C);

Arduino_H7_Video    Display(800, 480, GigaDisplayShield);
Arduino_GigaDisplayTouch touch;


void setup() {
  Serial.begin(115200);
  if(Display.begin()) {
    digitalWrite(LEDB, LOW);
  }
  touch.begin();
  
  //Variables globales, pointeur vers les écrans

  
  lv_scr_load(grille_menu);

}



void loop() {
  //OBLIGATOIRE dans le loop, gère toute l'IHM
  lv_timer_handler();
  
  
  
  
  
}


void grille_menu() {
  lv_obj_t *scr_menu = lv_obj_create(NULL);
  lv_obj_set_size(scr_menu,800, 480);

  static lv_coord_t col_dsc[] = {LV_PCT(50), LV_PCT(50), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_PCT(50), LV_PCT(50), LV_GRID_TEMPLATE_LAST};

  lv_obj_set_layout(scr_menu, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_menu, col_dsc, row_dsc);

  // On place les 4 tuiles
  const char *noms[] = {"LANCER DES TESTS", "PHOTOS", " ", "DONNEES"};
  lv_obj_t *tuile;
  lv_obj_t *label;
  
  //tuile en haut à gauche
  tuile = lv_btn_create(scr_menu);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 0, 1,
                              LV_GRID_ALIGN_STRETCH, 0, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "LANCER DES TESTS");
  lv_obj_center(label);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_cycles();

  }, LV_EVENT_RELEASED, NULL); 

  //tuile en haut à droite
  tuile = lv_btn_create(scr_menu);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 1, 1,
                              LV_GRID_ALIGN_STRETCH, 0, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "PHOTOS");
  lv_obj_center(label);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_photos();

  }, LV_EVENT_RELEASED, NULL);


  //tuile en bas à droite (vide)
  tuile = lv_btn_create(scr_menu);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 0, 1,
                              LV_GRID_ALIGN_STRETCH, 1, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "  " );
  lv_obj_center(label);

  //tuile en bas à droite
  tuile = lv_btn_create(scr_menu);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 1, 1,
                              LV_GRID_ALIGN_STRETCH, 1, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "DONNEES");
  lv_obj_center(label);
  
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_donnees();

  }, LV_EVENT_RELEASED, NULL);
  
}



void grille_cycles () {
  lv_obj_t *scr_cycles = lv_obj_create(NULL);
  lv_obj_set_size(scr_cycles, 800, 480);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_cycles, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_cycles, col_dsc, row_dsc);
  
  lv_obj_t *tuile;
  lv_obj_t *label;
  
  //tuile en haut à gauche
  tuile = lv_btn_create(scr_cycles);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 0, 1,
                              LV_GRID_ALIGN_STRETCH, 0, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "TEST COMPLET");
  lv_obj_center(label);
  
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL); 

  //tuile en haut à droite
  tuile = lv_btn_create(scr_cycles);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 1, 1,
                              LV_GRID_ALIGN_STRETCH, 0, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "CYCLE UNIQUE");
  lv_obj_center(label);
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL);


  //tuile en bas à droite (vide)
  tuile = lv_btn_create(scr_cycles);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 0, 1,
                              LV_GRID_ALIGN_STRETCH, 1, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "RETOUR" );
  lv_obj_center(label);

  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_menu();

  }, LV_EVENT_RELEASED, NULL);


  //tuile en bas à droite
  tuile = lv_btn_create(scr_cycles);
  lv_obj_set_grid_cell(tuile, LV_GRID_ALIGN_STRETCH, 1, 1,
                              LV_GRID_ALIGN_STRETCH, 1, 1);
  // créé le label pour la tuile
  label = lv_label_create(tuile);
  lv_label_set_text(label, "CYCLE MANUEL");
  lv_obj_center(label);
  
  lv_obj_add_event_cb(tuile, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL);
  

}


  
void grille_parametres () {
  
  lv_obj_t *scr_parametres = lv_obj_create(NULL);
  //désactive le scroll 
  lv_obj_set_scroll_dir(scr_parametres, LV_DIR_NONE);
  lv_obj_set_size(scr_parametres, Display.width(), Display.height());

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  
  lv_obj_set_layout(scr_parametres, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_parametres, col_dsc, row_dsc);
  
  //tuile en haut à gauche
  lv_obj_t *tuile_tare = lv_btn_create(scr_parametres);
  lv_obj_set_grid_cell(tuile_tare, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1 
  );
  lv_obj_t *label = lv_label_create(tuile_tare);
  lv_label_set_text(label, "TARER PUIS LANCER");
  lv_obj_center(label);

  lv_obj_add_event_cb(tuile_tare, [](lv_event_t *e) {
    grille_tare();

  }, LV_EVENT_RELEASED, NULL);
  
  //tuile en haut à droite 
  lv_obj_t *btn_parametres_cycle = lv_btn_create(scr_parametres);
  lv_obj_t *tuile_parametres_cycle = lv_obj_create(scr_parametres);
  
  lv_obj_set_grid_cell(tuile_parametres_cycle, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  
  // espacement de 30 pixels entre les lignes
  lv_obj_set_style_pad_row(tuile_parametres_cycle, 30, 0);
  lv_obj_set_layout(tuile_parametres_cycle , LV_LAYOUT_FLEX); 
  lv_obj_set_flex_flow(tuile_parametres_cycle, LV_FLEX_FLOW_COLUMN);
  
  lv_obj_set_flex_align(tuile_parametres_cycle, 
    LV_FLEX_ALIGN_START,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );
  
  //on active le scroll vertical
  lv_obj_set_scroll_dir(tuile_parametres_cycle, LV_DIR_VER);
  //show la scrollbar
  lv_obj_set_scrollbar_mode(tuile_parametres_cycle, LV_SCROLLBAR_MODE_ON);

  lv_obj_t *lbl_titre = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text(lbl_titre, "PARAMETRES DE CYCLE");
  
  lv_obj_t *lbl_test_precedent = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_test_precedent, "Test %s", idTest.c_str());

  lv_obj_t *lbl_nombre_cycles = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_nombre_cycles, "Nombre de cycles : \n %d", cyclesAFaire);

  lv_obj_t *lbl_pause = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_pause, "Durée des pauses :\n %d", choixPause.texte.c_str());

  lv_obj_t *lbl_photos = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_photos, "Cadence des photos :\n %d", choixPhotos.texte.c_str());

  lv_obj_t *lbl_intervalle_force = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_intervalle_force, "Intervalle de force :\n %.2f N - %.2f N ou %s", choixIntervalleMin, choixIntervalleMax, choixPrise);

  lv_obj_set_grid_cell(btn_parametres_cycle, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  
  lv_obj_add_event_cb(btn_parametres_cycle, [](lv_event_t *e) {
    parametres_cycle();

  }, LV_EVENT_RELEASED, NULL);

  //tuile en bas à droite
  lv_obj_t *btn_parametres_donnees = lv_btn_create(scr_parametres);
  lv_obj_t *tuile_parametres_donnees = lv_obj_create(scr_parametres);
  

  //on active le scroll vertical
  lv_obj_set_scroll_dir(tuile_parametres_donnees, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(tuile_parametres_donnees, LV_SCROLLBAR_MODE_ON);
  lv_obj_set_grid_cell(tuile_parametres_donnees, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_set_grid_cell(btn_parametres_donnees, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  // espacement de 30 pixels entre les lignes
  lv_obj_set_style_pad_row(tuile_parametres_donnees, 30, 0);
  lv_obj_set_layout(tuile_parametres_donnees , LV_LAYOUT_FLEX); 
  lv_obj_set_flex_flow(tuile_parametres_donnees, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tuile_parametres_donnees, 
    LV_FLEX_ALIGN_START,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  lv_obj_t *lbl_photos_stockage = lv_label_create(tuile_parametres_donnees);
  lv_label_set_text_fmt(lbl_photos_stockage, "Stockage des photos : \n %s ", choixStockagePhotos );

  lv_obj_t *lbl_donnees = lv_label_create(tuile_parametres_donnees);
  lv_label_set_text_fmt(lbl_donnees, "Stockage des données : \n %s ", choixStockageDonnees);
  
  lv_obj_add_event_cb(btn_parametres_donnees, [](lv_event_t *e) {
    parametres_donnees();

  }, LV_EVENT_RELEASED, NULL);
  
  // tuile en bas à gauche
  lv_obj_t *tuile_retour = lv_btn_create(scr_parametres);
  //on active le scroll vertical
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *lbl_retour = lv_label_create(tuile_retour);
  lv_label_set_text(lbl_retour,"ERREUR");
  lv_obj_center(lbl_retour);

  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_cycles();

  }, LV_EVENT_RELEASED, NULL);
  
}


void parametres_cycle () {
  lv_obj_t *scr = lv_obj_create(NULL);

  //désactive le scroll
  //lv_obj_set_scroll_dir(scr, LV_DIR_NONE);
  lv_obj_set_size(scr, 800, 480);
 
  static lv_coord_t col_dsc[] = {220, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr, col_dsc, row_dsc);

  //tuile en bas à gauche 
  lv_obj_t *tuile_retour = lv_btn_create(scr);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *lbl_retour = lv_label_create(tuile_retour);
  lv_label_set_text(lbl_retour, "RETOUR");
  lv_obj_center(lbl_retour);
  
  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL);

  // tuile droite 
  lv_obj_t *tuile_parametres_cycle = lv_obj_create(scr);
  
  lv_obj_set_grid_cell(tuile_parametres_cycle, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 2       //occupde deux rows
  );

  //espacement de 10 px entre les lignes
  lv_obj_set_style_pad_row(tuile_parametres_cycle, 10, 0);
  lv_obj_set_layout(tuile_parametres_cycle , LV_LAYOUT_FLEX); 
  lv_obj_set_flex_flow(tuile_parametres_cycle, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tuile_parametres_cycle, 
    LV_FLEX_ALIGN_START,
    LV_FLEX_ALIGN_CENTER, 
    LV_FLEX_ALIGN_CENTER
  );
  
  lv_obj_set_scroll_dir(tuile_parametres_cycle, LV_DIR_VER);
  
  //##### faire des blocs pour que les titres et leurs options soient collées avec des fonts et tailles diff
  //si l'user ouvre le clavier numérique
  if(clavierNum) {
    static const char *numpad_map[] = {
    "1", "2", "3", "\n",
    "4", "5", "6", "\n",
    "7", "8", "9", "\n",
    "+10", "0", "-10", "\n",
    LV_SYMBOL_BACKSPACE, "OK", ""
    };
    lv_obj_t *numpad = lv_btnmatrix_create(tuile_parametres_cycle);
    lv_btnmatrix_set_map(numpad, numpad_map);
    
  }
  lv_obj_t *lbl_titre = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text(lbl_titre, "PARAMETRES DE CYCLE : ");
  
  lv_obj_t *lbl_test_precedent = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_test_precedent, "Test : %s", idTest.c_str());
  //bloc cycles
  

  lv_obj_t *lbl_cycle = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text(lbl_cycle, "Nombre de cycles : ");
  
  lv_obj_t *bloc_cycles = lv_obj_create(tuile_parametres_cycle);
  lv_obj_set_size(bloc_cycles, 580, 100);
  lv_obj_set_layout(bloc_cycles, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_cycles, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_cycles,
    LV_FLEX_ALIGN_SPACE_EVENLY,  
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );
  lv_obj_t *lbl_valeur = lv_label_create(bloc_cycles);
  lv_label_set_text_fmt(lbl_valeur,"%d", cyclesAFaire);
  lv_obj_t *btn_modifier = lv_btn_create(bloc_cycles);
  lv_obj_t *lbl_modifier= lv_label_create(btn_modifier);
  lv_label_set_text(lbl_modifier, "Modifier");
  
  //bloc pause
  lv_obj_t *lbl_pause = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text(lbl_pause, " Durée des pauses : %d ");

  lv_obj_t *bloc_pause = lv_obj_create(tuile_parametres_cycle);
  lv_obj_set_size(bloc_pause, 580, 100);
  lv_obj_set_layout(bloc_pause, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_pause, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_pause,
    LV_FLEX_ALIGN_SPACE_EVENLY,  
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );
  

  lv_obj_t *btn_options = lv_btn_create(bloc_pause);
  lv_obj_t *label = lv_label_create(btn_options);
  lv_label_set_text_fmt(label,"%s", choixPause.texte);

  lv_obj_t *btn_modifier_pause = lv_btn_create(bloc_pause);
  lv_obj_t *lbl_modifier_pause = lv_label_create(btn_modifier_pause);
  lv_label_set_text(lbl_modifier_pause, "Personnailsé");

  
  //bloc photos
  lv_obj_t *lbl_photos = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text_fmt(lbl_photos, " Cadence des photos : %s ", choixPhotos.texte.c_str());

  lv_obj_t *bloc_photos = lv_obj_create(tuile_parametres_cycle);
  lv_obj_set_size(bloc_photos, 580, 100);
  lv_obj_set_layout(bloc_photos, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_photos, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_photos,
    LV_FLEX_ALIGN_SPACE_EVENLY,  
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  // options et checkboxes

  const char *options[] = {"A chaque erreur", "A chaque pic de force", "Tous les 100 cycles", "Tous les n cycles"};
  for (int i = 0; i<4; i++) {
    lv_obj_t *cb_option = lv_checkbox_create(bloc_photos);
    lv_checkbox_set_text(cb_option, options[i]);
    // ### faire le cas ou l'user décide de choisir une option perso
  }


  // bloc force 
  lv_obj_t *lbl_intervalle_force = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text(lbl_intervalle_force, "Intervalle de force : ");

  lv_obj_t *bloc_force = lv_obj_create(tuile_parametres_cycle);
  lv_obj_set_size(bloc_force, 580, 100);
  lv_obj_set_layout(bloc_force, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_force, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_force,
    LV_FLEX_ALIGN_SPACE_EVENLY,  
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );


  lv_obj_t *lbl_min = lv_label_create(bloc_force);
  lv_label_set_text(lbl_min, "Valeur min : ");

  lv_obj_t *btn_min = lv_btn_create(bloc_force);
  lv_obj_t *lbl_btn = lv_label_create(btn_min);

  lv_label_set_text_fmt(lbl_btn, "%.2f N", choixIntervalleMin);

  
  lv_obj_t *lbl_max = lv_label_create(bloc_force);
  lv_label_set_text(lbl_max, "Valeur max: ");

  lv_obj_t *btn_max = lv_btn_create(bloc_force);
  lv_obj_t *lbl_valeur_max = lv_label_create(btn_max);
  lv_label_set_text_fmt(lbl_valeur_max, "%.2f", choixIntervalleMax);
  
  lv_obj_t *label_rappel = lv_label_create(tuile_parametres_cycle);
  lv_label_set_text(label_rappel,"Appuyez sur les boutons pour changer la valeur");


  //### faire en sorte que le preset d'une prise en particulier soit reconnu aux valeurs de force
  lv_obj_update_layout(scr);
  Serial.print("hauteur objet = ");
  Serial.println(lv_obj_get_height(tuile_parametres_cycle));

  Serial.print("hauteur contenu = ");
  Serial.println(lv_obj_get_content_height(tuile_parametres_cycle));
  
  //affiche l'écran
  lv_scr_load(scr);
}






void parametres_donnees () {
  lv_obj_t *scr = lv_obj_create(NULL);
  //désactive le scroll
  lv_obj_set_scroll_dir(scr, LV_DIR_NONE);
  lv_obj_set_size(scr, 800, 480);
 
  static lv_coord_t col_dsc[] = {220, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr, col_dsc, row_dsc);

  //tuile gauche
  lv_obj_t *tuile_retour = lv_btn_create(scr);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *lbl_retour = lv_label_create(tuile_retour);
  lv_label_set_text(lbl_retour, "RETOUR");
  lv_obj_center(lbl_retour);

  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL);




  // tuile droite 
  lv_obj_t *tuile_parametres_donnees = lv_obj_create(scr);
  lv_obj_set_scroll_dir(tuile_parametres_donnees, LV_DIR_VER);
  lv_obj_set_grid_cell(tuile_parametres_donnees, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 2       //occupde deux rows
  );
  lv_obj_set_layout(tuile_parametres_donnees, LV_LAYOUT_FLEX);
  //espacement de 10 px entre les lignes
  lv_obj_set_style_pad_row(tuile_parametres_donnees, 10, 0);
  lv_obj_set_layout(tuile_parametres_donnees , LV_LAYOUT_FLEX); 
  lv_obj_set_flex_flow(tuile_parametres_donnees, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tuile_parametres_donnees, 
    LV_FLEX_ALIGN_START,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  lv_obj_t *lbl_titre = lv_label_create(tuile_parametres_donnees);
  lv_label_set_text(lbl_titre, "Stockage des photos : ");

  lv_obj_t *bloc_photos = lv_obj_create(tuile_parametres_donnees);
  lv_obj_set_size(bloc_photos, 580, 100);
  lv_obj_set_layout(bloc_photos, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_photos, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_photos,
    LV_FLEX_ALIGN_SPACE_EVENLY,  
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  lv_obj_t *cb_option1 = lv_checkbox_create(bloc_photos);
  lv_checkbox_set_text(cb_option1, "Serveur");

  lv_obj_t *cb_option2 = lv_checkbox_create(bloc_photos);
  lv_checkbox_set_text(cb_option2, "Clé USB");


  lv_obj_t *lbl_titre2 = lv_label_create(tuile_parametres_donnees);
  lv_label_set_text(lbl_titre2, "Stockage des photos : ");

  lv_obj_t *bloc_force = lv_obj_create(tuile_parametres_donnees);
  lv_obj_set_size(bloc_force, 580, 100);
  lv_obj_set_layout(bloc_force, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(bloc_force, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bloc_force,
    LV_FLEX_ALIGN_SPACE_EVENLY,  
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  lv_obj_t *cb_option1_force = lv_checkbox_create(bloc_force);
  lv_checkbox_set_text(cb_option1_force, "Serveur");

  lv_obj_t *cb_option2_force = lv_checkbox_create(bloc_force);
  lv_checkbox_set_text(cb_option2_force, "Clé USB");

  
}






void grille_tare () {
  lv_obj_t *scr_tare = lv_obj_create(NULL);
  lv_obj_set_size(scr_tare,800, 480);
  lv_obj_set_layout(scr_tare, LV_LAYOUT_GRID);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
 
  
  lv_obj_set_grid_dsc_array(scr_tare, col_dsc, row_dsc);
  // tuile d'en haut à gauche
  lv_obj_t *tuile_tare = lv_btn_create(scr_tare);
  lv_obj_set_grid_cell(tuile_tare, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_set_layout(tuile_tare, LV_LAYOUT_FLEX); 
  lv_obj_set_flex_flow(tuile_tare, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_tare, 
    LV_FLEX_ALIGN_SPACE_EVENLY,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  lv_obj_t *lbl_titre = lv_label_create(tuile_tare);
  lv_label_set_text(lbl_titre, "TARER");

  lv_obj_t *lbl_rappel = lv_label_create(tuile_tare);
  lv_label_set_text(lbl_rappel, "Vérifiez que la prise est montée sur le banc");
  
  //tuile d'en haut à droite
  lv_obj_t *tuile_force = lv_obj_create(scr_tare);
  lv_obj_set_grid_cell(tuile_force, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1 
  );

  lv_obj_set_layout(tuile_force, LV_LAYOUT_FLEX); 
  lv_obj_set_flex_flow(tuile_tare, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_force, 
    LV_FLEX_ALIGN_SPACE_EVENLY,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );

  lv_obj_t *lbl_titre_force = lv_label_create(tuile_force);
  lv_label_set_text(lbl_titre_force, "FORCE");

  lv_obj_t *lbl_valeur = lv_label_create(tuile_force);
  lv_label_set_text_fmt(lbl_valeur, "%.2f N",valeurForce);

  //tuile en bas à gauche

  lv_obj_t *tuile_retour = lv_btn_create(scr_tare);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1 
  );
  lv_obj_t *label = lv_label_create(tuile_retour);
  lv_label_set_text(label, "RETOUR");
  lv_obj_center(label);

  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL);

  //tuile en bas à droite 
  lv_obj_t *tuile_lancer = lv_btn_create(scr_tare);
  lv_obj_set_grid_cell(tuile_lancer, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1 
  );
  lv_obj_t * lbl_lancer = lv_label_create(tuile_lancer);
  lv_label_set_text(lbl_lancer, "LANCER");
  lv_obj_center(lbl_lancer);

  lv_obj_add_event_cb(tuile_lancer, [](lv_event_t *e) {
    grille_debut();

  }, LV_EVENT_RELEASED, NULL);
}
 






void grille_debut() {
  lv_obj_t *ecran_debut = lv_obj_create(NULL);
  lv_obj_set_size(ecran_debut,800, 480);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};

  lv_obj_set_layout(ecran_debut, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(ecran_debut, col_dsc, row_dsc);

  // On place les tuiles
  // tuile d'en haut à gauche pour le texte "Initialisation"
  lv_obj_t *tuile_texte = lv_obj_create(ecran_debut);
  lv_obj_set_grid_cell(tuile_texte, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_t *label = lv_label_create(tuile_texte);
  
  //#### faire en sorte que le texte s'anime ou du moins les points
  lv_label_set_text(label,"Initialisation ");
  lv_obj_center(label);

  //tuile pour la barre de progression pour le début du cycle
  lv_obj_t *tuile_barre = lv_obj_create(ecran_debut);
  lv_obj_set_grid_cell(tuile_barre, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_t *barre_decompte = lv_bar_create(tuile_barre);
  lv_obj_set_size(barre_decompte, 300, 30);
  //met la barre au milieu de la tuile Insh'allah
  lv_obj_center(barre_decompte);
  //style, peut être mêtre en canon
  lv_bar_set_value(barre_decompte,decompte,LV_ANIM_ON);
  lv_bar_set_range(barre_decompte, 0, delai_debut);
  lv_obj_set_style_bg_color(barre_decompte, vert_ok, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(barre_decompte, blanc_casse, LV_PART_MAIN);


  // tuile de retour
  lv_obj_t *tuile_retour = lv_btn_create(ecran_debut);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *label_retour = lv_label_create(tuile_retour);
  lv_label_set_text(label_retour, "RETOUR");
  lv_obj_center(label_retour); 


  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_parametres();

  }, LV_EVENT_RELEASED, NULL);
}






void grille_fonctionnement() {
  
  lv_obj_t *ecran_fonctionnement = lv_obj_create(NULL);
  lv_obj_set_size(ecran_fonctionnement, 800, 480);
  
  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
 
  lv_obj_set_layout(ecran_fonctionnement, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(ecran_fonctionnement, col_dsc, row_dsc);
  
  lv_obj_t *tuile_compteur = lv_obj_create(ecran_fonctionnement);
  lv_obj_set_grid_cell(tuile_compteur, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 2
  );
  lv_obj_set_layout(tuile_compteur, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tuile_compteur, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tuile_compteur, 
                        LV_FLEX_ALIGN_SPACE_EVENLY,
                        LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  
  //créé la tuile pour le compteur et le temps restant approximatif
  lv_obj_t *titre = lv_label_create(tuile_compteur);
  lv_label_set_text(titre, "Cycles effectués");

  lv_obj_t *compteur = lv_obj_create(tuile_compteur);
  lv_obj_t *label = lv_label_create(compteur);
  lv_obj_center(label);
  lv_label_set_text_fmt(label, "%d / %d", cyclesEffectues, cyclesAFaire);
  
  // créé le label pour la tuile
  lv_obj_t *barre = lv_bar_create(tuile_compteur);
  lv_bar_set_range(barre, 0, cyclesAFaire);
  lv_bar_set_value(barre, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(barre, blanc_casse, LV_PART_MAIN);
  lv_obj_set_style_bg_color(barre, vert_ok, LV_PART_INDICATOR);
  // à copier dans le main
  lv_bar_set_value(barre, cyclesEffectues, LV_ANIM_ON);


  lv_obj_t *temps_restant = lv_label_create(tuile_compteur);
  lv_label_set_text_fmt(temps_restant, "Temps restant : ~ %d ", tempsRestant);

  // tuile en haut à droit

  lv_obj_t *tuile_live = lv_btn_create(ecran_fonctionnement);
  lv_obj_set_grid_cell(tuile_live, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );

  lv_obj_t *lbl_live = lv_label_create(tuile_live);
  lv_label_set_text(lbl_live, "DONNEES LIVE");
  lv_obj_center(lbl_live);


  lv_obj_add_event_cb(tuile_live, [](lv_event_t *e) {
    grille_donnees_live();

  }, LV_EVENT_RELEASED, NULL);

  // tuile en bas à droite

  lv_obj_t *tuile_pause = lv_btn_create(ecran_fonctionnement);
  lv_obj_set_grid_cell(tuile_pause,
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1     //row du bas
  );
  lv_obj_t *label2 = lv_label_create(tuile_pause);
  lv_label_set_text_fmt(label2, "METTRE EN PAUSE OU ARRÊTER"); 
  //comportement si texte trop long
  lv_label_set_long_mode(label2,LV_LABEL_LONG_WRAP);
  lv_obj_center(label2);

  //## faire la fenêtre modale, faire un callbak pusiqu'il faut mettre en pause le cycle
  
}





void grille_photos () {
  lv_obj_t *ecran_photos = lv_obj_create(NULL);
  lv_obj_set_size(ecran_photos,800, 480);
  

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(ecran_photos, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(ecran_photos, col_dsc, row_dsc);
  // On place les 4 tuiles
  lv_obj_t *tuile_test = lv_btn_create(ecran_photos);
  lv_obj_set_grid_cell(tuile_test, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_set_layout(tuile_test, LV_LAYOUT_FLEX); 
  //avec retour à la ligne
  lv_obj_set_flex_flow(tuile_test, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_test, 
                        LV_FLEX_ALIGN_SPACE_EVENLY,
                        LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);      // alignement des lignes si WRAP
  // espacement entre les collonnes
  lv_obj_set_style_pad_column(tuile_test, 10, 0);

  lv_obj_t *nom_test = lv_label_create(tuile_test);
  lv_label_set_text_fmt(nom_test, "TEST %s", idTest.c_str()); 

  
  lv_obj_t *nbr_photos = lv_label_create(tuile_test);
  lv_label_set_text_fmt(nbr_photos, "%d Photos" , nbrPhotos);

  lv_obj_t *label = lv_label_create(tuile_test);
  lv_label_set_text(label, "Appuyer pour d'autres tests");


  lv_obj_t *tuile_USB = lv_btn_create(ecran_photos);
  lv_obj_set_grid_cell(tuile_USB, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_t *label_usb = lv_label_create(tuile_USB);
  lv_label_set_text(label_usb, "CLE USB");
  lv_obj_center(label_usb);




  lv_obj_t *tuile_retour = lv_btn_create(ecran_photos);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *label_retour = lv_label_create(tuile_retour);
  lv_label_set_text(label_retour,"RETOUR");
  lv_obj_center(label_retour);

  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_menu();

  }, LV_EVENT_RELEASED, NULL);


  lv_obj_t *tuile_serveur = lv_btn_create(ecran_photos);
  lv_obj_set_grid_cell(tuile_serveur, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *label_serveur = lv_label_create(tuile_serveur);
  lv_label_set_text(label_serveur,"SERVEUR");
  lv_obj_center(label_serveur);
}


void grille_donnees () {
  lv_obj_t *ecran_donnees = lv_obj_create(NULL);
  lv_obj_set_size(ecran_donnees,800, 480);
  

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(ecran_donnees, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(ecran_donnees, col_dsc, row_dsc);
  // On place les 4 tuiles
  lv_obj_t *tuile_test = lv_btn_create(ecran_donnees);
  lv_obj_set_grid_cell(tuile_test, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_set_layout(tuile_test, LV_LAYOUT_FLEX); 
  //avec retour à la ligne
  lv_obj_set_flex_flow(tuile_test, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_test, 
                        LV_FLEX_ALIGN_SPACE_EVENLY,
                        LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);      // alignement des lignes si WRAP
  // espacement entre les collonnes
  lv_obj_set_style_pad_column(tuile_test, 10, 0);

  lv_obj_t *nom_test = lv_label_create(tuile_test);
  lv_label_set_text_fmt(nom_test, "TEST %s", idTest.c_str()); 

  
  lv_obj_t *nbr_photos = lv_label_create(tuile_test);
  lv_label_set_text_fmt(nbr_photos, "%d Donnees" , nbrDonnees);

  lv_obj_t *label = lv_label_create(tuile_test);
  lv_label_set_text(label, "Appuyer pour d'autres tests");


  lv_obj_t *tuile_USB = lv_btn_create(ecran_donnees);
  lv_obj_set_grid_cell(tuile_USB, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_t *label_usb = lv_label_create(tuile_USB);
  lv_label_set_text(label_usb, "CLE USB");
  lv_obj_center(label_usb);




  lv_obj_t *tuile_retour = lv_btn_create(ecran_donnees);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *label_retour = lv_label_create(tuile_retour);
  lv_label_set_text(label_retour,"RETOUR");
  lv_obj_center(label_retour);


  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_menu();

  }, LV_EVENT_RELEASED, NULL);


  lv_obj_t *tuile_serveur = lv_btn_create(ecran_donnees);
  lv_obj_set_grid_cell(tuile_serveur, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *label_serveur = lv_label_create(tuile_serveur);
  lv_label_set_text(label_serveur,"SERVEUR");
  lv_obj_center(label_serveur);
}





void grille_erreur() {
  lv_obj_t *scr_erreur = lv_obj_create(NULL);
  lv_obj_set_size(scr_erreur, 800, 480);
  
  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_erreur, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_erreur, col_dsc, row_dsc);
  
  

  lv_obj_t *tuile_erreur = lv_obj_create(scr_erreur);
  lv_obj_set_grid_cell(tuile_erreur, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 2
  );
  lv_obj_set_layout(tuile_erreur, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tuile_erreur, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tuile_erreur, 
                        LV_FLEX_ALIGN_SPACE_EVENLY,
                        LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  
  lv_obj_t *lbl_titre = lv_label_create(tuile_erreur);
  lv_label_set_text(lbl_titre, "ERREUR");
  lv_obj_center(lbl_titre);

  lv_obj_t *lbl_raison = lv_label_create(tuile_erreur);
  lv_label_set_text_fmt(lbl_raison, "%d", erreurTest.raison.c_str());

  //tuile en haut à droite

  lv_obj_t *tuile_acquittement = lv_btn_create(scr_erreur);
  lv_obj_set_grid_cell(tuile_acquittement,
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_t * label = lv_label_create(tuile_acquittement);
  lv_label_set_text(label,"Acquittement");
  lv_obj_center(label);



  //##faire la fenêtre modale pour reprendre le test
}





void grille_donnees_live() {
  lv_obj_t * scr_donnees = lv_obj_create(NULL);
  lv_obj_set_size(scr_donnees,800, 480);
  

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_layout(scr_donnees, LV_LAYOUT_GRID);
  lv_obj_set_grid_dsc_array(scr_donnees, col_dsc, row_dsc);

  //tuile en haut à gauche
  lv_obj_t *tuile_max = lv_obj_create(scr_donnees);
  lv_obj_set_grid_cell(tuile_max, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_set_layout(tuile_max, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tuile_max, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_max, 
    LV_FLEX_ALIGN_SPACE_EVENLY,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );
  
  lv_obj_t *label = lv_label_create(tuile_max);
  lv_label_set_text(label, "Max : ");
  lv_obj_t *lbl_no_cycle = lv_label_create(tuile_max);
  lv_label_set_text_fmt(lbl_no_cycle, "Au %d cycle", cycleMax);
  lv_obj_t *lbl_valeur = lv_label_create(tuile_max);
  // l'actualisation se fera après
  lv_label_set_text_fmt(lbl_valeur, "%d", forceMax);

  //tuile en haut à droite
  lv_obj_t *tuile_moyenne = lv_obj_create(scr_donnees);
  lv_obj_set_grid_cell(tuile_moyenne, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 0, 1
  );
  lv_obj_set_layout(tuile_moyenne, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tuile_moyenne, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_moyenne, 
    LV_FLEX_ALIGN_SPACE_EVENLY,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );
  
  lv_obj_t *label_moyenne = lv_label_create(tuile_moyenne);
  lv_label_set_text(label_moyenne, "Moyenne glissante : ");
  lv_obj_t *lbl_nb_cycle = lv_label_create(tuile_moyenne);
  lv_label_set_text_fmt(lbl_nb_cycle, "Pour %d cycles ", nbrMoyenne );
  lv_obj_t *lbl_valeur_moyenne = lv_label_create(tuile_moyenne);
  // l'actualisation se fera après
  lv_label_set_text_fmt(lbl_valeur_moyenne, "%d", moyenneGlissante);



  //tuile en bas à gauche
  lv_obj_t *tuile_retour = lv_btn_create(scr_donnees);
  lv_obj_set_grid_cell(tuile_retour, 
    LV_GRID_ALIGN_STRETCH, 0, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_t *label_retour = lv_label_create(tuile_retour);
  lv_label_set_text(label_retour, "RETOUR");


  lv_obj_add_event_cb(tuile_retour, [](lv_event_t *e) {
    grille_fonctionnement();

  }, LV_EVENT_RELEASED, NULL);


  //tuile en bas à droite
  lv_obj_t *tuile_min = lv_obj_create(scr_donnees);
  lv_obj_set_grid_cell(tuile_min, 
    LV_GRID_ALIGN_STRETCH, 1, 1,
    LV_GRID_ALIGN_STRETCH, 1, 1
  );
  lv_obj_set_layout(tuile_min, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tuile_min, LV_FLEX_FLOW_COLUMN_WRAP);
  lv_obj_set_flex_align(tuile_min, 
    LV_FLEX_ALIGN_SPACE_EVENLY,
    LV_FLEX_ALIGN_CENTER,
    LV_FLEX_ALIGN_CENTER
  );
  
  lv_obj_t *label_min = lv_label_create(tuile_min);
  lv_label_set_text(label_min, " Min : ");
  lv_obj_t *lbl_no_cycle_min = lv_label_create(tuile_min);
  lv_label_set_text_fmt(lbl_no_cycle_min, "Au %d cycles ", cycleMin);
  lv_obj_t *lbl_valeur_min = lv_label_create(tuile_min);
  // l'actualisation se fera après
  lv_label_set_text_fmt(lbl_valeur_min, "%d", forceMin);

}  