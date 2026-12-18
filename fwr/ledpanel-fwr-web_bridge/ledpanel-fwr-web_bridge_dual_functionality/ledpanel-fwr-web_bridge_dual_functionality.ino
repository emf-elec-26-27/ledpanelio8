/*******************************************************************************
 * File:      ledpanel-fwr-web_bridge_dual_functionality.ino
 * Author:    Fuchs Nathan
 * Company:   EMF (Ecole des Métiers de Fribourg) http://www.emf.ch
 * Desc.:     Webserver bridge and I2C transmission of a Byte
 * Ver. Date: V1.1 20251212 Création (YYYYMMDD)            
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
 
//----- Network credentials Securized --------------------------------
String ssid_Sec = "emfphie";//RPi2-Network
String password_Sec = "emfphiewifi";//TesTT1652li

//----- Network credentials Debug --------------------------------
String ssid_Deb = "";
String password_Deb = "";

//----- AsyncWebServer --------------------------------
AsyncWebServer server(80);
 
//----- HTML Definitions --------------------------------
const char* PARAM_INPUT_1 = "datain";
const char* PARAM_INPUT_2 = "ssid";
const char* PARAM_INPUT_3 = "pwd";
const char* SECRET_TOKEN = "TesTT1652li";
String datain;
 
//----- Switch definiton --------------------------------
const uint8_t SW = 36;
 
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
// Sous programme startSTA_secured
// Auteur: Fuchs Nathan
// Desc.: Initialize Wifi_connection
// Ver. Date: V01 20251124 Création (YYYYMMDD)  
//---------------------------------------------------------
void startSTA_Secured() {
  Serial.println();
  Serial.print("Starting STA to SSID: ");
  Serial.println(ssid_Sec);
 
  WiFi.begin(ssid_Sec.c_str(), password_Sec.c_str());
  staStarted = true;
  staConnected = false;
}

//---------------------------------------------------------
// Sous programme startSTA_Debug
// Auteur: Fuchs Nathan
// Desc.: Initialize Wifi_connection
// Ver. Date: V01 20251124 Création (YYYYMMDD)  
//---------------------------------------------------------
void startSTA_Debug() {
  Serial.println();
  Serial.print("Starting STA to SSID: ");
  Serial.println(ssid_Deb);
 
  WiFi.begin(ssid_Deb.c_str(), password_Deb.c_str());
  staStarted = true;
  staConnected = false;
}
 
//---------------------------------------------------------
// Sous programme init_ver_secured
// Auteur: Fuchs Nathan
// Desc.: Initialize the securized main version
// Ver. Date: V01 20251124 Création (YYYYMMDD)  
//---------------------------------------------------------
void init_ver_secured() {

//----- Start Station Connection --------------------------------
  startSTA_Secured();
 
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
//---------------------------------------------------------
// Sous programme init_ver_debug
// Auteur: Fuchs Nathan
// Desc.: Initialize the non-securized debug version
// Ver. Date: V01 20251212 Création (YYYYMMDD)  
//---------------------------------------------------------
void init_ver_debug() {
//----- Root: if STA not yet connected, redirect to /config else continue with /data--------------------------------
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!staConnected) {
      request->redirect("/config");
    } else {
      request->redirect("/data");
    }
  });
 
//----- Config: Show config form --------------------------------
  server.on("/config", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html_ap);
  });
 
//----- Config POST: get SSID and Password value and start STA --------------------------------
  server.on("/config", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->hasParam(PARAM_INPUT_2, true)) {
      ssid_Deb = request->getParam(PARAM_INPUT_2, true)->value();
    }
    if (request->hasParam(PARAM_INPUT_3, true)) {
      password_Deb = request->getParam(PARAM_INPUT_3, true)->value();
    }
 
    Serial.print("Received SSID: ");
    Serial.println(ssid_Deb);
    Serial.print("Received PWD: ");
    Serial.println(password_Deb);
 
    startSTA_Debug();
 
    String msg = "<html><body><h2>Credentials saved.</h2>"
                "<p>Now connect your phone/PC to your <b>WiFi</b> ("
                + ssid_Deb +
                "), then open the IP shown in the Serial Monitor (root path <b>/</b>).</p>"
                "</body></html>";
    request->send(200, "text/html", msg);
  });
 
//----- Data: Show data form --------------------------------
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
  request->send_P(200, "text/html", index_html_sta);
  });
 
//----- data POST: get /data for I2C communication --------------------------------
  server.on("/data", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->hasParam(PARAM_INPUT_1, true)) {
      datain     = request->getParam(PARAM_INPUT_1, true)->value();
      newRequest = true;
    }
    request->send_P(200, "text/html", index_html_sta);
  });
 
  server.begin();
  Serial.println("HTTP server started.");
}
//---------------------------------------------------------
// setup
// Auteur: Fuchs Nathan
// Desc.: Initialize startup sequence and prepare the POST parameters
// Ver. Date: V01 20251124 Création (YYYYMMDD)  
//---------------------------------------------------------
void setup() {
 
  Serial.begin(115200);
  delay(50);
  pinMode(SW, INPUT); // default state is HIGH digitalRead(SW) == HIGH/LOW;
  delay(50);
  Serial.println();
  Serial.print("The button state is:");
  Serial.print(digitalRead(SW));
  Serial.println();
  Wire.begin(I2C_SDA, I2C_SCL);
  scanI2C();
 
  if(digitalRead(SW) == HIGH) // Switch at HIGH position
  {
    delay(60000);
    Serial.println();
    Serial.print("1-Min Startup Timer Over");    
    init_ver_secured(); // Use main/securized version
  }
  else if(digitalRead(SW) == LOW) // Switch at LOW position
  {
    initAP();
    delay(500);
    init_ver_debug(); // Use debug/non-securized version
  }
 
}
//---------------------------------------------------------
// loop
// Auteur: Fuchs Nathan
// Desc.: Check connection and listen for requests
// Ver. Date: V01 20251124 Création (YYYYMMDD)  
//---------------------------------------------------------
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