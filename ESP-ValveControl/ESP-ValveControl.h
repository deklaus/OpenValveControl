/** @file   ESPValveControl.h
 *  @author  (c) Klaus Deutschkämer (https://github.com/deklaus)
 *  License: This software is licensed under the European Union Public Licence EUPL-1.2
 *           (see https://joinup.ec.europa.eu/collection/eupl/eupl-text-eupl-12 for details).
 *
 *  @brief  Declarations (external, defines, structs) for project ESPValveControl
 * 
 * Change Log:
 * 2026-12-19 v0.91
 * - Header file introduced, because the new introduced array of temperature sensors required
 *   references to it from various sub-files. This file collects all 'externals' and 'struct'
 *   definitions.
 *
 * @todo - 
 */

// *** data type, constant and macro definitions
//#define DEBUG_OUTPUT_DS1820   1   /* enable serial monitor: status DS18B20 */
//#define DEBUG_OUTPUT_STATUS   1   /* enable serial monitor: status read from PIC */
//#define DEBUG_OUTPUT_WIFI     1   /* enable serial monitor: WIFI status after connect */
//#define DEBUG_OUTPUT_INI      1   /* enable serial monitor: INI file functions */
//#define DEBUG_MQTT_PUBLISH    1   /* enable serial monitor: MQTT publish */

// *** function prototypes
extern int    cmd2pic (void);
extern void   create_jStatus (char *dest, int len, bool pretty);

extern void   DS18B20_init (void);
extern float  DS18B20_TempC (uint8_t index);

extern int    fw_download (char *rec);

extern void   webUI_bootload (void);
extern void   webUI_eewrite (void);
extern void   webUI_home (void);
extern void   webUI_info (void);
extern void   webUI_logdata (void);
extern void   webUI_move (void);
extern void   webUI_notFound (void);
//extern void   webUI_root (void);
extern void   webUI_save (void);
extern void   webUI_status (void);

extern void   OLED_init (void);
extern void   OLED_show (unsigned row, char *s);
extern void   OLED_update_status (void);

extern void   setupFS ();

extern int    setup_GetCstring (const char *path, const char *identifier, char *result, int Nmax);
extern int    setup_GetInt (const char *path, const char *identifier, int *result);
extern int    setup_GetFloat (const char *path, const char *identifier, float *result);
extern int    setup_ReadINI (const char *path);
extern int    setup_WriteCstring (const char *path, const char *identifier, char *s);

// *** private function prototypes
extern void   getPIClogdata (void);
extern void   getPICversion (void);

// bitfields are not really the optimum - a boolean flag_move, flag_home, ... might be the better choice!?
#ifndef FLAGS_H
#define FLAGS_H
struct FLAGS  //!<   flags to start tasks within loop()
{
  uint8_t move     :1;  //!< 0 exec move
  uint8_t home     :1;  //!< 1 exec home
  uint8_t status   :1;  //!< 2 exec status
  uint8_t save     :1;  //!< 3 exec save
  uint8_t bootload :1;  //!< 4 update PIC firmware
  uint8_t version  :1;  //!< 5 update PIC version
  uint8_t logdata  :1;  //!< 6 reads log data from PIC
  uint8_t eewrite  :1;  //!< 7 write to PIC EEPROM
  uint8_t          :1;  //!< 8 
}; 
#endif

// one-wire temperature sensors
#ifndef onewSENSOR_H
#define onewSENSOR_H
struct onewSENSOR
{
  float         temp;
  float         adj;
  DeviceAddress devID;
};
#endif

// *** extern references
extern onewSENSOR sensor[];
extern char       jStatus[768];

