// le test est concluant et marche comme entendu, l'envoi de données digitales ou analogiques n'a pas été testé



#include <SPI.h>
#include <WiFi.h>


#include "arduino_secrets.h"


char ssid[] = SECRET_SSID;  
char pass[] = SECRET_PASS;
//seulement pour les réseaux WEP, pas pour les WPA modernes
//int keyIndex = 0;

int status = WL_IDLE_STATUS;
//crée un serveur TCP qui écoute sur le port 80
WiFiServer server(80);


void printWiFiStatus() {
  Serial.print("SSID : ");
  Serial.println(WiFi.SSID());


  //affiche l'adresse IP
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Adress : ");
  Serial.println(ip);

  //affiche la force du signla reçu 
  long rssi = WiFi.RSSI();
  Serial.print("force du signal : ");
  Serial.print(rssi);
  Serial.println(" dBm");
}
void setup() {
  //Initialise le port serial et attend son ouverture
  Serial.begin(115200);
  while(Serial) {
    ;
  }
  //check le WiFi
  if(WiFi.status() == WL_NO_MODULE) {
    Serial.println("COmmnunication avec le module WiFi ratée");

    while(true);
  }
  //tentative de connexion au réseau
  while (status != WL_CONNECTED) {
    Serial.print("Essai de connexion au SSID : ");
    Serial.println(ssid);
    //Connection effective au réseau WPA/WPA2 
    status = WiFi.begin(ssid, pass);
    delay(3000);
  }
  server.begin();
  //on est normalement connectés
  printWiFiStatus();
}



void loop() {
  //qq connecté??
  WiFiClient client = server.available();
  //qq s'est connecté
  if(client) {    
    Serial.println("Nouveau client");
    // une requête HTTP finit avec une ligne vide
    boolean currentLineIsBlank = true;
    while(client.connected()) {
      if(client.available())  {  //vérifie si des données ont étés envoyés 
        char c = client.read();
        Serial.write(c);
        //Si on reçoit une ligne vide, la requête est finie
        if(c == '\n' && currentLineIsBlank) {
          //on envoie un header HTTP puis notre réponse
          client.println("HTTP/1.1 200 OK");
          client.println("Content-Type : text/html");
          client.println("Connection : close");     // la connection sera fermée après envoi de la réponse
          client.println("Refresh : 5");    // rafraîchit la page tous les 5 secondes
          //ligne vide qui sépare les headers HTTP du contenu
          client.println();
          //début de la page html
          client.println("<!DOCTYPE HTML>");
          client.println("<html>");
          for(int i = 0; i< 10; i++) {
            client.print(i);
            client.println("<br />");
          }
          client.println("</html>");
          break;
          
        }
        if(c == '\n') {
          //on démarre une nouvelle ligne
          currentLineIsBlank = true;
        }
        else if(c != '\r') {
          //'\r' = retour charriot
          //on a un charactère sur la ligne présente
          currentLineIsBlank = false;

        }

      }
    }
    //donne le temps au serveur de recevoir la réponse
    delay(1);

    //ferme la connexion
    client.stop();
    Serial.println("client disconnected");
  }

}




