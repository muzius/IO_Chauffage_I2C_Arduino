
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
bool pilotageExt;

class Vanne {
  private:
    // Constantes (définies à la construction)
    const uint8_t pinEntreeOuverture;
    const uint8_t pinEntreeFermeture;
    const uint8_t pinSortieOuverture;
    const uint8_t pinSortieFermeture;
    const uint32_t tempsExtremite;
    // Variables (peuvent varier)
    uint32_t premillis;
    int8_t etatEntree;
    int8_t etatSortie;
    uint32_t position;
    int8_t memOut;
    //int8_t valeur = -128;
  public:
    int8_t mode;  
    uint32_t consigne;  
    //uint8_t commande;  
    // Constructeur pour initialiser les constantes
    Vanne(uint8_t pinEO, uint8_t pinEF, uint8_t pinSO, uint8_t pinSF, uint32_t tempsExt)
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
      //commande = 0;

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
      if (digitalRead(pinEntreeFermeture)) {
        etatEntree = -1;
        position = position - (premillis - millis());
      }      
      else if (digitalRead(pinEntreeOuverture)) {
        etatEntree =  1;
        position = position + (premillis - millis());
      } 
      else {
        etatEntree =  0;
      }   
      premillis = millis();                               
    }

    void ecriture() {
      if (!pilotageExt) mode = 0;
      else if (pilotageExt && mode == 0) mode = 1;
      switch (mode) {
      case 0 ... 1: //ctrl interne
        etatSortie = etatEntree;
        break;        
      case 2: //fermé
        etatSortie = -1;
        break;        
      case 3: //ctrl externe
        if(consigne > position) {
          etatSortie = 1;
        }
        else if(consigne < position) {
          etatSortie = -1;
        }
        else {
          etatSortie = 0;
        }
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

    int8_t interaction(int8_t memIn, int8_t valeur = -127) {
      switch (memIn) {
        case 1 ... 3:
          if(mode == 0) {
            DEBUG_PRINT("/mode (Verrouillé)");
            memOut = 0;
          }
          else {
            mode = memIn; 
            DEBUG_PRINT("/mode (cmd):");
            memOut = memIn;            
          }  
          break;
        case 4:
          if(mode < 3) {
            DEBUG_PRINT("/ouverture (Verrouillé):"); 
            memOut = 0;
          }
          else {
            DEBUG_PRINT("/ouverture (cmd):"); 
            int32_t nouvelleConsigne = (int32_t)consigne + (int32_t)valeur * 100;
            consigne = constrain(nouvelleConsigne, 0, (int32_t)tempsExtremite);
            memOut = memIn;            
          }     
          break;
        case 8:     
          DEBUG_PRINT("/mode (etat):");       
          memOut = mode;
          break;
        case 9:
          DEBUG_PRINT("/position en % (etat):"); 
          memOut = map(position, 0, tempsExtremite, 0, 100);
          break;  
        default:
          DEBUG_PRINT("/ - inconnu - :"); 
          memOut = memIn; 
          break;              
      }
    return memOut;
    }


  //    void setMode(int8_t set) { mode = set; }


    // Getters pour accéder aux variables
    int32_t getPositionPour100() const {
      int32_t val = map(position, 0, tempsExtremite, 0, 100);
      return position;
    }
    int32_t getConsignePour100() const {
      int32_t val = map(consigne, 0, tempsExtremite, 0, 100);
      return consigne;
    }

    int8_t getEtatEntree() const { return etatEntree; }
    int8_t getEtatSortie() const { return etatSortie; }
};

class Pompe {
  private:
    // Constantes (définies à la construction)
    const uint8_t pinEntree;  
    const uint8_t  pinSortie;

    bool etatEntree;    
    bool etatSortie;
    int8_t memOut;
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
      if (!pilotageExt) mode = 0;
      switch (mode) {
        case 0 ... 1: //ctrl int
          etatSortie = etatEntree;
          break;
        case 2: //OFF
          etatSortie = false;
          break;
        case 3: //ON
          etatSortie = true;          
          break;
      }
      digitalWrite(pinSortie, etatSortie);
    }

    int8_t interaction(int8_t memIn) {
      memOut = 7;
      return memOut;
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
int8_t valeurI2C = -128;
bool enregistrerValeur = false;

void setup() {
  pinMode(8, INPUT_PULLUP);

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
  pilotageExt = !digitalRead(8);

  delay(100);

  // ecriture sorties
  vanneChaudiere.ecriture();
  vanneLogement.ecriture();
  pompeChaudiere.ecriture();
  pompeLogement.ecriture();

  // gestion
  if(enregistrerValeur) enregistrementValeur();
  else
    if(memInI2C >= -127 && memInI2C <= 127) controlI2C();
 
  if (journalActif) journal(5000);
}

void enregistrementValeur() {
  if(memInI2C >= -120 && memInI2C <= 120) {
    enregistrerValeur = false;
    valeurI2C = memInI2C;
    DEBUG_PRINT("Enregistrement valeurI2C: ");
    DEBUG_PRINTLN(valeurI2C);
    memInI2C = -128;     
  }
}



void controlI2C() {
  DEBUG_PRINT("controlI2C/");
  memOutI2C = -128;
  int8_t memInI2C___U = memInI2C % 10;
  int8_t memInI2C_CD_ = memInI2C / 10;
  switch (memInI2C_CD_) {
    case 1: 
      DEBUG_PRINT("vanne chaudière");
      memOutI2C = vanneChaudiere.interaction(memInI2C___U, valeurI2C);
      break;       
    case 2:
      DEBUG_PRINT("vanne logement");
      memOutI2C = vanneLogement.interaction(memInI2C___U, valeurI2C);   
      break;  
    case 6: 
      DEBUG_PRINT("pompe chaudière");
      memOutI2C = pompeChaudiere.interaction(memInI2C___U);
      break;       
    case 7:
      DEBUG_PRINT("pompe logement");
      memOutI2C = pompeLogement.interaction(memInI2C___U);
      break;  
    case 10: // journal
      DEBUG_PRINT("journal/");
      memOutI2C = memInI2C;
      switch (memInI2C___U) {
        case 1:
          journalActif = !journalActif;
          DEBUG_PRINT("journalActif "); 
          break;
        case 0:
          DEBUG_PRINT("journal 1x "); 
          affichageTerminal();
          break;
        default:
          DEBUG_PRINT("- inconnu -");    
          break;     
      }
      break;
    case 12:
      DEBUG_PRINT("valeurI2C/"); 
      switch (memInI2C___U) {
        case 0:
          DEBUG_PRINT("pilotageExt: ");
          memOutI2C = pilotageExt;
          break;        
        case 6:
          DEBUG_PRINT("Pret pour enregistrement... ");
          enregistrerValeur = 1;
          memOutI2C = 126;
          break;
        case 7:
          DEBUG_PRINT("lecture valeur: "); 
          memOutI2C = valeurI2C;
          break;
        default:
          DEBUG_PRINT("- inconnu - ");    
          break;            
      }
      break;
    default:
      DEBUG_PRINT("- inconnu - ");    
      break;
  }
  DEBUG_PRINTLN(memOutI2C);
  memInI2C = -128;
}

// Fonction executée lors de la DEMANDE de données du RPi
void demandeI2C() {
  //if (Wire.available() > 0) {
    //int8_t  cmd = Wire.read();
    DEBUG_PRINT("I2C: demande données: ");
    DEBUG_PRINTLN(memOutI2C);
    //if (cmd == 0x03) {  // Supposons que CMD_READ_VALUE = 0x03
      //byte valeur = 5;             // Valeur à envoyer (0-255)
    Wire.write(memOutI2C);          // Envoie 1 octet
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
    DEBUG_PRINTLN(txt);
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

    char txt[100];
    snprintf(txt, sizeof(txt),
            "Temps de cycle moyen: %lu, min: %lu, max: %lu, nombre de cycles: %u, temps execution: %lu.",
             tempsDeCycleProvisoire,
             tempsDeCycleMin,
             tempsDeCycleMax,             
             nombreDeCycles,
             tempsExecutionJournal);
    DEBUG_PRINTLN(txt);
    nombreDeCycles = 0; 
    tempsDeCycle = 0;
    tempsDeCycleMin = ULONG_MAX;
    tempsDeCycleMax = 0;
    tempsExecutionJournal = millis() - tempsExecutionJournalAvant;
  }
}

void affichageTerminal() {
  char txt[94];
  snprintf(txt, sizeof(txt),
           "Vanne chaudière: mode: %d, etat entrée: %d, etat sortie: %d, position: %lu%%, consigne: %lu%%",
           vanneChaudiere.mode,
           vanneChaudiere.getEtatEntree(), // ? "ON " : "OFF",
           vanneChaudiere.getEtatSortie(), // ? "ON " : "OFF",
           vanneChaudiere.getPositionPour100(),
           vanneChaudiere.getConsignePour100());
  DEBUG_PRINTLN(txt);
  snprintf(txt, sizeof(txt),
           "Vanne logement:  mode: %d, etat entrée: %d, etat sortie: %d, position: %u%%, consigne: %u%%",
           vanneLogement.mode,
           vanneLogement.getEtatEntree(), // ? "ON " : "OFF",
           vanneLogement.getEtatSortie(), // ? "ON " : "OFF",
           vanneLogement.getPositionPour100(),
           vanneLogement.getConsignePour100());
  DEBUG_PRINTLN(txt);
  snprintf(txt, sizeof(txt),
           "Pompe chaudière: mode: %d, etat entrée: %s, etat sortie: %s" ,
           pompeChaudiere.mode,
           pompeChaudiere.getEtatEntree() ? "ON " : "OFF",
           pompeChaudiere.getEtatSortie() ? "ON " : "OFF");
  DEBUG_PRINTLN(txt);
  snprintf(txt, sizeof(txt),
           "Pompe logement:  mode: %d, etat entrée: %s, etat sortie: %s",
           pompeLogement.mode,
           pompeLogement.getEtatEntree() ? "ON " : "OFF",
           pompeLogement.getEtatSortie() ? "ON " : "OFF");
  DEBUG_PRINTLN(txt);
  DEBUG_PRINT("etat pilotage externe: ");
  DEBUG_PRINT(pilotageExt ? "ON " : "OFF");
  DEBUG_PRINT(", valeur: ");
  DEBUG_PRINTLN(valeurI2C);
}