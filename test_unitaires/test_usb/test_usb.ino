// permet de faire fonctionner l'arduino comme hôte USB
#include <Arduino_USBHostMbed5.h>

#include < DigitalOut.h>
//clé USB formatée en FAT32, ou exFAT ou FAT16
#include <FATFileSystem.h>

//msd = mass storage device
USBHostMSD msd;
// crée un système de fichier FAT (point de montage)
mbed::FATFileSystem usb("usb");

// crée une sortie numérique Mbed sur PC_6 avec une valeur initiale de 0
// mbed::DigitalOut pin5(PC_6, 0);

//initialisée à 1 ou HIGH
mbed::DigitalOut otg(PB_8, 1);


void setup() {
  
  Serial.begin(115200);
  
  digitalWrite(PA_15, HIGH);
  while(!Serial);

  msd.connect();
  
  while(!msd.connect()) {
    delay(1000);
  }

  Serial.println("Mou")

}