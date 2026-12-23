/** @file  DS18B20.c
 *  @author  (c) Klaus Deutschkämer (https://github.com/deklaus)
 *  License: This software is licensed under the European Union Public Licence EUPL-1.2
 *           (see https://joinup.ec.europa.eu/collection/eupl/eupl-text-eupl-12 for details).
 *
 *  @brief Functions for DS18B20 temperature sensor. \n
 *  Weblink: https://github.com/milesburton/Arduino-Temperature-Control-Library/blob/master/DallasTemperature.h
 */
/*  Change Log:
 *  2023-11-02
 *  - First issue
 */

// *** includes
#include <DallasTemperature.h>
#include  "ESP-ValveControl.h"

// *** data type, constant and macro definitions
const byte ONE_WIRE_PIN = D5;   // configure one wire pin @ESP8266

OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature DS18B20(&oneWire);

// *** global variables
// *** private variables
// *** public function bodies

/** @brief initializes the DS18B20.
 *  Declare this function in your project .ino.
 *  Call this function within setup().
 *  This function proceeds reading of the INI file. Therefore the sensor order is set
 *  by the DallasTemperature lib. When the INI file has all devIDs set to 00- you can 
 *  read all devIDs using the /status query and update the INI file as required.
 *  By adding one sensor after the other, you can assign each sensor to the proper VZ.
 */
void DS18B20_init ()
{
  char  buf[64];
  int   n_sensors;

  DS18B20.begin();
  DS18B20.setWaitForConversion(false);  //  // Async Mode (doesn't block sketch)

#ifdef DEBUG_OUTPUT_DS1820
  Serial.flush();   // Wait for the transmission of outgoing serial data to complete
  Serial.swap();    // map UART0 to serial monitor
  Serial.println();
  Serial.print("Parasite power is: "); 
  if (DS18B20.isParasitePowerMode()) Serial.println("ON");
  else                               Serial.println("OFF");
# endif

  if ((n_sensors = DS18B20.getDS18Count()) == 0)
  {
#ifdef DEBUG_OUTPUT_DS1820
    sprintf(buf, "No DS18B20 detected at pin %d", ONE_WIRE_PIN); 
    Serial.println(buf);
# endif
  }
  else
  {
    DeviceAddress addr;
    for (int i = 0; (i < n_sensors) && (i < 5); i++) 
    {
		  if (DS18B20.getAddress(addr, i)) 
      {
        for (uint8_t j = 0; j < 8; j++) sensor[i].devID[j] = addr[j];
        DS18B20.setResolution(sensor[i].devID, 12);
#ifdef DEBUG_OUTPUT_DS1820
        sprintf(buf, "DS18B20 detected at pin %d", ONE_WIRE_PIN); 
        Serial.println(buf);
        sprintf(buf, "(resolution set to %d bit)", DS18B20.getResolution(sensor[i].devID)); 
        Serial.println(buf);
# endif
      }
	  }
    DS18B20.requestTemperatures();  // start measuring of all sensors simultaneously
  } // else

#ifdef DEBUG_OUTPUT_DS1820
  Serial.flush();   // Waits for the transmission of outgoing serial data to complete
  Serial.swap();    // remap output to PIC
# endif

} // DS18B20_init ()


/** @brief Returns DS18B20 flow temperature in Celsius.
 *  Additionally, all return temperature sensors are read in this function and saved in struct sensor[].
 *  Declare this function in your project .ino.
 *  @param  index   Obsolete. In previous versions index 0 was used to return the 1st (and only) sensor value.
 *                  In newer versions all sensors are read and saved in the struct sensor[0..5].
 *                  The function returns the flow temperature (tempC) for compatibility reasons.
 */
float DS18B20_TempC (uint8_t index)
{
  float temp;

  for (int i = 0; i < 5; i++)   // total of 5 temperature, add adjust value.
  { // read all 5 sensors and store in sensor array. Not available sensors return -127°C.
    temp = DS18B20.getTempC(sensor[i].devID) + sensor[i].adj;
    if (temp < DEVICE_DISCONNECTED_C) temp = DEVICE_DISCONNECTED_C;
  
    sensor[i].temp = temp;    
  } // for

  DS18B20.requestTemperatures();  // initiate next measurements
  
  return (sensor[0].temp);        // flow temperature has index 0

} // DS18B20_TempC()


/* obsolete - delete when done
    uint8_t bitSet = 0;
    for (int j = 0; (j < 8) && (0 == bitSet); j++) bitSet |= sensor[i].devID[j];
    if (bitSet) {}
*/