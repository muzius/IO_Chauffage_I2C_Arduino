
#include <Wire.h> 
#define ULONG_MAX 0xFFFFFFFF  // Valeur maximale pour un unsigned long (4 octets)

  //int8_t   ordreTempI2C;   // ouverture (pos) et fermeture (neg) en 1/10'' recu de RPi (-120 <> +120)  


class Vanne {
  private:
    // Constantes (définies à la construction)
    const uint8_t pinEntreeOuverture;
    const uint8_t pinEntreeFermeture;
    const uint8_t pinSortieOuverture;
    const uint8_t pinSortieFermeture;
    const uint16_t tempsExtremite;
    // Variables (peuvent varier)
    int8_t etatEntree;
    int8_t etatSortie;
    uint16_t position;
  public:
    int8_t mode;  
    uint16_t consigne;  
    uint8_t commande;  
    // Constructeur pour initialiser les constantes
    Vanne(uint8_t pinEO, uint8_t pinEF, uint8_t pinSO, uint8_t pinSF, uint16_t tempsExt)
      : pinEntreeOuverture(pinEO),
        pinEntreeFermeture(pinEF),
        pinSortieOuverture(pinSO),
        pinSortieFermeture(pinSF),
        tempsExtremite(tempsExt) {
      // Initialisation des variables
      etatEntree = 0;
      etatSortie = 0;
      mode = 0;
      position = 0;
      consigne = 0;
      commande = 0;

      // Configuration des broches
      pinMode(pinEntreeOuverture, INPUT);
      pinMode(pinEntreeFermeture, INPUT);
      pinMode(pinSortieOuverture, OUTPUT);
      pinMode(pinSortieFermeture, OUTPUT);

      // Initialisation des sorties
      digitalWrite(pinSortieOuverture, LOW);
      digitalWrite(pinSortieFermeture, LOW);
    }

    // Fonction f1: Met à jour l'état des entrées et sorties


    // Fonction f2: Met à jour la position en fonction du temps
    void f2(unsigned long deltaTime) {
      if (mode == 1) { // Ouverture
        position += deltaTime;
        if (position >= tempsExtremite) {
          position = tempsExtremite;
          mode = 0; // Arrête à l'extrémité
        }
      } else if (mode == -1) { // Fermeture
        if (position >= deltaTime) {
          position -= deltaTime;
        } else {
          position = 0;
          mode = 0; // Arrête à l'extrémité
        }
      }
    }

    void lecture() {
      if      (digitalRead(pinEntreeFermeture)) etatEntree = -1;
      else if (digitalRead(pinEntreeOuverture)) etatEntree =  1;
      else                                      etatEntree =  0;
    }

    void ecriture() {
      switch (mode) {
      case 1: //auto
        etatSortie = etatEntree;
        break;
      case 0 : //off
        etatSortie = 0;
        break;
      case 2: //commande
        etatSortie = commande;
      case -1: //fermé
        etatSortie = -1;
        break;
      }

      switch (etatSortie) {
        case 0: //arret
          digitalWrite(pinSortieOuverture, LOW);
          digitalWrite(pinSortieFermeture, LOW);
          break;
        case 1: //ouverture
          digitalWrite(pinSortieOuverture, HIGH);
          digitalWrite(pinSortieFermeture, LOW);      
          break;
        case -1: //fermeture
          digitalWrite(pinSortieOuverture, LOW);
          digitalWrite(pinSortieFermeture, HIGH);      
          break;
        }
    }


//    void setMode(int8_t set) { mode = set; }
//    void setConsigne(uint16_t set) { consigne = set; }

    // Getters pour accéder aux variables
    int8_t getEtatEntree() const { return etatEntree; }
    int8_t getEtatSortie() const { return etatSortie; }
//    int8_t getMode() const { return mode; }
    uint16_t getPosition() const { return position; }
//    uint16_t getConsigne() const { return consigne; }
};

class Pompe {
  private:
    // Constantes (définies à la construction)
    const uint8_t pinEntree;  
    const uint8_t  pinSortie;
    bool     etatEntree;    
    bool     etatSortie;
  public:    
    int8_t   mode;  
    bool     consigne;
    // Constructeur pour initialiser les constantes
    Pompe(uint8_t pinE, uint8_t pinS)
      : pinEntree(pinE),
        pinSortie(pinS) {
      // Initialisation des variables
      etatEntree = false;
      etatSortie = false;
      mode = 0;

      // Configuration des broches
      pinMode(pinEntree, INPUT);
      pinMode(pinSortie, OUTPUT);

      // Initialisation des sorties
      digitalWrite(pinSortie, LOW);
    }

    void lecture() {
      etatEntree = digitalRead(pinEntree);
    }
    
    void ecriture() {
      digitalWrite(pinSortie, etatSortie);
    }

    bool getEtatEntree() const { return etatEntree; }
    bool getEtatSortie() const { return etatSortie; }
};


Vanne vanneChaudiere(1, 2, 3, 4, 205001); 
Vanne vanneLogement(6, 7, 8, 9, 205001);  
Pompe pompeChaudiere(10, 11);
Pompe pompeLogement(12, 13);


unsigned long intervalleJournalAvant = 0;
unsigned long tempsDeCycle = 0;
unsigned long tempsDeCycleMin = ULONG_MAX;
unsigned long tempsDeCycleMax = 0;
unsigned long tempsDeCycleAvant = 0;
unsigned int nombreDeCycles = 0;
unsigned long tempsExecutionJournal = 0;
unsigned long tempsExecutionJournalAvant = 0;
int memI2C = 0;

void setup() {
  Serial.begin(9600);
  delay(500);  

  Wire.begin(0x8);
  Wire.onReceive(receptionI2C);
  Wire.onRequest(demandeI2C); 


}

void loop() {
//lecture entrées
  vanneChaudiere.lecture();
  vanneLogement.lecture();
  pompeChaudiere.lecture();
  pompeLogement.lecture();


  delay(100);

// I2C
/*  vanneChaudiere.mode =
  vanneLogement.mode =
  pompeChaudiere.mode =
  pompeLogement.mode =
*/

// 




// ecriture sorties
  vanneChaudiere.ecriture();
  vanneLogement.ecriture();
  pompeChaudiere.ecriture();
  pompeLogement.ecriture();

  journal(000);

}

// Fonction executée lors de la DEMANDE de données du RPi
void demandeI2C() {
  //if (Wire.available() > 0) {
    int8_t  cmd = Wire.read();
    Serial.println("demande de données");
    //if (cmd == 0x03) {  // Supposons que CMD_READ_VALUE = 0x03
      byte valeur = 5;             // Valeur à envoyer (0-255)
      Wire.write(valeur);          // Envoie 1 octet
    //}
  //}
}

// Fonction executée lors de la RECEPTION de données du RPi
void receptionI2C(int howMany) {
  while (Wire.available()) { // loop through all but the last
    int8_t  donnee = Wire.read();

    char txt[100];
    snprintf(txt, sizeof(txt),
            "I2C: réception données: %d.",
             donnee);
    Serial.println(txt);
    //digitalWrite(ledPin, c);
  }
}

void journal(unsigned long intervalle)  {
  tempsExecutionJournalAvant = millis();
  unsigned long tempsDeCycleProvisoire = millis() - tempsDeCycleAvant;
  tempsDeCycle = tempsDeCycle + tempsDeCycleProvisoire;
  tempsDeCycleAvant = millis();
  nombreDeCycles++;  
  if (tempsDeCycleProvisoire > tempsDeCycleMax) tempsDeCycleMax = tempsDeCycleProvisoire;
  if (tempsDeCycleProvisoire < tempsDeCycleMin) tempsDeCycleMin = tempsDeCycleProvisoire;  
  //tempsDeCycleProvisoire = tempsDeCycle / nombreDeCycles;
  if(millis() > intervalleJournalAvant + intervalle  && intervalle > 100) {
    intervalleJournalAvant = millis();
    affichageTerminal();
    //affichageI2C();
    char txt[100];
    snprintf(txt, sizeof(txt),
            "Temps de cycle moyen, min, max: %lu, %lu, %lu, nombre de cycles: %u, temps execution: %lu.",
             tempsDeCycleProvisoire,
             tempsDeCycleMin,
             tempsDeCycleMax,             
             nombreDeCycles,
             tempsExecutionJournal);
    Serial.println(txt);
    nombreDeCycles = 0; 
    tempsDeCycle = 0;
    tempsDeCycleMin = ULONG_MAX;
    tempsDeCycleMax = 0;
    tempsExecutionJournal = millis() - tempsExecutionJournalAvant;
  }
  
}

void affichageTerminal() {
  char txt[70];/*
  snprintf(txt, sizeof(txt),
           "Vanne chaudière: etat entrée: %d, etat sortie: %d, mode: %d",
           vanneChaudiere.etatEntree,
           vanneChaudiere.etatSortie,
           vanneChaudiere.mode);
  Serial.println(txt);
  snprintf(txt, sizeof(txt),
           "Vanne logement:  etat entrée: %d, etat sortie: %d, mode: %d",
           vanneLogement.etatEntree,
           vanneLogement.etatSortie,
           vanneLogement.mode);
  Serial.println(txt);*/
  snprintf(txt, sizeof(txt),
           "Pompe chaudière: etat entrée: %d, etat sortie: %d, mode: %d",
           pompeChaudiere.getEtatEntree(),
           pompeChaudiere.getEtatSortie(),
           pompeChaudiere.mode);
  Serial.println(txt);
  snprintf(txt, sizeof(txt),
           "Pompe logement:  etat entrée: %d, etat sortie: %d, mode: %d",
           pompeLogement.getEtatEntree(),
           pompeLogement.getEtatSortie(),
           pompeLogement.mode);
  Serial.println(txt);
}