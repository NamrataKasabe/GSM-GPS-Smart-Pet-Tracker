# GSM-GPS-Smart-Pet-Tracker

GSM + GPS Based Smart Pet Tracker with Geofencing

An Arduino Nano-based smart pet tracking system that uses GPS and GSM technology to monitor a pet's location, establish a virtual safe zone (geofence), and notify the owner when the pet moves outside the designated area.

The project supports two tracking and communication approaches:

- SMS-based tracking: Retrieve location, configure the safe zone, and receive alerts through SMS commands.
- Blynk IoT-based tracking: Display GPS coordinates on a mobile dashboard and receive geofence notifications.

Features

- Real-time GPS coordinate acquisition using NEO-6M.
- GSM communication using SIM800L.
- Location tracking through Google Maps links.
- Geofencing with configurable safe-zone radius.
- Automatic SMS alerts when the pet exits the safe zone.
- Remote SMS commands for tracker configuration.
- EEPROM storage for owner number and geofence settings.
- Blynk IoT integration for mobile location monitoring.
- Push notifications for geofence events.

Hardware Requirements

Component| Quantity
Arduino Nano| 1
SIM800L GSM Module| 1
NEO-6M GPS Module| 1
GSM SIM Card| 1
3.7V Li-ion Battery / Suitable GSM Power Supply| 1
1000µF Capacitor| 1
Jumper Wires| As required
Breadboard / PCB| 1
Connecting wires and enclosure| As required

Software Requirements

- Arduino IDE
- TinyGPSPlus Library
- SoftwareSerial Library
- EEPROM Library (included with Arduino AVR core)
- Blynk IoT Platform
- SIM card with an active GSM connection and SMS service

Hardware Connections

1. GSM Module (SIM800L) to Arduino Nano

SIM800L Pin| Arduino Nano Pin
TXD| D7
RXD| D8
GND| GND
VCC| External regulated power supply

2. GPS Module (NEO-6M) to Arduino Nano

NEO-6M Pin| Arduino Nano Pin
TX| D4
RX| D3
VCC| 5V (if supported by breakout board)
GND| GND

3. Battery Monitoring (Optional)

Connection| Arduino Nano
Voltage divider output| A0
Divider ground| GND

Use an appropriate voltage divider to ensure the analog input never exceeds the Nano's permitted voltage.

Important wiring notes:

- GSM TX connects to Arduino RX.
- GSM RX connects to Arduino TX.
- GPS TX connects to Arduino RX.
- GPS RX connects to Arduino TX.
- All modules must share a common ground.
- Never power a bare SIM800L directly from the Arduino 5V output.
- Provide a stable power supply capable of handling the SIM800L's current peaks. Follow the exact voltage requirements of your module.
- Place a 1000µF capacitor across the GSM supply rails, observing polarity.

Working Principle

1. GPS Location Acquisition

The NEO-6M GPS module receives satellite signals and provides geographical coordinates.

The TinyGPSPlus library processes the GPS data and extracts:

- Latitude
- Longitude
- GPS location validity

2. GSM Communication

The SIM800L module communicates with the Arduino Nano using AT commands.

It provides SMS communication between the tracker and the owner's mobile phone.

3. Geofencing

A virtual safe zone is established using a predefined home latitude, longitude, and radius.

The distance between the pet's current GPS location and the home coordinates is calculated using the Haversine formula.

If the calculated distance exceeds the configured safe-zone radius, the tracker generates an alert.

4. SMS-Based Tracking

The owner can communicate with the tracker through predefined SMS commands.

SMS Command| Function
REGISTER| Registers the sender as the owner
LOCATION| Requests the current GPS location
SETHOME lat lon| Sets the home coordinates
SETRADIUS meters| Changes the geofence radius
STATUS| Requests tracker status and GPS information

Example commands:

REGISTER
LOCATION
SETHOME 18.5204 73.8567
SETRADIUS 100
STATUS

The tracker sends a Google Maps link containing the current GPS coordinates when a location request is processed.

5. Blynk IoT Integration

Blynk IoT provides a mobile interface for GPS tracking and remote monitoring.

The dashboard can include:

- Map Widget – Displays the pet's GPS location.
- Notification Events – Sends alerts when the pet exits the safe zone.
- Value Display – Displays additional information such as battery voltage.

The Arduino communicates with the Blynk platform through the GSM network using the configured authentication token and mobile network APN.

Blynk Configuration

1. Create an account on "Blynk IoT" (https://blynk.cloud/).
2. Create a template named "Pet Tracker".
3. Select the appropriate hardware and communication configuration supported by the installed Blynk library.
4. Create a device using the template.
5. Copy the device authentication token.
6. Configure the required datastreams.
7. Add a Map Widget to the dashboard.
8. Configure the geofence event with the event code "pet_alert".
9. Enable push notifications.
10. Add the authentication token and network APN to the Arduino sketch.

Note: The Blynk firmware and dashboard datastream configuration must use matching virtual pins and data formats.

Arduino Pin Configuration

Function| Pin
GSM RX| D7
GSM TX| D8
GPS RX| D4
GPS TX| D3
Battery Monitoring| A0

Installation and Setup

Step 1: Install Arduino IDE

Download and install Arduino IDE.

https://www.arduino.cc/en/software

Step 2: Install Required Library

Open Arduino IDE:

1. Navigate to Sketch.
2. Select Include Library.
3. Select Manage Libraries.
4. Search for "TinyGPSPlus".
5. Install the library.

SoftwareSerial and EEPROM are available through the Arduino AVR core.

Step 3: Prepare the SIM Card

1. Insert the SIM card into the SIM800L module.
2. Disable the SIM PIN using a mobile phone.
3. Ensure SMS service is active.
4. Verify GSM network registration.

Step 4: Connect the Hardware

Connect the Arduino Nano, SIM800L, and NEO-6M according to the wiring tables.

Check all power connections and common grounds before switching on the system.

Step 5: Upload the Arduino Sketch

1. Open the project sketch in Arduino IDE.
2. Select Arduino Nano as the board.
3. Select the correct processor and COM port.
4. Compile the program.
5. Upload the sketch.

Step 6: Configure the Tracker

Send the following SMS commands from the owner's mobile phone:

REGISTER
SETHOME 18.5204 73.8567
SETRADIUS 100

Replace the example coordinates with the actual home location.

Step 7: Test Location Tracking

Send:

LOCATION

The tracker should respond with a Google Maps location link when a valid GPS fix is available.

Step 8: Test Geofencing

1. Set the home coordinates.
2. Configure the safe-zone radius.
3. Move the tracker outside the configured radius.
4. Verify whether the automatic alert SMS is received.
5. Check the location link in the alert.

Step 9: Configure Blynk

Set up the Blynk dashboard and configure the authentication token, network APN, datastreams, and notification event.

Verify the GPS location and notification functionality.

Testing and Verification

Test| Expected Result
GPS acquisition| Valid latitude and longitude
GSM initialization| Successful modem response
SMS registration| Owner number stored
Location request| Google Maps location link
Home configuration| Coordinates saved
Radius configuration| Safe-zone radius updated
Geofence monitoring| Distance calculated
Geofence violation| Alert SMS generated
EEPROM storage| Configuration retained after restart
Blynk integration| Location displayed on dashboard
Push notification| Geofence event notification

Project Applications

- Pet location monitoring.
- Prevention of pet wandering.
- Remote location retrieval.
- Pet safety monitoring.
- GPS-based asset tracking.
- Basic geofencing applications.

Limitations

- GPS accuracy depends on satellite visibility and environmental conditions.
- GPS acquisition may take longer indoors.
- GSM functionality depends on network availability.
- Battery life depends on GPS updates and GSM transmission frequency.
- The device requires a stable power supply.
- The tracking unit must be securely enclosed and comfortably mounted.

Future Improvements

- Rechargeable battery management.
- Low-battery SMS notifications.
- Compact custom PCB design.
- Improved power optimization.
- Smaller and lighter enclosure.
- Enhanced GPS accuracy.
- Additional mobile dashboard controls.

License

This project is available for educational and non-commercial use. Please credit the original project when reusing or modifying the implementation.