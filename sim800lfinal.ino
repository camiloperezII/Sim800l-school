#include <SoftwareSerial.h>

// SIM800L serial pins
#define SIM800_TX D5   
#define SIM800_RX D6   
SoftwareSerial sim800(SIM800_TX, SIM800_RX);

// Output pins
#define RED_LED     D1
#define GREEN_LED   D2
#define ORANGE_LED  D7   
#define BUZZER      D0   

String phoneNumber = "enterphoneno.";

// ---- SETUP ----
void setup() {
  Serial.begin(115200);
  delay(200);

  
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(ORANGE_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(ORANGE_LED, LOW);
  digitalWrite(BUZZER, LOW);

  // Stable baud for ESP8266
  sim800.begin(4800);   
  delay(500);

  sendAT("AT");
  sendAT("ATE0");
  sendAT("AT+CMGF=1");
  sendAT("AT+CSCS=\"GSM\"");
  sendAT("AT+CNMI=1,2,0,0,0");

  sendSMS(phoneNumber,
          "Device Online.\n"
          "Commands:\n"
          "REDON/REDOFF\n"
          "GREENON/GREENOFF\n"
          "YELLOWON/YELLOWOFF\n"
          "BUZZERON/BUZZEROFF\n"
          "ALLON/ALLOFF\n"
          "STATUS");
}

// ---- LOOP ----
// Reads FULL SMS (fixes fragmentation issue)
void loop() {
  if (sim800.available()) {

    String data = "";
    unsigned long timeout = millis();

    while (millis() - timeout < 100) {
      while (sim800.available()) {
        char c = sim800.read();
        data += c;
        timeout = millis();   
      }
    }

    if (data.length() > 0) {
      Serial.println("\n--- RAW SIM800 DATA ---");
      Serial.println(data);
    }

    // Detect SMS content
    if (data.indexOf("+CMT:") != -1) {
      int msgStart = data.indexOf("\n", data.indexOf("+CMT:")) + 1;
      String message = data.substring(msgStart);

      message.trim();
      message.toUpperCase();

      Serial.println("\n--- SMS MESSAGE ---");
      Serial.println(message);

      processSMS(message);
    }
  }
}

// ---- PROCESS SMS ----
void processSMS(String msg) {

  
  if (msg.indexOf("REDON") != -1) {
    digitalWrite(RED_LED, HIGH);
    sendSMS(phoneNumber, "RED is ON");
    return;
  }
  if (msg.indexOf("REDOFF") != -1) {
    digitalWrite(RED_LED, LOW);
    sendSMS(phoneNumber, "RED is OFF");
    return;
  }

  
  if (msg.indexOf("GREENON") != -1) {
    digitalWrite(GREEN_LED, HIGH);
    sendSMS(phoneNumber, "GREEN is ON");
    return;
  }
  if (msg.indexOf("GREENOFF") != -1) {
    digitalWrite(GREEN_LED, LOW);
    sendSMS(phoneNumber, "GREEN is OFF");
    return;
  }

  
  if (msg.indexOf("YELLOWON") != -1) {
    digitalWrite(ORANGE_LED, HIGH);
    sendSMS(phoneNumber, "YELLOW is ON");
    return;
  }
  if (msg.indexOf("YELLOWOFF") != -1) {
    digitalWrite(ORANGE_LED, LOW);
    sendSMS(phoneNumber, "YELLOW is OFF");
    return;
  }

  
  if (msg.indexOf("BUZZERON") != -1) {
    digitalWrite(BUZZER, HIGH);
    sendSMS(phoneNumber, "BUZZER is ON");
    return;
  }
  if (msg.indexOf("BUZZEROFF") != -1) {
    digitalWrite(BUZZER, LOW);
    sendSMS(phoneNumber, "BUZZER is OFF");
    return;
  }

  
  if (msg.indexOf("ALLON") != -1) {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(ORANGE_LED, HIGH);
    digitalWrite(BUZZER, HIGH);
    sendSMS(phoneNumber, "All devices ON");
    return;
  }

  
  if (msg.indexOf("ALLOFF") != -1) {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(ORANGE_LED, LOW);
    digitalWrite(BUZZER, LOW);
    sendSMS(phoneNumber, "All devices OFF");
    return;
  }

  
  if (msg.indexOf("STATUS") != -1) {
    String st =
      "STATUS:\n"
      "RED: " + String(digitalRead(RED_LED) ? "ON" : "OFF") + "\n" +
      "GREEN: " + String(digitalRead(GREEN_LED) ? "ON" : "OFF") + "\n" +
      "YELLOW: " + String(digitalRead(ORANGE_LED) ? "ON" : "OFF") + "\n" +
      "BUZZER: " + String(digitalRead(BUZZER) ? "ON" : "OFF");

    sendSMS(phoneNumber, st);
    return;
  }

  
  sendSMS(phoneNumber, "Invalid command. Send STATUS for help.");
}

// ---- SEND SMS ----
void sendSMS(String number, String message) {
  sim800.print("AT+CMGS=\"");
  sim800.print(number);
  sim800.println("\"");
  delay(300);

  sim800.print(message);
  delay(200);

  sim800.write(26);  // CTRL+Z
  delay(3000);
}

// ---- AT COMMAND ----
void sendAT(String cmd) {
  sim800.println(cmd);
  delay(500);

  while (sim800.available()) {
    Serial.println(sim800.readString());
  }
}
