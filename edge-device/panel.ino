#include <Adafruit_QMC5883P.h>
#include <Arduino.h>
#include <TinyGPS++.h>

#define GPS_BAUD 9600

TinyGPSPlus gps;
Adafruit_QMC5883P qmc;

void setup(){
  // Serial Monitor
  Serial.begin(115200);
  Serial1.begin(9600, SERIAL_8N1, D7, D6);
  
  Serial.println("Serial 2 started at 9600 baud rate");

  if (!qmc.begin()) {
    Serial.println("Failed to find QMC5883P chip");
    while (1)
      delay(10);
  }

  qmc.setMode(QMC5883P_MODE_NORMAL);

  qmc5883p_mode_t currentMode = qmc.getMode();

  qmc.setODR(QMC5883P_ODR_50HZ);

  qmc5883p_odr_t currentODR = qmc.getODR();

  qmc.setOSR(QMC5883P_OSR_4);
  qmc5883p_osr_t currentOSR = qmc.getOSR();

  qmc.setDSR(QMC5883P_DSR_2);
  qmc5883p_dsr_t currentDSR = qmc.getDSR();

  qmc.setRange(QMC5883P_RANGE_8G);
  qmc5883p_range_t currentRange = qmc.getRange();

  qmc.setSetResetMode(QMC5883P_SETRESET_ON);
  qmc5883p_setreset_t currentSetReset = qmc.getSetResetMode();


}

void loop(){
  static int range_counter = 0;
  static unsigned long last_range_change = 0;

  qmc.setRange(QMC5883P_RANGE_8G);

  if (qmc.isDataReady()) {

    int16_t x, y, z;
    float gx, gy, gz;
    String cardinal;

    if (qmc.getRawMagnetic(&x, &y, &z)) {
      Serial.print("Raw - X: ");
      Serial.print(x);
      Serial.print(" Y: ");
      Serial.print(y);
      Serial.print(" Z: ");
      Serial.print(z);

      float headingRadians = atan2(y, x);
      float headingDegrees = headingRadians * 180 / PI;
      float declinationAngle = 11.41666666666667;

      headingDegrees += declinationAngle;

      if (headingDegrees < 0) {
        headingDegrees += 360;
      }

      if (headingDegrees > 348.75 || headingDegrees < 11.25) {
        cardinal = " N";
      }
      else if (headingDegrees > 11.25 && headingDegrees < 33.75) {
        cardinal = " NNE";
      }
      else if (headingDegrees > 33.75 && headingDegrees < 56.25) {
        cardinal = " NE";
      }
      else if (headingDegrees > 56.25 && headingDegrees < 78.75) {
        cardinal = " ENE";
      }
      else if (headingDegrees > 78.75 && headingDegrees < 101.25) {
        cardinal = " E";
      }
      else if (headingDegrees > 101.25 && headingDegrees < 123.75) {
        cardinal = " ESE";
      }
      else if (headingDegrees > 123.75 && headingDegrees < 146.25) {
        cardinal = " SE";
      }
      else if (headingDegrees > 146.25 && headingDegrees < 168.75) {
        cardinal = " SSE";
      }
      else if (headingDegrees > 168.75 && headingDegrees < 191.25) {
        cardinal = " S";
      }
      else if (headingDegrees > 191.25 && headingDegrees < 213.75) {
        cardinal = " SSW";
      }
      else if (headingDegrees > 213.75 && headingDegrees < 236.25) {
        cardinal = " SW";
      }
      else if (headingDegrees > 236.25 && headingDegrees < 258.75) {
        cardinal = " WSW";
      }
      else if (headingDegrees > 258.75 && headingDegrees < 281.25) {
        cardinal = " W";
      }
      else if (headingDegrees > 281.25 && headingDegrees < 303.75) {
        cardinal = " WNW";
      }
      else if (headingDegrees > 303.75 && headingDegrees < 326.25) {
        cardinal = " NW";
      }
      else if (headingDegrees > 326.25 && headingDegrees < 348.75) {
        cardinal = " NNW";
      }

      Serial.print("Heading: ");
      Serial.print(headingDegrees);
      Serial.println(cardinal);

      delay(250);
      

      delay(200);
}

  }

}