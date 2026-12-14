const int FC = 43;
const int arretVerin = 46;


void setup() {
  pinMode(FC, IN);
  pintMode(arretVerin, OUTPUT);
  digitalWrite(FC, LOW);   //normalement ouvert
  digitalWrite(arretVerin, LOW);   
  

}

void loop() {
  bool contact = digitalRead(FC);
  if(contact) {
    digitalWrite(arretVerin, HIGH);
  }

}
