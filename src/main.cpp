#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoOTA.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPIFFS.h>
#include <FS.h>

// Mon wifi3
const char* ssid = "UNIFI_IDO1";
const char* password = "42Bidules!";

// API
const char* openWeatherUrl =
  "https://api.openweathermap.org/data/2.5/weather?q=Bathurst,CA&appid=fa31e5defae6296fbac88c429099a1fc&units=metric&lang=fr";

// Serveur web
AsyncWebServer server(80);

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// DATA
float temperature = 0.0;
float humidite = 0.0;
float pression = 0.0;
float vent = 0.0;
String description = "inconnue";
String etatTemp = "inconnu";
String etatHum = "inconnu";
String etatGlobal = "inconnu";
String messageGlobal = "Aucune donnee";

// timer
unsigned long dernierTempsMiseAJour = 0;
const unsigned long intervalleMiseAJourMs = 30000UL; // 30 secondes

void afficherMessageOLED(const String& ligne1,
                         const String& ligne2 = "",
                         const String& ligne3 = "",
                         const String& ligne4 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.println(ligne1);
  if (ligne2.length() > 0) display.println(ligne2);
  if (ligne3.length() > 0) display.println(ligne3);
  if (ligne4.length() > 0) display.println(ligne4);

  display.display();
}

String determinerEtatTemperature(float valeur) {
  if (valeur < 10.0f) {
    return "froid";
  } else if (valeur <= 25.0f) {
    return "normal";
  } else {
    return "chaud";
  }
}

String determinerEtatHumidite(float valeur) {
  if (valeur < 40.0f) {
    return "air sec";
  } else if (valeur <= 70.0f) {
    return "normal";
  } else {
    return "humide";
  }
}

void determinerEtatGlobal() {
  if (etatTemp == "chaud" && etatHum == "air sec") {
    etatGlobal = "inconfort";
    messageGlobal = "Temps chaud et air sec";
  } else if (etatTemp == "chaud" && etatHum == "humide") {
    etatGlobal = "lourd";
    messageGlobal = "Temps chaud et humide";
  } else if (etatTemp == "froid") {
    etatGlobal = "frais";
    messageGlobal = "Temps froid";
  } else if (etatHum == "humide") {
    etatGlobal = "humide";
    messageGlobal = "Humidite elevee";
  } else if (etatHum == "air sec") {
    etatGlobal = "sec";
    messageGlobal = "Air sec detecte";
  } else {
    etatGlobal = "normal";
    messageGlobal = "Conditions meteo stables";
  }
}

void afficherDonneesMeteoOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.println("Station meteo");
  display.print("Temp: ");
  display.print(temperature, 2);
  display.println(" C");

  display.print("Hum : ");
  display.print(humidite, 0);
  display.println(" %");

  display.print("Etat: ");
  display.println(etatTemp);

  display.display();
}

void recupererDonneesMeteo() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi non connecte");
    afficherMessageOLED("WiFi deconnecte", "Impossible API");
    return;
  }

  HTTPClient http;
  http.begin(openWeatherUrl);

  int codeHttp = http.GET();

  if (codeHttp == 200) {
    String reponse = http.getString();

    DynamicJsonDocument doc(4096);
    DeserializationError erreur = deserializeJson(doc, reponse);

    if (!erreur) {
      temperature = doc["main"]["temp"] | 0.0f;
      humidite   = doc["main"]["humidity"] | 0.0f;
      pression   = doc["main"]["pressure"] | 0.0f;
      vent       = doc["wind"]["speed"] | 0.0f;

      if (doc["weather"][0]["description"].is<const char*>()) {
        description = doc["weather"][0]["description"].as<String>();
      } else {
        description = "inconnue";
      }

      etatTemp = determinerEtatTemperature(temperature);
      etatHum  = determinerEtatHumidite(humidite);
      determinerEtatGlobal();

      Serial.println("===== DONNEES METEO =====");
      Serial.print("Temperature : ");
      Serial.println(temperature);
      Serial.print("Humidite : ");
      Serial.println(humidite);
      Serial.print("Pression : ");
      Serial.println(pression);
      Serial.print("Vent : ");
      Serial.println(vent);
      Serial.print("Description : ");
      Serial.println(description);
      Serial.print("Etat temperature : ");
      Serial.println(etatTemp);
      Serial.print("Etat humidite : ");
      Serial.println(etatHum);
      Serial.print("Etat global : ");
      Serial.println(etatGlobal);
      Serial.print("Message global : ");
      Serial.println(messageGlobal);

      afficherDonneesMeteoOLED();
    } else {
      Serial.print("Erreur JSON : ");
      Serial.println(erreur.c_str());
      afficherMessageOLED("Erreur JSON", erreur.c_str());
    }
  } else {
    Serial.print("Erreur HTTP : ");
    Serial.println(codeHttp);
    Serial.println(http.getString());
    afficherMessageOLED("Erreur HTTP", "Code : " + String(codeHttp));
  }

  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED erreur");
  } else {
    afficherMessageOLED("Demarrage...", "OLED OK");
  }

  // SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS erreur");
    afficherMessageOLED("SPIFFS erreur");
  } else {
    Serial.println("SPIFFS OK");
    if (SPIFFS.exists("/index.html")) {
      Serial.println("index.html trouve");
    } else {
      Serial.println("index.html introuvable");
    }
  }

  // WIFI
  WiFi.begin(ssid, password);
  afficherMessageOLED("Connexion WiFi...", "Patientez");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi OK");
  Serial.print("IP : ");
  Serial.println(WiFi.localIP());

  afficherMessageOLED("WiFi OK", "IP :", WiFi.localIP().toString());

  // OTA
  ArduinoOTA.begin();
  Serial.println("OTA pret");

  // premiere lecture meteo
  recupererDonneesMeteo();

  // PAGE depuis SPIFFS
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (SPIFFS.exists("/index.html")) {
      request->send(SPIFFS, "/index.html", "text/html");
    } else {
      request->send(500, "text/plain", "index.html introuvable dans SPIFFS");
    }
  });

  // DATA JSON
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request) {
    DynamicJsonDocument doc(768);
    doc["temperature"] = temperature;
    doc["humidite"] = humidite;
    doc["pression"] = pression;
    doc["vent"] = vent;
    doc["description"] = description;
    doc["etat_temperature"] = etatTemp;
    doc["etat_humidite"] = etatHum;
    doc["etat_global"] = etatGlobal;
    doc["message"] = messageGlobal;

    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
  });

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Page non trouvee");
  });

  server.begin();
  Serial.println("Serveur demarre");
}

void loop() {
  ArduinoOTA.handle();

  if (millis() - dernierTempsMiseAJour >= intervalleMiseAJourMs) {
    dernierTempsMiseAJour = millis();
    recupererDonneesMeteo();
  }
}