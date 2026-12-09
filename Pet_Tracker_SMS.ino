Libraries required:
TinyGPSPlus
AltSoftSerial (for reliable separation of the two serial connections)
EEPROM (included with Arduino IDE)
Updated wiring for this sketch:
Module Arduino Nano
SIM800L TX D8
SIM800L RX D9
NEO-6M TX D4
NEO-6M RX D3
Battery divider output A0
Common GND GND
Note: AltSoftSerial uses fixed pins on the Nano: D8 (RX) and D9 (TX). This is different from the earlier D7/D8 GSM wiring.
Complete SMS sketch


#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <AltSoftSerial.h>
#include <EEPROM.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

// SIM800L: D8 RX, D9 TX (AltSoftSerial)
// NEO-6M: D4 RX, D3 TX
AltSoftSerial gsmSerial;
SoftwareSerial gpsSerial(4, 3);

TinyGPSPlus gps;

const unsigned long GEO_INTERVAL = 30000UL;
const unsigned long ALERT_COOLDOWN = 300000UL;
const unsigned long GPS_MAX_AGE = 10000UL;

unsigned long lastGeoCheck = 0;
unsigned long lastAlert = 0;

const byte EEPROM_ADDRESS = 0;
const byte CONFIG_MAGIC = 0xA5;

struct TrackerConfig {
  float homeLat;
  float homeLon;
  unsigned long radius;
  char owner[20];
  byte valid;
};

TrackerConfig config;

String smsSender = "";
String smsLine = "";
bool nextLineIsSMS = false;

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

bool hasGPSFix() {
  return gps.location.isValid() &&
         gps.location.age() < GPS_MAX_AGE;
}

void saveConfig() {
  config.valid = CONFIG_MAGIC;
  EEPROM.put(EEPROM_ADDRESS, config);
}

void loadConfig() {
  EEPROM.get(EEPROM_ADDRESS, config);

  if (config.valid != CONFIG_MAGIC) {
    config.homeLat = 0;
    config.homeLon = 0;
    config.radius = 100;
    config.owner[0] = '\0';
    saveConfig();
  }

  config.owner[sizeof(config.owner) - 1] = '\0';
}

bool isOwner(const String &number) {
  return number == String(config.owner);
}

void sendSMS(const String &number, const String &message) {
  if (number.length() == 0) return;

  gsmSerial.println(F("AT+CMGF=1"));
  delay(300);

  gsmSerial.print(F("AT+CMGS=\""));
  gsmSerial.print(number);
  gsmSerial.println(F("\""));

  delay(500);

  gsmSerial.print(message);
  delay(300);

  gsmSerial.write(26);
  delay(4000);

  Serial.println(F("SMS transmission attempted."));
}

void processSMS(String message, String sender) {
  message.trim();
  message.toUpperCase();
  sender.trim();

  Serial.print(F("SMS from: "));
  Serial.println(sender);

  Serial.print(F("Command: "));
  Serial.println(message);

  // First registration only.
  if (message == "REGISTER") {
    if (strlen(config.owner) == 0) {
      sender.toCharArray(config.owner, sizeof(config.owner));
      saveConfig();
      sendSMS(sender, "Tracker registration successful.");
    } else if (isOwner(sender)) {
      sendSMS(sender, "You are already registered.");
    } else {
      sendSMS(sender, "Registration denied. Owner already exists.");
    }
    return;
  }

  // All other commands require owner authorization.
  if (!isOwner(sender)) {
    sendSMS(sender, "Unauthorized number.");
    return;
  }

  if (message == "LOCATION") {
    if (hasGPSFix()) {
      String link = "https://maps.google.com/?q=";
      link += String(gps.location.lat(), 6);
      link += ",";
      link += String(gps.location.lng(), 6);

      sendSMS(sender, "Pet location: " + link);
    } else {
      sendSMS(sender, "GPS fix unavailable. Try outdoors.");
    }
    return;
  }

  if (message.startsWith("SETHOME ")) {
    float lat, lon;

    int count = sscanf(message.c_str(),
                       "SETHOME %f %f", &lat, &lon);

    if (count == 2 && lat >= -90 && lat <= 90 &&
        lon >= -180 && lon <= 180) {

      config.homeLat = lat;
      config.homeLon = lon;
      saveConfig();

      sendSMS(sender, "Home coordinates saved.");
    } else {
      sendSMS(sender, "Use: SETHOME latitude longitude");
    }
    return;
  }

  if (message.startsWith("SETRADIUS ")) {
    unsigned long radius = 0;

    int count = sscanf(message.c_str(),
                       "SETRADIUS %lu", &radius);

    if (count == 1 && radius >= 10 && radius <= 10000) {
      config.radius = radius;
      saveConfig();

      sendSMS(sender, "Safe radius updated: " +
              String(radius) + " meters.");
    } else {
      sendSMS(sender, "Radius must be between 10 and 10000 meters.");
    }
    return;
  }

  if (message == "STATUS") {
    String reply = "PET TRACKER STATUS\n";

    if (hasGPSFix()) {
      reply += "Latitude: ";
      reply += String(gps.location.lat(), 6);
      reply += "\nLongitude: ";
      reply += String(gps.location.lng(), 6);
    } else {
      reply += "GPS: No valid fix";
    }

    reply += "\nHome: ";
    reply += String(config.homeLat, 6);
    reply += ",";
    reply += String(config.homeLon, 6);

    reply += "\nRadius: ";
    reply += String(config.radius);
    reply += "m";

    if (hasGPSFix() &&
        !(config.homeLat == 0 && config.homeLon == 0)) {
      double distance = distanceMeters(
        config.homeLat, config.homeLon,
        gps.location.lat(), gps.location.lng()
      );

      reply += "\nDistance: ";
      reply += String(distance, 1);
      reply += "m";
    }

    sendSMS(sender, reply);
    return;
  }

  sendSMS(sender,
    "Commands: REGISTER, LOCATION, SETHOME, SETRADIUS, STATUS");
}

void extractSMSHeader(String line) {
  int firstQuote = line.indexOf('"');
  int secondQuote = line.indexOf('"', firstQuote + 1);

  if (firstQuote >= 0 && secondQuote > firstQuote) {
    smsSender = line.substring(firstQuote + 1, secondQuote);
    nextLineIsSMS = true;
  }
}

void handleGSM() {
  while (gsmSerial.available()) {
    char c = gsmSerial.read();

    if (c == '\r') continue;

    if (c == '\n') {
      smsLine.trim();

      if (smsLine.startsWith("+CMT:")) {
        extractSMSHeader(smsLine);
      } else if (nextLineIsSMS) {
        nextLineIsSMS = false;
        processSMS(smsLine, smsSender);
      }

      smsLine = "";
    } else {
      if (smsLine.length() < 150) {
        smsLine += c;
      }
    }
  }
}

void checkGeofence() {
  if (!hasGPSFix()) return;

  if (config.homeLat == 0 && config.homeLon == 0) return;
  if (strlen(config.owner) == 0) return;

  double distance = distanceMeters(
    config.homeLat,
    config.homeLon,
    gps.location.lat(),
    gps.location.lng()
  );

  Serial.print(F("Distance from home: "));
  Serial.println(distance);

  if (distance > config.radius) {
    if (lastAlert == 0 ||
        millis() - lastAlert >= ALERT_COOLDOWN) {

      lastAlert = millis();

      String alert = "WARNING! Pet left safe zone. ";
      alert += "Location: https://maps.google.com/?q=";
      alert += String(gps.location.lat(), 6);
      alert += ",";
      alert += String(gps.location.lng(), 6);

      sendSMS(String(config.owner), alert);
    }
  }
}

void setup() {
  Serial.begin(9600);

  gpsSerial.begin(9600);
  gsmSerial.begin(9600);

  loadConfig();

  Serial.println(F("Starting Pet Tracker..."));

  delay(2000);

  gsmSerial.println(F("AT"));
  delay(500);

  gsmSerial.println(F("ATE0"));
  delay(300);

  gsmSerial.println(F("AT+CMGF=1"));
  delay(300);

  gsmSerial.println(F("AT+CNMI=2,2,0,0,0"));
  delay(300);

  Serial.println(F("Tracker initialized."));
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  handleGSM();

  if (millis() - lastGeoCheck >= GEO_INTERVAL) {
    lastGeoCheck = millis();
    checkGeofence();
  }
}
