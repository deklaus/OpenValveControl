/** @file  webUI.c
 *  @author  (c) Klaus Deutschkämer (https://github.com/deklaus)
 *  License: This software is licensed under the European Union Public Licence EUPL-1.2
 *           (see https://joinup.ec.europa.eu/collection/eupl/eupl-text-eupl-12 for details).
 *
 *  @brief Functions for WiFi User Interface (UI)
 */
/*  Change Log:
 *  2023-11-23 v0.6
 *  - Added webUI_bootload. Essentially displays a notification and sets "flags.bootload",
 *    which then is processed in the main loop.
 *  2023-11-07 v0.3
 *  - webUI_Root() eliminated. Web-UI is now a separate file (index.html) and uploaded via LittleFS.
 *  2023-09-26 v0.12
 *  - First issue
 *
 *  Weblinks: 
 *  https://links2004.github.io/Arduino/d3/d58/class_e_s_p8266_web_server.html
 *  https://github.com/esp8266/Arduino/tree/master/libraries/ESP8266WebServer
 *  https://arduino-esp8266.readthedocs.io/en/latest/filesystem.html
 */

// *** includes
#include  "ESP-ValveControl.h"

// *** data type, constant and macro definitions
// *** global variables
// *** private variables

// *** public function bodies

/** @brief  Sends Intel Hex-File to PIC Bootloader
 *  @param  char *path  Filename (must start with "/" and end with .hex)
 *  @return int  error
*/
void webUI_bootload (void)
{
  int     error = 0;
  String  str;
  String  htmlPage;
  htmlPage.reserve(128);  // prevent ram fragmentation

  htmlPage  = F("Update of PIC Firmware\n");

  if (server.hasArg("hexfile"))
  {
    str = server.arg("hexfile");
    str.toCharArray(hexfilename, sizeof(hexfilename));
    htmlPage += F("with hexfile: "); htmlPage += hexfilename; htmlPage += F("\n");

    if (!LittleFS.exists(hexfilename))
    {
      htmlPage += F("File doesn't exist! \n");
      for (uint8_t i = 0; i < server.args(); i++) 
      {
        htmlPage += server.argName(i) + "=" + server.arg(i) + "\n";
      }
    }
    else
    {
      htmlPage += "Starting bootloader - please wait for completion\n";
      htmlPage += "(check OLED display for status).\n";
      flags.bootload = 1;
    }    
  }
  else
  {
    htmlPage += F("Usage: <ip>/bootload?hexfile=filename.hex\n");
  }
  server.send(200, "text/plain", htmlPage);

} // webUI_bootload ()


/** @brief Handler for EEwrite. Arguments: <ESP_IP>/eewrite?addr=[2..510]&data=[0..65535]
 */
void webUI_eewrite ()
{
  int error = 0;
  char  buf[64];
  String htmlPage;
  htmlPage.reserve(128);  // prevent ram fragmentation

  if (server.hasArg("addr") && server.hasArg("data")) 
  {
    EEaddr = server.arg("addr").toInt();
    EEdata = server.arg("data").toInt();
    if      (EEaddr < 2 || EEaddr > 510)   error = E_ADDR_RANGE;
    else if (EEdata < 0 || EEdata > 65535) error = E_DATA_RANGE;
    else
    {
      htmlPage  = F("/EEwrite?addr="); htmlPage += EEaddr;  
      htmlPage += F("&data=");         htmlPage += EEdata;  
      htmlPage += F("\n");
      flags.eewrite = 1;  // set flag for triggering a EEwrite command to PIC
    }
  }
  else  error = E_EEWRITE_ARGC;
  if (error) 
  {
    htmlPage = F("Parameter error: \n");
    for (uint8_t i = 0; i < server.args(); i++) 
    {
      htmlPage += server.argName(i) + "=" + server.arg(i) + "\n";
    }
  }    
  server.send(200, "text/plain", htmlPage);

} // webUI_eewrite()


/** @brief Handler for logdata request.
 */
void webUI_logdata ()
{
  char  buf[128];
  String htmlPage;
  htmlPage.reserve(128);  // prevent ram fragmentation

  htmlPage = F("Requesting LogData from PIC Controller...\n");
  htmlPage += "Please allow approx. 10 seconds for completion,\n";
  htmlPage += "then read file 'logdata.csv' from LittleFS.\n";

  server.send(200, "text/plain", htmlPage);

  //server.sendHeader("Access-Control-Allow-Origin","*"); 
  server.send(200, "text/plain", htmlPage);

  flags.logdata = 1;

} // webUI_logdata ()


/** @brief Handler for MOVE. Arguments: <ESP_IP>/move?vz=[1..4]&set_pos=[0..100]&max_mA=[0.0 .. 100.0]
 */
void webUI_move ()
{
  int error = 1;  // preset!
  char  buf[64];
  String htmlPage;
  htmlPage.reserve(128);  // prevent ram fragmentation
  int   sel;
  int   pos;
  float mA;

  if (server.hasArg("vz") && server.hasArg("set_pos") && server.hasArg("max_mA")) 
  {
    sel = server.arg("vz").toInt();
    pos = server.arg("set_pos").toInt();
    mA  = server.arg("max_mA").toFloat();
    if (sel >= 1 && sel <= 4 && pos >= 0 && pos <= 100 && mA >= 0.0 && mA <= 100.) 
    {
      htmlPage  = F("/move?vz="); htmlPage += sel;  
      htmlPage += F("&set_pos=");     htmlPage += pos;  
      htmlPage += F("&max_mA=");
      sprintf(buf, "%.1f", mA);       htmlPage += buf;
      htmlPage += F("\n");

      vz = sel;
      set_pos[sel] = pos;
      max_mA[sel] = mA;
      flags.move = 1;   // set flag for triggering a MOVE command to PIC
      error = 0;
    }
  }
  if (error) 
  {
    htmlPage = F("Parameter error: \n");
    for (uint8_t i = 0; i < server.args(); i++) 
    {
      htmlPage += server.argName(i) + "=" + server.arg(i) + "\n";
    }
  }    
  server.send(200, "text/plain", htmlPage);

} // webUI_move()


/** @brief Handler for HOME. Arguments: <ESP_IP>/home?vz=[1..4]&max_mA=[0.0 .. 100.0]
 */
void webUI_home ()
{
  int error = 1;  // preset!
  char  buf[128];
  String htmlPage;
  htmlPage.reserve(128);  // prevent ram fragmentation
  int   sel;
  float mA;

  if (server.hasArg("vz") && server.hasArg("max_mA")) 
  {
    sel = server.arg("vz").toInt();
    mA  = server.arg("max_mA").toFloat();
    if (sel >= 1 && sel <= 4 && mA >= 0. && mA <= 100.) 
    {
      htmlPage  = F("/home?vz="); htmlPage += sel;  
      htmlPage += F("&max_mA=");
      sprintf(buf, "%.1f", mA);   htmlPage += buf;
      htmlPage += F("\n");

      vz = sel;
      max_mA[sel] = mA;
      flags.home = 1;   // set flag for triggering a HOME command to PIC
      error = 0;
    }
  }
  if (error) 
  {
    htmlPage = F("Parameter error: \n");
    for (uint8_t i = 0; i < server.args(); i++) 
    {
       htmlPage += server.argName(i) + "=" + server.arg(i) + "\n";
    }    
  }
  server.send(200, "text/plain", htmlPage);

} // webUI_home ()


/** @brief Handler for INFO request.
 */
void webUI_info ()
{
  bool pretty = true;
  String id[5];
  StaticJsonDocument<768> doc;  // size for serializing 

  doc["ESP"] = ESPversion;
  doc["PIC"] = PICversion;
  doc["SSID"] = ssid;
  doc["RSSI"] = WiFi.RSSI();
  doc["VBsum"] = vbemf_sum[1];

  if (server.hasArg("x")) 
  {
    // format devID[]: 00-11-22-33-44-55-66-77
    for (int i = 0; i < 5; i++)
    {
      for (int j = 0; j < 8; j++) 
      {
        char buf[4];
        sprintf(buf, "%02X-", sensor[i].devID[j]);
        id[i] += buf;
      }
      id[i].remove(id[i].length() - 1);   // delete last '-'
    }  

    JsonObject DS0 = doc.createNestedObject("DS0");
      DS0["temp"]   = String(sensor[0].temp, 2);
      DS0["adj"]    = String(sensor[0].adj, 2);
      DS0["devID"]  = id[0];
    JsonObject DS1 = doc.createNestedObject("DS1");
      DS1["temp"]   = String(sensor[1].temp, 2);
      DS1["adj"]    = String(sensor[1].adj, 2);
      DS1["devID"]  = id[1];
    JsonObject DS2 = doc.createNestedObject("DS2");
      DS2["temp"]   = String(sensor[2].temp, 2);
      DS2["adj"]    = String(sensor[2].adj, 2);
      DS2["devID"]  = id[2];
    JsonObject DS3 = doc.createNestedObject("DS3");
      DS3["temp"]   = String(sensor[3].temp, 2);
      DS3["adj"]    = String(sensor[3].adj, 2);
      DS3["devID"]  = id[3];
    JsonObject DS4 = doc.createNestedObject("DS4");
      DS4["temp"]   = String(sensor[4].temp, 2);
      DS4["adj"]    = String(sensor[4].adj, 2);
      DS4["devID"]  = id[4];
  } // if arg 'x'

  // format JSON as needed (pretty or without whitespace)
  if (pretty) serializeJsonPretty(doc, jStatus, sizeof(jStatus));
  else        serializeJson(doc, jStatus, sizeof(jStatus));

  //server.sendHeader("Access-Control-Allow-Origin","*"); 
  server.send(200, "text/plain", jStatus);

  flags.version = 1;      // update PIC firmware version (next loop)

} // webUI_info ()


/** @brief Handler for "SAVE" (@todo: POST). Arguments: <ESP_IP>/save?ssid=<string>&psk=<password>
 */
void webUI_save ()
{
  int error = 1;  // preset!
  char  buf[128];
  String htmlPage;
  htmlPage.reserve(256);  // prevent ram fragmentation
  String  id;
  String  pwd;

  if (server.hasArg("ssid") && server.hasArg("psk")) 
  {
    id = server.arg("ssid");
    pwd = server.arg("psk");
    htmlPage = F("{\n"
    "\"save\": {\n"
    "  \"ssid\": \""); htmlPage += id;  htmlPage += F("\",\n"
//    "  \"psk\": \"");  htmlPage += pwd; htmlPage += F("\"\n"
    "  \"psk\": \"");  htmlPage += "***"; htmlPage += F("\"\n"
    "  }\n}");

    strncpy(ssid, id.c_str(),  sizeof(ssid)); 
    ssid[sizeof(ssid)-1] = '\0';
    strncpy(psk,  pwd.c_str(), sizeof(psk));
    psk[sizeof(psk)-1] = '\0';

    flags.save = 1;   // set flag for new credentials (loop: save + reboot)
    error = 0;
  }
  if (error) 
  {
    htmlPage = F("Parameter error: \n");
    for (uint8_t i = 0; i < server.args(); i++) 
    {
       htmlPage += server.argName(i) + "=" + server.arg(i) + "\n";
    }    
  }
  server.send(200, "text/plain", htmlPage);

} // webUI_save ()


/** @brief Handler for STATUS request. \n
 *  Contains all readings and status' from PIC µC.
 *  May be extended, because data is parsed as JSON object (name:value).
 */
void webUI_status ()
{
  create_jStatus (jStatus, sizeof(jStatus), true);   // create pretty JSON document
  server.send(200, "text/plain", jStatus);

} // webUI_status ()


/** @brief Handler for all NotFound requests (invalid URIs)
 */
void webUI_notFound () 
{
  String message = "File Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  for (uint8_t i = 0; i < server.args(); i++) 
  { 
    message += " " + server.argName(i) + ": " + server.arg(i) + "\n"; 
  }
  server.send(404, "text/plain", message);

} // webUI_notFound ()

// *** private function bodies

/**
 End of File
 */