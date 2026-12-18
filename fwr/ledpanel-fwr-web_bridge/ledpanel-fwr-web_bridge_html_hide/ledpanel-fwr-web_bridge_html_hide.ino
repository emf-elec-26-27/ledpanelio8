/*******************************************************************************
 * File:      ledpanel-fwr-web_bridge_html_hide.ino
 * Author:    Fuchs Nathan
 * Company:   EMF (Ecole des Métiers de Fribourg) http://www.emf.ch
 * Desc.:     Webserver bridge and I2C transmission of a Byte
 * Ver. Date: V1.2 20251121 Création (YYYYMMDD)            
 ******************************************************************************/

 
//---- Including libraries --------------------------------
#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <WiFi.h>
//----- Constant definiton --------------------------------
const uint8_t PCF8574_ADDR = 0x20;  // 7-bit I2C address (not shifted), corresponds to 0x40/0x41 R/W
const uint8_t I2C_SDA = 22; 
const uint8_t I2C_SCL = 21;

//----- Access Point credentials --------------------------------
const char* ap_ssid = "ESP32-Access-Point";
const char* ap_password = "123456789";

//----- Network credentials --------------------------------
String ssid_w = "";
String password_w = "";

//----- AsyncWebServer --------------------------------
AsyncWebServer server(80);

//----- HTML Definitions --------------------------------
const char* PARAM_INPUT_1 = "datain";
const char* PARAM_INPUT_2 = "ssid";
const char* PARAM_INPUT_3 = "pwd";
const char* SECRET_TOKEN = "mZX!6-3TEZD5J.2%D,3V";
String datain;

//----- Logic Definitions --------------------------------
bool newRequest = false; 
bool staStarted = false; 
bool staConnected = false;

//----- HTML AP config page --------------------------------
const char index_html_ap[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>WiFi Selection Form</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
</head>
<body>
  <h1>Configure WiFi</h1>
  <p>Enter your WiFi credentials, then click Submit.</p>
  <form action="/config" method="POST">
    <label for="ssid">SSID:</label>
    <input type="text" name="ssid"><br><br>
    <label for="pwd">Password:</label>
    <input type="password" name="pwd"><br><br>
    <input type="submit" value="Submit">
  </form>
</body>
</html>
)rawliteral";

//----- HTML Station I2C control page --------------------------------
const char index_html_sta[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>EMF 130-Year</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
</head>
<body>
  <h1>1 Byte DataBus Via I2C</h1>
    <form action="/data" method="POST">
      <label for="datain">Send Data (0-255):</label>
      <input type="number" name="datain" min ="0" max ="255">
      <input type="submit" value="Send">
    </form>
</body>
</html>
)rawliteral";

//----- Custom User Functions --------------------------------
//---------------------------------------------------------
// Sous programme scanI2C
// Auteur: Fuchs Nathan
// Desc.: Scan ports for all avalible address
// Ver. Date: V00 20251124 Création (YYYYMMDD)	
//---------------------------------------------------------
void scanI2C() {
  Serial.println("Scanning I2C bus...");

  uint8_t found = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t error = Wire.endTransmission(); // if no connection -> error == 1
    if (error == 0) {
      Serial.printf("Found device at 0x%02X\n", addr);
      found++;
    }
  }
 
  if (found == 0) {
    Serial.println("No I2C devices found.");
  } else {
    Serial.printf("Scan done, %u device(s) found.\n", found);
  }
}
 
//---------------------------------------------------------
// Sous programme initAP
// Auteur: Fuchs Nathan
// Desc.: Initialize Acesspoint
// Ver. Date: V03 20251124 Création (YYYYMMDD)	
//---------------------------------------------------------
void initAP() {
  WiFi.mode(WIFI_AP_STA); // WIFI_AP (AccessPoint Mode), WIFI_STA (Station Mode), WIFI_AP_STA (Dual Mode)
  WiFi.softAP(ap_ssid, ap_password);

  Serial.println();
  Serial.print("Access Point Name: ");
  Serial.println(ap_ssid);
  Serial.print("Access Point IP Address: ");
  Serial.println(WiFi.softAPIP());
}

//---------------------------------------------------------
// Sous programme startSTA
// Auteur: Fuchs Nathan
// Desc.: Initialize Wifi_connection
// Ver. Date: V01 20251124 Création (YYYYMMDD)	
//---------------------------------------------------------
void startSTA() {
  Serial.println();
  Serial.print("Starting STA to SSID: ");
  Serial.println(ssid_w);

  WiFi.begin(ssid_w.c_str(), password_w.c_str());
  staStarted = true;
  staConnected = false; 
}


void setup() {

  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  scanI2C();
  initAP();

//----- Root: if STA not yet connected, redirect to /config --------------------------------
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!staConnected) {
      request->redirect("/config");
    } else {
      request->send_P(404, "text/plain", "Not Found");
    }
  });
 
//----- Config: Hide config form --------------------------------
  server.on("/config", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(404, "text/plain", "Not found");
  });
 
//----- Config POST: get SSID and Password value and start STA --------------------------------
  server.on("/config", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!request->hasParam("token", true)) {
      request->send(403, "text/plain", "Missing token");
      return;
    }
    if (request->getParam("token", true)->value() != SECRET_TOKEN)
    {
      request->send(403, "text/plain", "Invalid Token");
      return;
    }
    if (request->hasParam(PARAM_INPUT_2, true)) {
      ssid_w = request->getParam(PARAM_INPUT_2, true)->value();
    }
    if (request->hasParam(PARAM_INPUT_3, true)) {
      password_w = request->getParam(PARAM_INPUT_3, true)->value();
    }
 
    Serial.print("Received SSID: ");
    Serial.println(ssid_w);
    Serial.print("Received PWD: ");
    Serial.println(password_w);
 
    startSTA();
 
    String msg = "<html><body><h2>Credentials saved.</h2>"
                 "<p>Now connect your phone/PC to your <b>WiFi</b> ("
                 + ssid_w +
                 "), then open the IP shown in the Serial Monitor (root path <b>/</b>).</p>"
                 "</body></html>";
    request->send(200, "text/html", msg);
  });

//----- data POST: get /data for I2C communication --------------------------------
  server.on("/data", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!request->hasParam("token", true)) {
      request->send(403, "text/plain", "Missing token");
      return;
    }
    if (request->getParam("token", true)->value() != SECRET_TOKEN)
    {
      request->send(403, "text/plain", "Invalid Token");
      return;
    }
    if (request->hasParam(PARAM_INPUT_1, true)) {
      datain     = request->getParam(PARAM_INPUT_1, true)->value();
      newRequest = true;
    }
    request->send_P(200, "text/plain", "OK");
  });
  
  server.onNotFound([](AsyncWebServerRequest *request){
    request->send(404, "text/plain", "Not Found");
  });
  
  server.begin();
  Serial.println("HTTP server started.");
  
}

void loop() {

//----- Non-blocking STA connection test --------------------------------
  static unsigned long lastCheck = 0;
  if (staStarted && !staConnected && millis() - lastCheck > 500) {
    lastCheck = millis();
    wl_status_t s = WiFi.status();
    if (s == WL_CONNECTED) {
      staConnected = true;
      Serial.println();
      Serial.print("STA connected. IP: ");
      Serial.println(WiFi.localIP());
    } else if (s == WL_CONNECT_FAILED) {
      Serial.println("STA connect failed. Check credentials.");
      staStarted = false;  // stop checking
    }
  }

//----- I2C: If new request is found, send data via I2C --------------------------------
  if (newRequest) {
    int value = datain.toInt();
    if (value >= 0 && value <= 255) {
      Wire.beginTransmission(PCF8574_ADDR);
      Wire.write((uint8_t)value);
      Wire.endTransmission();
 
      Serial.print("Sent value 0b");
      Serial.println(value, BIN);
    } else {
      Serial.print("Invalid value: ");
      Serial.println(datain);
    }
    newRequest = false;
  }
}

