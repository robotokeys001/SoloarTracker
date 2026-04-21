#include <WiFiS3.h>        // Libreria Wi-Fi specifica per Arduino UNO R4 WiFi
#include <ArduinoJson.h>
#include <Servo.h>         // Libreria Servo standard di Arduino

// Dati del server separati per la connessione client
const char* serverHost = "172.16.0.164";
const int serverPort = 3000;
const char* serverPath = "/solartracker";

Servo mioServo;
const int servoPin = 9;
const int servovLimitHigh = 180;
const int servovLimitLow = 10;
const int lightPinS = A0;
const int lightPinD = A1;
const int threshold = 100; 
int servopos = 90;

void setup() {
  Serial.begin(115200);

  // Connessione Wi-Fi
  WiFi.begin("Siam-IoT-Net 2.4", "Siam1838");
  Serial.print("Connessione WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnesso!");

  // Inizializzazione del Servo standard (nessun timer ESP32 necessario)
  mioServo.attach(servoPin, 500, 2400);
}

void sendData(int servopos, int lightS, int lightD) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client; // Utilizziamo il client nativo
    
    Serial.print("--- Tentativo invio a: ");
    Serial.print(serverHost);
    Serial.println(serverPath);

    long startTime = millis();

    // Connessione diretta alla porta 3000
    if (client.connect(serverHost, serverPort)) { 

      // Se usi ArduinoJson v7, cambia StaticJsonDocument<64> doc; in JsonDocument doc;
      StaticJsonDocument<64> doc; 
      doc["light_s"] = lightS;
      doc["light_d"] = lightD;
      doc["servopos"] = servopos;

      String jsonStr;
      serializeJson(doc, jsonStr);
      Serial.print("Payload inviato: ");
      Serial.println(jsonStr);

      // Costruzione manuale della richiesta HTTP POST
      client.print("POST ");
      client.print(serverPath);
      client.println(" HTTP/1.1");
      
      client.print("Host: ");
      client.println(serverHost);
      
      client.println("Content-Type: application/json");
      client.println("Connection: close");
      
      client.print("Content-Length: ");
      client.println(jsonStr.length());
      client.println(); // Riga vuota obbligatoria prima del body
      client.println(jsonStr);

      unsigned int duration = millis() - startTime;
      Serial.print("[SUCCESSO] Dati inviati al server in: %ldms\n");

      // (Opzionale) Scommenta questo blocco se vuoi stampare la risposta del server
      /*
      while (client.connected() || client.available()) {
        if (client.available()) {
          String line = client.readStringUntil('\n');
          Serial.println(line);
        }
      }
      */
      
      client.stop(); // Chiude la connessione
    } else {
      Serial.println("[ERRORE] Impossibile connettersi al server");
    }
  } else {
    Serial.println("[WIFI] Non connesso! Salto l'invio.");
  }
  Serial.println("------------------------------------");
}

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 5000; // Invia dati ogni 5 secondi

void loop() {
  int lightValS = analogRead(lightPinS);
  int lightValD = analogRead(lightPinD);
  int diff = lightValS - lightValD;

  int stepServo = 2; // Quanti gradi si muove il servo a ogni ciclo (aumentalo per andare ancora più veloce)

  // Movimento del servo
  if (diff > threshold) {          // più luce a sinistra
    if (servopos > servovLimitLow) {
      servopos -= stepServo;       // Sottrae più gradi invece di uno solo
      if (servopos < servovLimitLow) servopos = servovLimitLow; // Sicurezza per non oltrepassare il limite
      mioServo.write(servopos);
    }
  } else if (diff < -threshold) {  // più luce a destra
    if (servopos < servovLimitHigh) {
      servopos += stepServo;       // Aggiunge più gradi invece di uno solo
      if (servopos > servovLimitHigh) servopos = servovLimitHigh; // Sicurezza per non oltrepassare il limite
      mioServo.write(servopos);
    }
  }
  
  // Breve pausa ridotta per far girare il loop più velocemente (es. da 50 a 20)
  delay(20); 

  // Invio dati al server non bloccante
  if (millis() - lastSendTime > sendInterval) {
    sendData(servopos, lightValS, lightValD);
    lastSendTime = millis();
  }
}