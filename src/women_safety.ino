#include <LiquidCrystal_I2C.h>   // LCD library
#include <Wire.h>                // I2C communication
#include <SoftwareSerial.h>      // For GPS module

// LCD at I2C address 0x27 with 16x2
LiquidCrystal_I2C lcd(0x27, 16, 2);

// GPS Serial (RX=10, TX=11)
SoftwareSerial gps(10, 11);

const char *gpsRefString = "$GPGGA";
String gpsRespString = "";
String latitude = "No Range";
String longitude = "No Range";
int gpsRespCharCnt = 0;
bool gps_status = false;

const int buttonPin = 7;   // Panic button
bool btnState = HIGH;

#define BUZZER_PIN 13
int isGsmCmdReceived = 0;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  lcd.init();
  lcd.begin(16, 2);
  lcd.backlight();

  Serial.begin(9600);   // GSM
  gps.begin(9600);      // GPS

  lcd.print("Alert System for");
  lcd.setCursor(0, 1);
  lcd.print("Women in Vehicle");
  delay(1500);

  gsm_init();

  lcd.clear();
  lcd.print("GPS Initializing");
  lcd.setCursor(0, 1);
  lcd.print("No GPS Range");
  delay(1500);

  lcd.clear();
  lcd.print("System Ready");
}

void loop() {
  btnState = digitalRead(buttonPin);

  if (!btnState) { // Button pressed
    digitalWrite(BUZZER_PIN, HIGH);
    tracking(1);
    tracking(2);
    btnState = HIGH; // Reset state
  }

  serialEvent();

  if (isGsmCmdReceived) {
    isGsmCmdReceived = 0;
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// GSM command handler
void serialEvent() {
  if (Serial.available() > 0) {
    String incomingData = Serial.readString();
    if (incomingData.startsWith("STOP")) {
      isGsmCmdReceived = 1;
      lcd.clear();
      lcd.print("Alert Stopped");
    }
  }
}

// GSM initialization
void gsm_init() {
  lcd.clear();
  lcd.print("Finding Module...");
  bool at_flag = true;

  while (at_flag) {
    Serial.println("AT");
    while (Serial.available() > 0) {
      if (Serial.find("OK")) {
        at_flag = false;
      }
    }
    delay(1000);
  }

  lcd.clear();
  lcd.print("Module Connected");
  delay(1000);

  // Check SIM
  bool cpin_flag = true;
  while (cpin_flag) {
    Serial.println("AT+CPIN?");
    while (Serial.available() > 0) {
      if (Serial.find("+CPIN: READY")) {
        cpin_flag = false;
      }
    }
    delay(1000);
  }

  lcd.clear();
  lcd.print("SIM Ready");
  delay(1000);

  // Disable Echo
  Serial.println("ATE0");
  delay(500);

  // SMS Text Mode
  Serial.println("AT+CMGF=1");
  delay(500);

  // SMS Parameters
  Serial.println("AT+CSMP=17,167,0,0");
  delay(500);

  // SMS Indication
  Serial.println("AT+CNMI=2,2,0,0,0");
  delay(500);

  lcd.clear();
  lcd.print("Network Found");
  delay(1000);
}

// GPS event handler
void gpsEvent() {
  gpsRespString = "";
  gpsRespCharCnt = 0;
  gps_status = false;

  while (gps.available()) {
    char inChar = gps.read();
    gpsRespString += inChar;
    gpsRespCharCnt++;

    if (gpsRespCharCnt < 7) {
      if (gpsRespString[gpsRespCharCnt - 1] != gpsRefString[gpsRespCharCnt - 1]) {
        gpsRespString = "";
        gpsRespCharCnt = 0;
      }
    }

    if (inChar == '\n' && gpsRespCharCnt > 40 && gpsRespString.startsWith(gpsRefString)) {
      gps_status = true;
      break;
    }
  }
}

// GPS data parser
void set_gps() {
  gps_status = false;
  gpsEvent();

  if (!gps_status) {
    latitude = "No Range";
    longitude = "No Range";
  } else {
    int comma = 0;
    int x = 0;
    latitude = "";
    longitude = "";
    bool readingLat = false, readingLon = false;

    while (x < gpsRespString.length()) {
      if (gpsRespString[x] == ',') {
        comma++;
        if (comma == 2) readingLat = true;
        else if (comma == 4) {
          readingLat = false;
          readingLon = true;
        } else if (comma == 3 || comma == 5) {
          readingLat = false;
          readingLon = false;
        }
      } else if (readingLat) {
        latitude += gpsRespString[x];
      } else if (readingLon) {
        longitude += gpsRespString[x];
      }
      x++;
    }
  }

  lcd.clear();
  lcd.print("Lat:");
  lcd.print(latitude);
  lcd.setCursor(0, 1);
  lcd.print("Lon:");
  lcd.print(longitude);
}

// Send SMS content
void send_data(String message) {
  Serial.println(message);
  delay(200);
}

// Finish SMS
void send_sms() {
  Serial.write((char)26); // Ctrl+Z
  delay(1000);
  lcd.clear();
  lcd.print("Message Sent");
  delay(1000);
  lcd.clear();
  lcd.print("System Ready");
}

// Tracking function
void tracking(int mob_cnt) {
  set_gps();

  if (mob_cnt == 1) {
    Serial.println("AT+CMGS=\"+919538855742\"");
  } else {
    Serial.println("AT+CMGS=\"+917892888822\"");
  }

  delay(1000);

  send_data("Emergency! Location:");
  Serial.print("Lat:");
  Serial.println(latitude);
  Serial.print("Lon:");
  Serial.println(longitude);

  send_sms();
}
