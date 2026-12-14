#include <HX711_AD.h>
#include <EEPROM.h>

//Définition des broches

const int HX711_dout = 34;
const int HX711_sck = 38;

HX711_ADC LoadCell(HX711_dout, HX711_sck); 