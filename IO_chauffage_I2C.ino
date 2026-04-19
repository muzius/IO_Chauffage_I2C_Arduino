
#include <Wire.h> 
#define ULONG_MAX 0xFFFFFFFF  // Valeur maximale pour un unsigned long (4 octets)
#define MODE_DEBUG true 

#if MODE_DEBUG
  #define DEBUG_BEGIN(baud) Serial.begin(baud)
  #define DEBUG_PRINT(x)    Serial.print(x)
  #define DEBUG_PRINTLN(x)  Serial.println(x)
#else
  #define DEBUG_BEGIN(baud)
  #define DEBUG_PRINT(x)    // Vide
  #define DEBUG_PRINTLN(x)  
#endif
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
      case 3: //fermé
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


    // Getters pour accéder aux variables
    int8_t getEtatPour100() const {
      int8_t val = map(position, 0, tempsExtremite, 0, 100);
      return val;
    }

    int8_t getEtatEntree() const { return etatEntree; }
    int8_t getEtatSortie() const { return etatSortie; }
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
      switch (mode) {
        case 0: //OFF
          etatSortie = false;
          break;
        case 1: //ON
        etatSortie = true;
        break;
        case 2: //auto
          etatSortie = etatEntree;
      }
      digitalWrite(pinSortie, etatSortie);
    }

    bool getEtatEntree() const { return etatEntree; }
    bool getEtatSortie() const { return etatSortie; }
};


Vanne vanneChaudiere(9, 10, 4, 5, 205001); 
Vanne vanneLogement(11, 12, 6, 7, 205001);  
Pompe pompeChaudiere(14, 2);
Pompe pompeLogement(15, 3);

bool journalActif = false;
unsigned long intervalleJournalAvant = 0;
unsigned long tempsDeCycle = 0;
unsigned long tempsDeCycleMin = ULONG_MAX;
unsigned long tempsDeCycleMax = 0;
unsigned long tempsDeCycleAvant = 0;
unsigned int nombreDeCycles = 0;
unsigned long tempsExecutionJournal = 0;
unsigned long tempsExecutionJournalAvant = 0;
int8_t memInI2C = -128;
int8_t memOutI2C = -128;

void setup() {
  DEBUG_BEGIN(9600);
  //Serial.begin(9600);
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

  // ecriture sorties
  vanneChaudiere.ecriture();
  vanneLogement.ecriture();
  pompeChaudiere.ecriture();
  pompeLogement.ecriture();

  // gestion
  if (memInI2C != -128) controlI2C();
  if (journalActif) journal(5000);
}

void controlI2C() {
  Serial.print("controlI2C/");
  int8_t memInI2C_U = memInI2C % 10;
  int8_t memInI2C_DC = memInI2C / 10;

  switch (memInI2C_DC) {
    case 1: // vanne chaudière
      if (memInI2C_DC >= 0 && memInI2C_DC <= 3) pompeChaudiere.mode = memInI2C_U;
      break;
    case 2: // vanne logement
      pompeLogement.mode = memInI2C_U;
      break;
    case 3: // pompe chaudière
      pompeChaudiere.mode = 2;
      break;
    case 4: // pompe  logement
      pompeChaudiere.mode = 3;
      break;
    case 9: // journal
      switch (memInI2C_U) {
        case 9:
          journalActif = !journalActif;
          Serial.println("journalActif"); 
          break;
        case 8:
          affichageTerminal();
          break;
      }
      break;
    default:
      Serial.println("inconnu");    
      break;
  }
  memInI2C = -128;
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
    memInI2C = Wire.read();

    char txt[32];
    snprintf(txt, sizeof(txt),
            "I2C: réception données: %d.",
             memInI2C);
    Serial.println(txt);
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
  char txt[80];
  snprintf(txt, sizeof(txt),
           "Vanne chaudière: mode: %d, etat entrée: %s, etat sortie: %s, position: %u%%",
           vanneChaudiere.mode,
           vanneChaudiere.getEtatEntree() ? "ON " : "OFF",
           vanneChaudiere.getEtatSortie() ? "ON " : "OFF",
           vanneChaudiere.getEtatPour100());
  Serial.println(txt);
  snprintf(txt, sizeof(txt),
           "Vanne logement:  mode: %d, etat entrée: %s, etat sortie: %s, position: %u%%",
           vanneLogement.mode,
           vanneLogement.getEtatEntree() ? "ON " : "OFF",
           vanneLogement.getEtatSortie() ? "ON " : "OFF",
           vanneLogement.getEtatPour100());
  Serial.println(txt);
  snprintf(txt, sizeof(txt),
           "Pompe chaudière: mode: %d, etat entrée: %s, etat sortie: %s" ,
           pompeChaudiere.mode,
           pompeChaudiere.getEtatEntree() ? "ON " : "OFF",
           pompeChaudiere.getEtatSortie() ? "ON " : "OFF");
  Serial.println(txt);
  snprintf(txt, sizeof(txt),
           "Pompe logement:  etat entrée: %s, etat sortie: %s, mode: %d",
           pompeLogement.mode,
           pompeLogement.getEtatEntree() ? "ON " : "OFF",
           pompeLogement.getEtatSortie() ? "ON " : "OFF");
  Serial.println(txt);
}