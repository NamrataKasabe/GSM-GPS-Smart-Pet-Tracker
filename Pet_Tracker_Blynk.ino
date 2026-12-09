Required libraries:
TinyGPSPlus
TinyGSM
Blynk
AltSoftSerial
SoftwareSerial
Blynk configuration
Before uploading:
Create a Blynk template named Pet Tracker.
Create a Location Datastream on virtual pin V1.
Create an event with event code pet_alert.
Enable push notifications for that event.
Copy your device authentication token.
The Blynk Map location format uses longitude first, then latitude. 



#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Pet Tracker"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

#define TINY_GSM_MODEM_SIM800

#include <TinyGsmClient.h>
#include <BlynkSimpleTinyGSM.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <AltSoftSerial.h>
#include <math.h>

// GSM uses AltSoftSerial:
// Nano D8 = RX, D9 = TX
AltSoftSerial SerialGSM;

// GPS uses SoftwareSerial:
// Nano D4 = RX, D3 = TX
SoftwareSerial SerialGPS(4, 3);

TinyGPSPlus gps;
TinyGsm modem(SerialGSM);
BlynkTimer timer;

// CHANGE THIS FOR YOUR SIM OPERATOR.
char apn[] = "YOUR_APN";
char user[] = "";
char pass[] = "";

// Set your home coordinates.
const double homeLat = 18.5204;
const double homeLon = 73.8567;

// Safe-zone radius in meters.
const double geoRadius = 100.0;

const unsigned long ALERT_COOLDOWN = 300000UL;
const unsigned long GPS_MAX_AGE = 10000UL;

unsigned long lastAlert = 0;

bool hasGPSFix() {
  return gps.location.isValid() &&
         gps.location.age() < GPS_MAX_AGE;
}

double distanceMeters(double lat1, double lon1,
                      double lat2, double lon2) {
  const double R = 6371000.0;

  double dLat = radians(lat2 - lat1);
  double dLon = radians(lon2 - lon1);

  double a = sin(dLat / 2) * sin(dLat / 2) +
    cos(radians(lat1)) * cos(radians(lat2)) *
    sin(dLon / 2) * sin(dLon / 2);

  double c = 2 * atan2(sqrt(a), sqrt(1.0 - a));

  return R * c;
}

void sendLocation() {
  if (!hasGPSFix()) {
    Serial.println(F("Waiting for valid GPS fix."));
    return;
  }

  double lat = gps.location.lat();
  double lon = gps.location.lng();

  Serial.print(F("Latitude: "));
  Serial.println(lat, 6);

  Serial.print(F("Longitude: "));
  Serial.println(lon, 6);

  // Blynk Location Datastream.
  // Longitude must be sent before latitude.
  Blynk.virtualWrite(V1, lon, lat);

  checkGeofence(lat, lon);
}

void checkGeofence(double lat, double lon) {
  double distance = distanceMeters(
    homeLat, homeLon, lat, lon
  );

  Serial.print(F("Distance from home: "));
  Serial.println(distance);

  if (distance > geoRadius) {
    if (lastAlert == 0 ||
        millis() - lastAlert >= ALERT_COOLDOWN) {

      lastAlert = millis();

      Blynk.logEvent(
        "pet_alert",
        "Warning! Your pet has left the safe zone."
      );

      Serial.println(F("Geofence alert sent."));
    }
  }
}

void setup() {
  Serial.begin(9600);

  SerialGPS.begin(9600);
  SerialGSM.begin(9600);

  delay(2000);

  Serial.println(F("Starting GPS Pet Tracker..."));

  Serial.println(F("Initializing GSM modem..."));

  // Connect to modem and Blynk.
  Blynk.begin(
    BLYNK_AUTH_TOKEN,
    modem,
    apn,
    user,
    pass
  );

  Serial.println(F("Blynk connected."));

  timer.setInterval(5000L, sendLocation);
}

void loop() {
  // Read GPS continuously.
  while (SerialGPS.available()) {
    gps.encode(SerialGPS.read());
  }

  Blynk.run();
  timer.run();
}
