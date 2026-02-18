#include <WiFi.h>
#include <LiquidCrystal_I2C.h>
#include "SinricPro.h"
#include "SinricProSwitch.h"

// --- CONFIGURACIÓN DE PINES ---
#define PIN_MAQUINA     2   
#define PIN_MARCHA      4   
#define PIN_PARO        5   
#define PIN_FALTA_PIEZA 18  
#define PIN_BUZZER      19  

// --- CREDENCIALES SINRICPRO ---
#define APP_KEY    "7c83a916-fc47-4d7e-b3f3-a2509c8a014c"
#define APP_SECRET "267004b3-8b12-40e1-812e-5c7487f2a8c8-179a6436-7d78-4f2c-88b0-5ff8f8ecc6ed"
#define ID_MAQUINA "697cf49c40cb098d90c9731c"
#define ID_MARCHA  "697cf689da2ae47a6c8c39a4"
#define ID_PARO    "697cf760da2ae47a6c8c3a58"

// --- CREDENCIALES WIFI ---
const char* ssid = "s21oscar";
const char* password = "12345678";

LiquidCrystal_I2C lcd(0x3F, 16, 2);

unsigned long tiempoMensajeAlexa = 0; 
bool mostrandoMensajeAlexa = false;

void sonar(int frecuencia, int duracion) {
  int delayMicrosegundos = 1000000 / (frecuencia * 2);
  long numCiclos = (frecuencia * (long)duracion) / 1000;
  for (long i = 0; i < numCiclos; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delayMicroseconds(delayMicrosegundos);
    digitalWrite(PIN_BUZZER, LOW);
    delayMicroseconds(delayMicrosegundos);
  }
}

// --- CALLBACKS CON LÓGICA NORMAL (DIRECTA) ---
bool onPowerState(const String &deviceId, bool &state) {
  lcd.clear();
  lcd.print("Orden Alexa:");
  
  if (deviceId == ID_MAQUINA) {
    digitalWrite(PIN_MAQUINA, state); // Alexa ON (true) -> Pin HIGH
    lcd.setCursor(0, 1); lcd.print(state ? "MAQUINA ON      " : "MAQUINA OFF     ");
    if (state) sonar(1000, 200);
  }
  else if (deviceId == ID_MARCHA) {
    digitalWrite(PIN_MARCHA, state);
    lcd.setCursor(0, 1); lcd.print(state ? "MARCHA ON       " : "MARCHA OFF      ");
    if (state) { sonar(1200, 100); delay(50); sonar(1200, 100); }
  }
  else if (deviceId == ID_PARO) {
    digitalWrite(PIN_PARO, state);
    lcd.setCursor(0, 1); lcd.print(state ? "PARO ACTIVADO   " : "PARO RESET      ");
    if (state) sonar(400, 600);
  }

  tiempoMensajeAlexa = millis(); 
  mostrandoMensajeAlexa = true;
  return true;
}

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_MAQUINA, OUTPUT);
  pinMode(PIN_MARCHA, OUTPUT);
  pinMode(PIN_PARO, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_FALTA_PIEZA, INPUT_PULLUP);

  // INICIALIZACIÓN EN LOW (Todo apagado al empezar)
  digitalWrite(PIN_MAQUINA, LOW);
  digitalWrite(PIN_MARCHA, LOW);
  digitalWrite(PIN_PARO, LOW);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("CONECTANDO...");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  SinricProSwitch& myMaquina = SinricPro[ID_MAQUINA];
  myMaquina.onPowerState(onPowerState);
  SinricProSwitch& myMarcha = SinricPro[ID_MARCHA];
  myMarcha.onPowerState(onPowerState);
  SinricProSwitch& myParo = SinricPro[ID_PARO];
  myParo.onPowerState(onPowerState);

  SinricPro.begin(APP_KEY, APP_SECRET);
  
  lcd.clear();
  lcd.print("SISTEMA ONLINE");
  sonar(1000, 200);
}

void loop() {
  SinricPro.handle();

  if (mostrandoMensajeAlexa && (millis() - tiempoMensajeAlexa > 2000)) {
    mostrandoMensajeAlexa = false;
  }

  if (digitalRead(PIN_FALTA_PIEZA) == LOW) { 
    lcd.setCursor(0,0); lcd.print("!!! ALERTA !!!  ");
    lcd.setCursor(0,1); lcd.print("FALTA PIEZA     ");
    sonar(800, 150); delay(50); sonar(400, 150); 
  } 
  else if (!mostrandoMensajeAlexa) {
    if (WiFi.status() != WL_CONNECTED) {
      lcd.setCursor(0,0); lcd.print("ERROR: NO WIFI  ");
      lcd.setCursor(0,1); lcd.print("RECONECTANDO... ");
    } else {
      lcd.setCursor(0,0); lcd.print("SISTEMA ONLINE  ");
      lcd.setCursor(0,1); lcd.print("ESPERANDO ORDEN ");
    }
  }
}