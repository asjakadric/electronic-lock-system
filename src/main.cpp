#include <Arduino.h>
#include <Keypad.h>
#include <Servo.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servoMotor;


const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, 9};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);


const int greenLED = 12;
const int redLED = 13;
const int buzzer = 11;
const int servoPin = 10;


String password = "1234";
String inputPassword = "";

int failedAttempts = 0;


bool systemLocked = false;
unsigned long lockStartTime = 0;
const unsigned long lockDuration = 30000;


bool changePasswordMode = false;
bool enterNewPassword = false;

void unlockDoor() {

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pristup odobren");

  digitalWrite(greenLED, HIGH);


  tone(buzzer, 1500, 250);

  servoMotor.write(90);

  delay(5000);

  servoMotor.write(0);

  digitalWrite(greenLED, LOW);

  lcd.clear();
  lcd.print("Unesite lozinku:");
}

void wrongPassword() {

  failedAttempts++;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pogresna lozinka");

  digitalWrite(redLED, HIGH);

  tone(buzzer, 400, 1000);

  delay(1500);

  digitalWrite(redLED, LOW);

  if (failedAttempts >= 3) {

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ALARM!");

    for (int i = 0; i < 5; i++) {

      digitalWrite(redLED, HIGH);
      tone(buzzer, 300);

      delay(300);

      digitalWrite(redLED, LOW);
      noTone(buzzer);

      delay(300);
    }

    systemLocked = true;
    lockStartTime = millis();

    lcd.clear();
    lcd.print("Blokirano 30s");
  }
  else {

    lcd.clear();
    lcd.print("Preostalo: ");
    lcd.print(3 - failedAttempts);

    delay(1500);

    lcd.clear();
    lcd.print("Unesite lozinku:");
  }
}

void setup() {

  pinMode(greenLED, OUTPUT);
  pinMode(redLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  servoMotor.attach(servoPin);
  servoMotor.write(0);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Unesite lozinku:");
}

void loop() {


if (systemLocked) {

  unsigned long elapsed = millis() - lockStartTime;
  int remaining = (lockDuration - elapsed) / 1000;

  lcd.setCursor(0, 0);
  lcd.print("Blokirano      ");

  lcd.setCursor(0, 1);
  lcd.print("Preostalo: ");
  lcd.print(remaining);
  lcd.print("s   ");

  if (elapsed >= lockDuration) {

    systemLocked = false;
    failedAttempts = 0;

    lcd.clear();
    lcd.print("Unesite lozinku:");
  }

  return;
}

  char key = keypad.getKey();

  if (!key) return;

 
  if (key == 'A' && !changePasswordMode) {

    changePasswordMode = true;
    enterNewPassword = false;
    inputPassword = "";

    lcd.clear();
    lcd.print("Stara sifra:");

    return;
  }

 
  if (key >= '0' && key <= '9') {

    inputPassword += key;

    lcd.setCursor(0, 1);

    for (size_t i = 0; i < inputPassword.length(); i++) {
      lcd.print("*");
    }
  }


  if (key == '*') {

    inputPassword = "";

    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
  }


  if (key == '#') {

    if (changePasswordMode) {

      if (!enterNewPassword) {

        if (inputPassword == password) {

          enterNewPassword = true;
          inputPassword = "";

          lcd.clear();
          lcd.print("Nova sifra:");
        }
        else {

          lcd.clear();
          lcd.print("Netacna sifra");

          delay(2000);

          changePasswordMode = false;
          inputPassword = "";

          lcd.clear();
          lcd.print("Unesite lozinku:");
        }
      }
      else {

        password = inputPassword;

        lcd.clear();
        lcd.print("Sifra promij.");

        tone(buzzer, 1500, 250);

        delay(2000);

        changePasswordMode = false;
        enterNewPassword = false;
        inputPassword = "";

        lcd.clear();
        lcd.print("Unesite lozinku:");
      }

      return;
    }

    if (inputPassword == password) {

      failedAttempts = 0;
      unlockDoor();
    }
    else {

      wrongPassword();
    }

    inputPassword = "";
  }
}