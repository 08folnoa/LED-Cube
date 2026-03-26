//Includes 
#include <SPI.h>
#include <Wire.h> //für I2C
#include <Adafruit_GFX.h> //Bildschirm
#include <Adafruit_SSD1306.h> //Bildschirm
#include <Bounce2.h> //Taster Entprellen
#include <vector> //Vector zum speichern der Animationsliste
//Bibliotheken für die Wlan kommunikation
#include <WiFi.h>
#include <WebServer.h>
//Speichermanagement
#include <FS.h>
#include <LittleFS.h>


//----------------------
//Defines               
//----------------------

#define FORMAT_LITTLEFS_IF_FAILED true
//Aktoren
#define BOOT_BUTTON 0
#define BUZZER 39
#define TEST_LED 4

//Sensoren
#define SENSE 1
#define T1 5
#define T2 6

//I2C und SPI
#define SCL 7
#define SDA 8
#define SS 10
#define MOSI 11
#define CLK 12

//Layer
#define L1 14
#define L2 15
#define L3 16
#define L4 17
#define L5 18
#define L6 21
#define L7 35
#define L8 36
#define L9 37
#define L10 38

//Zustände
#define Z_START 1
#define Z_SWITCH_LEFT 2
#define Z_SWITCH_RIGHT 3

int zustand;


//Animationen
#define Wave 0
#define Plain 1
#define Rain 2
#define Cube 3

std::vector<int> animations = {Wave, Plain, Rain, Cube};
int currentAnimation = Wave;
//Variablen der Sensorwerte
bool z_T1 = false;
bool z_T2 = false;
bool web_z_T1 = false;
bool web_z_T2 = false;
int  sense_Value = 0;

//Timing Variablen
unsigned long startTime = 2600;
unsigned long blinkInterval = 250;
unsigned long blinkZuvor = 0;


int layers[10] = {L1, L2, L3, L4, L5, L6, L7, L8, L9, L10};
int currentLayer = 0;
//Instanzen der Bounce2 Bibliothek
Bounce2::Button button1 = Bounce2::Button();
Bounce2::Button button2 = Bounce2::Button();

//Netzwerkeinstellungen 
const char* ssid = "Vodafone-A80463012"; //Wlan Name
const char* password = "MY2hRKN3edM4PH3X"; //Wlan Passwort
WebServer server(80);
IPAddress local_IP(192, 168, 1, 200);  // Permanente IP vom ESP
IPAddress gateway(192, 168, 1, 1);     // Die IP deines Routers
IPAddress subnet(255, 255, 255, 0);    // Meistens Standard


uint8_t currentSet[13];

void setup() {
  //Aktoren
  pinMode(BOOT_BUTTON, INPUT);
  pinMode(BUZZER, INPUT); //Auf OUTPUT schalten um den Buzzer zu endmuten
  pinMode(TEST_LED, OUTPUT);


  //Sensoren
  pinMode(SENSE, OUTPUT); //Überprüfen ob U < 3V3 dannach auf INPUT setzen

  button1.attach(T1, INPUT);
  button1.interval(20);

  button2.attach(T2, INPUT);
  button2.interval(20);

  //I2C und SPI PINMODES
  pinMode(SS, OUTPUT);
  pinMode(MOSI, OUTPUT);
  pinMode(CLK, OUTPUT);

  //Layer Pinmodes
  pinMode(L1, OUTPUT);
  pinMode(L2, OUTPUT);
  pinMode(L3, OUTPUT);
  pinMode(L4, OUTPUT);
  pinMode(L5, OUTPUT);
  pinMode(L6, OUTPUT);
  pinMode(L7, OUTPUT);
  pinMode(L8, OUTPUT);
  pinMode(L9, OUTPUT);
  pinMode(L10, OUTPUT);

  Wire.begin(SDA, SCL);
  SPI.begin(CLK, -1, MOSI, -1);

  zustand = Z_START;

  digitalWrite(TEST_LED, LOW);
  tone(BUZZER, 1000, startTime);

  Serial.begin(115200);
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);

  server.enableCORS();



  server.on("/T1", []() {
    if (server.hasArg("state")) {
      int state = server.arg("state").toInt();
      if(state) web_z_T1 = true;
      else if(!state) web_z_T1 = false;
      server.send(200, "text/plain", "left" + String(state? "Ja" : "Nein"));
      
    }
  });

  server.on("/T2", []() {
    if (server.hasArg("state")) {
      int state = server.arg("state").toInt();
      if(state) web_z_T2 = true;
      else if(!state) web_z_T2 = false;
      server.send(200, "text/plain", "right" + String(state? "Ja" : "Nein"));
      
  }
  });
  server.begin();
  Serial.println(WiFi.localIP());

   if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
        Serial.println("LittleFS Mount Failed");
        return;
    }
    Serial.println("LittleFS Mounted Successfully");

}

void ReadInputs();
void Transitions();
void Actions();
void playAnimations(int currentAnimation);
//------------------
//-----LOOP---------
//------------------
void loop() 
{
  ReadInputs();
  Transitions();
  Actions();
  playAnimations(currentAnimation)
}


/*------------------------------------------------
  Hier werden die Eingänge der Sensoren eingelesen
  ------------------------------------------------*/
void ReadInputs()
{
  button1.update();
  button2.update();
  server.handleClient();

  if (button1.rose()) {
    z_T1 = true;
  }
  else z_T1 = false;

  if (button2.rose()) {
    z_T2 = true;
  }
  else z_T2 = false;

  sense_Value = analogRead(SENSE);
}

/*------------------------------------------------
  Hier finden die Übergänge statt
  ------------------------------------------------*/

void Transitions() {
  if((zustand == Z_START) && (z_T1 || web_z_T1))
  {
    zustand = Z_SWITCH_LEFT;
  }

  if((zustand == Z_START) && (z_T2 || web_z_T2))
  {
    zustand = Z_SWITCH_RIGHT;
  }

  if((zustand == Z_SWITCH_LEFT) && (z_T2 || web_z_T2))
  {
    zustand = Z_SWITCH_RIGHT;
  }

  if((zustand == Z_SWITCH_RIGHT) && (z_T1 || web_z_T1))
  {
    zustand = Z_SWITCH_LEFT;
  }
 
}

/*------------------------------------------------
  Hier werden die jeweiligen Aktionen ausgeführt
  ------------------------------------------------*/
void Actions() {
  switch (zustand) {
    case Z_START:
    {
      if (millis() <= startTime) {
          if (millis()-blinkZuvor >= blinkInterval) 
          {
            digitalWrite(TEST_LED, !digitalRead(TEST_LED));
            blinkZuvor = millis();
          }
          
      }
    }
    break;

    case Z_SWITCH_LEFT:
    {
      if(z_T1 || web_z_T1) {
        tone(BUZZER, 430, 420);
        currentAnimation--;
        if(currentAnimation < 0){
          currentAnimation = animations.size() - 1;
        }
      }
    }
    break;

    case Z_SWITCH_RIGHT:
    {
      if(z_T2 || web_z_T2) {
        tone(BUZZER, 390, 420);
        currentAnimation++;
        if(currentAnimation >= animations.size()) {
          currentAnimation = 0;
        }
      }
    }
    break;
    default:
      break;
    }
}

/*----------------------------------------------------------------
  Diese Funktion ermöglicht das Setzen der Schieberegister 74HC595
----------------------------------------------------------------*/
void SetShiftRegister() {
  digitalWrite(SS, LOW);
  for (int i = 0; i<13; i++) {
    SPI.transfer(currentSet[i]);
  }
  digitalWrite(SS, HIGH);
}

void playAnimations(int currentAnimation) {
  readFile();
  SetShiftRegister();
  digitalWrite(layers[currentLayer], HIGH);
  digitalWrite(layers[(currentLayer + 9) % 10], HIGH);
  currentLayer++;
  if (currentLayer > 10) {
  currentLayer = 0;
  }
}


void writeFile(const char *path, const char *message) {
    Serial.printf("Writing to file: %s\n", path);
    File file = LittleFS.open(path, "w");
    if (!file) {
        Serial.println("Failed to open file for writing");
        return;
    }
    file.print(message);
    file.close();
    Serial.println("Write successful");
}

void readFile(const char *path) {
    Serial.printf("Reading file: %s\n", path);
    File file = LittleFS.open(path, "r");
    if (!file) {
        Serial.println("Failed to open file for reading");
        return;
    }
    if (file.available()) {
        for (int i = 0; i < 13; i++) {
          file.read(currentSet[i]);
        }
    }
    file.close();
    Serial.println("\nRead complete");
}