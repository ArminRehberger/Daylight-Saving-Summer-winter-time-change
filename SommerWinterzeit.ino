#include <TimeLib.h>

void setup() {
  // ########## Serial Monitor
  Serial.begin(9600);
  while (!Serial && millis() < 1000) {} //wait for Serial Monitor
  Serial.println("Startup");

}

void loop() {
  // GPS time and date
  time_t GPStime;
  static tmElements_t tmGPStime = {0,0,0,0,0,0,0};
  // Timer write data to Teensy 4.1 (TFT)
  static unsigned long TimerWriteDataPreviousMillis = 0;
  static unsigned long TimerWriteDataCurrentMillis = 0;
  static bool WriteDataToTFT_Timeout = false;
  static uint8_t day = 1;

  // ########## Timer write data to Teensy 4.1 (TFT)
  TimerWriteDataCurrentMillis = millis();
  if(TimerWriteDataCurrentMillis - TimerWriteDataPreviousMillis >= 2000)
  {
    TimerWriteDataPreviousMillis = millis();
    WriteDataToTFT_Timeout = true;
  }

  // ###############################################################################################################
  // Execution every second

  // ########## Write data to Teensy 4.1 (TFT)
  if(WriteDataToTFT_Timeout == true)
  {
    WriteDataToTFT_Timeout = false;

    // Read UTC-Time
    tmGPStime.Second = 0;
    tmGPStime.Minute = 0;
    tmGPStime.Hour = 3;
    tmGPStime.Day = day;
    tmGPStime.Month = 10;
    tmGPStime.Year = 2026 - 1970; // year is offset from 1970

    day++;
    if(day>31)
      day=1;

    GPStime = makeTime(tmGPStime); // converts tmElements_t (hh:mm:ss dd:yy:mm) into time_t (number of seconds since 00:00, Jan 1 1970)
    breakTime(GPStime, tmGPStime); // converts time_t (number of seconds since 00:00, Jan 1 1970) into tmElements_t (hh:mm:ss dd:yy:mm:Wday(1..7))

    SerialPrintDateTime(tmGPStime, 1); // Input TimeSource, 1=GPS, 2=DCF, 3=NotSync

    // ########## Calculate summer - Wintertime
    // int year, int month, int day, int hour
    if (CalculateWintertime(tmGPStime.Year, tmGPStime.Month, tmGPStime.Day, tmGPStime.Hour) == 1)
      printf("Winterzeit aktiv\n");
    else
      printf("Sommerzeit aktiv\n");
    
    }
}


// ###############################################################################################################
// ###############################################################################################################
// Calculate wintertime
// Returns true in wintertime, false in summertime
// Input year is offset from 1970

// MEZ Mitteleuropäische Zeit (CET Central European Time)
// UTC time to UTC+1h (+3600s, MEZ winter time) or UTC+2h (+7200s, MEZ summer time)
// Uhrumstellung auf Sommerzeit MEZ: Letzter Sonntag im März 2 Uhr auf 3 Uhr. März hat 31 Tage
// Uhrumstellung auf Winterzeit MEZ: Letzter Sonntag im Oktober 3 Uhr auf 2 Uhr. Oktober hat 31 Tage
bool CalculateWintertime(uint8_t UTC_year, uint8_t UTC_month, uint8_t UTC_day, uint8_t UTC_hour)
{
  time_t CalculateWeekdayLastDayOfMonth;
  tmElements_t tmCalculateWeekdayLastDayOfMonth = {0,0,0,0,0,0,0};
  uint8_t LastSundayOfMonth;
  uint8_t DaysBack;

  // ##### Winter in Jan, Feb, Nov, Dec
  if( UTC_month < 3 || UTC_month > 10 ) // Wintertime in Jan, Feb, Nov, Dez
    return true; // -> Winter

  // ##### Summer in Apr, Mai, Jun, Jul, Aug, Sep
  if (UTC_month > 3 && UTC_month < 10) // Summertime in Apr, Mai, Jun, Jul, Aug, Sep
    return false; // -> Summer

  // ########## Calculate Summer - Wintertime
  // Calculate weekday of the last day of the month    
  tmCalculateWeekdayLastDayOfMonth.Second = 15; // Don't care about second
  tmCalculateWeekdayLastDayOfMonth.Minute = 15; // Don't care about minute
  tmCalculateWeekdayLastDayOfMonth.Hour = 15; // Don't care about hour
  tmCalculateWeekdayLastDayOfMonth.Day = 31; // 31, last day of March and October
  tmCalculateWeekdayLastDayOfMonth.Month = UTC_month; // March and October
  tmCalculateWeekdayLastDayOfMonth.Year = UTC_year; // year is offset from 1970

  CalculateWeekdayLastDayOfMonth = makeTime(tmCalculateWeekdayLastDayOfMonth); // converts tmElements_t (hh:mm:ss dd:yy:mm) into time_t (number of seconds since 00:00, Jan 1 1970)
  breakTime(CalculateWeekdayLastDayOfMonth, tmCalculateWeekdayLastDayOfMonth); // converts time_t (number of seconds since 00:00, Jan 1 1970) into tmElements_t (hh:mm:ss dd:yy:mm:Wday(1..7))

  // Tage zurückgehen, um zum letzten Sonntag vom March or October zu kommen
  // Wday: Day of the week (0-6), Sunday is day 0
  // Ist der 31. ein Sonntag (0), müssen wir 0 Tage zurück. Sonst wochentag-viele Tage
  DaysBack = (tmCalculateWeekdayLastDayOfMonth.Wday-1 == 0) ? 0 : tmCalculateWeekdayLastDayOfMonth.Wday-1;
  LastSundayOfMonth = 31 - DaysBack; // 31 = Last day of March and October

 // März: Prüfen ob nach dem letzten Sonntag (2:00 Uhr)
    if (UTC_month == 3)
    {
        if (UTC_day > LastSundayOfMonth)                   return false; // -> Summer
        if (UTC_day == LastSundayOfMonth && UTC_hour >= 2) return false; // -> Summer
        return true; // -> Winter
    }

    // Oktober: Prüfen ob vor dem letzten Sonntag (3:00 Uhr)
    if (UTC_month == 10)
    {
        if (UTC_day < LastSundayOfMonth)                  return false; // -> Summer
        if (UTC_day == LastSundayOfMonth && UTC_hour < 3) return false; // -> Summer
        return true; // -> Winter
    }

    return true; // -> Winter
}

// ###############################################################################################################
// ###############################################################################################################
// Serial print date and time
// Input TimeSource, 1=GPS, 2=DCF, 3=NotSync
void SerialPrintDateTime(tmElements_t tm, uint8_t TimeSource)
{
  char weekday[20]; // Day of the week (1-7), Sunday is day 1
  char msg[150];

  switch (tm.Wday) // Day of the week (1-7), Sunday is day 1
  {
    case 1:
      sprintf(weekday, "Sunday");
      break;   
    case 2:
      sprintf(weekday, "Monday");
      break;
    case 3:
      sprintf(weekday, "Tuesday");
      break;
    case 4:
      sprintf(weekday, "Wednesday");
      break;
    case 5:
      sprintf(weekday, "Thursday");
      break;
    case 6:
      sprintf(weekday, "Friday");
      break;
    case 7:
      sprintf(weekday, "Saturday");
      break;
    default:
      sprintf(weekday, "NA");
      break;
  }

  // Input TimeSource, 1=GPS, 2=DCF, 3=NotSync
  if(TimeSource == 1)
  {
    sprintf(msg, "GPSTime recieved: %02i:%02i:%04i-%02i:%02i:%02i ", tm.Day, tm.Month, tm.Year+1970, tm.Hour, tm.Minute, tm.Second);
  }
  if(TimeSource == 2)
  {
    sprintf(msg, "DCFTime recieved: %02i:%02i:%04i-%02i:%02i:%02i ", tm.Day, tm.Month, tm.Year+1970, tm.Hour, tm.Minute, tm.Second);
  }
  if(TimeSource == 3)
  {
    sprintf(msg, "Time not sync: %02i:%02i:%04i-%02i:%02i:%02i ", tm.Day, tm.Month, tm.Year+1970, tm.Hour, tm.Minute, tm.Second);
  }

  strcat(msg, weekday);
  Serial.println(msg);
  //Serial.println("");
}







