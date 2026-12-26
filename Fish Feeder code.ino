#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>
#include <Wire.h>
#include <Servo.h>

Servo myservo;
LiquidCrystal_I2C lcd(0x27, 20, 4); // set the LCD address to 0x27 if 0x3F not working

#define servoPin     9

const int button1   = 3;                   // button1 pin number - for setting the time
const int button2   = 4;                   // button2 pin number  - changing the value
const int button3   = 5;                   // button3 pin number  - Setting the alarm
const int button4   = 6;                   // button4 pin number  - Turn backlight on or off
bool lcdBacklight = true;

/////////////////////////----------------------- code for buzzer
// Define the pin for the buzzer
const int buzzerPin = 13;

// Define tone frequencies in Hz
const int shortToneFreq = 500;  // Frequency for the short "tee"
const int longToneFreq = 500;   // Frequency for the longer "teeeee"

// Define durations in milliseconds
const int shortDuration = 100;   // Duration of the short "tee"
const int longDuration = 450;    // Duration of the longer "teeeee"

// Define pause between tones in milliseconds
const int shortPause = 50;      // Pause between short tones
const int longPause = 300;      // Pause between sequences

// Define the states of the pattern
enum State {
  INITIAL_PAUSE,
  SHORT_TONE,
  SHORT_PAUSE,
  LONG_TONE,
  LONG_PAUSE,
};

// Keep track of the current state and timing
State currentState = INITIAL_PAUSE;
unsigned long lastEventTime = 0;  // To track the timing of events
int toneCount = 0;                // To count the short tones
bool alarming = false;
int alarming1 = LOW;
int mood = LOW;
//---------------------------------------------------------


void setup() {
  Serial.begin(9600);
  pinMode(button1,  INPUT_PULLUP);
  pinMode(button2, INPUT_PULLUP);
  pinMode(button3, INPUT_PULLUP);
  pinMode(button4, INPUT_PULLUP);

  pinMode(buzzerPin, OUTPUT);
  noTone(buzzerPin);  // Ensure the buzzer is off at the start
  myservo.attach(servoPin);
  myservo.write(0);

  lcd.init();             //initiate the LCD
  Wire.begin();           // Join i2c bus
  attachInterrupt(digitalPinToInterrupt(2), Alarm, FALLING);

  lcd.clear();              // Clear the LCD
  lcd.backlight();          // Turn on the Backlight
  lcd.setCursor(7, 3);
  lcd.print(" AUTO ");
}

// Variables declaration
bool alarm1_status = false, alarm2_status = false;
char Time[]     = "  :  :  ",
                  calendar[] = "      /  /20  ",
                               alarm1[]   = "M :   :  ", alarm2[]   = "E :   :  ",
                                   temperature[] = "T:   .   C";
byte  i, second, minute, hour, day, date, month, year,
      alarm1_minute, alarm1_hour, alarm2_minute, alarm2_hour,
      status_reg;

void Alarm() {
  alarming = true;
}

void DS3231_read() {                            // Function to read time & calendar data
  Wire.beginTransmission(0x68);                 // Start I2C protocol with DS3231 address
  Wire.write(0);                                // Send register address
  Wire.endTransmission(false);                  // I2C restart
  Wire.requestFrom(0x68, 7);                    // Request 7 bytes from DS3231 and release I2C bus at end of reading
  second = Wire.read();                         // Read seconds from register 0
  minute = Wire.read();                         // Read minuts from register 1
  hour   = Wire.read();                         // Read hour from register 2
  day    = Wire.read();                         // Read day from register 3
  date   = Wire.read();                         // Read date from register 4
  month  = Wire.read();                         // Read month from register 5
  year   = Wire.read();                         // Read year from register 6
}

void alarms_read_display() {                    // Function to read and display alarm1, alarm2 and temperature data
  byte control_reg, temperature_lsb;
  char temperature_msb;
  Wire.beginTransmission(0x68);                 // Start I2C protocol with DS3231 address
  Wire.write(0x08);                             // Send register address
  Wire.endTransmission(false);                  // I2C restart
  Wire.requestFrom(0x68, 11);                   // Request 11 bytes from DS3231 and release I2C bus at end of reading
  Wire.read();                  // Read alarm1 minutes
  Wire.read();                  // Read alarm1 hours
  Wire.read();                                  // Skip alarm1 day/date register
  Wire.read();                  // Read alarm2 minutes
  Wire.read();                  // Read alarm2 hours
  Wire.read();                                  // Skip alarm2 day/date register
  Wire.read();                    // Read the DS3231 control register
  Wire.read();                    // Read the DS3231 status register
  Wire.read();                                  // Skip aging offset register
  temperature_msb = Wire.read();                // Read temperature MSB
  temperature_lsb = Wire.read();                // Read temperature LSB
}
void calendar_display() {                       // Function to display calendar
  switch (day) {
    case 1:  strcpy(calendar, "Sun   /  /20  "); break;
    case 2:  strcpy(calendar, "Mon   /  /20  "); break;
    case 3:  strcpy(calendar, "Tue   /  /20  "); break;
    case 4:  strcpy(calendar, "Wed   /  /20  "); break;
    case 5:  strcpy(calendar, "Thu   /  /20  "); break;
    case 6:  strcpy(calendar, "Fri   /  /20  "); break;
    case 7:  strcpy(calendar, "Sat   /  /20  "); break;
    default: strcpy(calendar, "Sat   /  /20  ");
  }
  lcd.setCursor(3, 1);
  lcd.print(calendar);                          // Display calendar
}
void DS3231_display() {
  Time[0]     = hour   / 10  + 48;
  calendar_display();                           // Call calendar display function
  lcd.setCursor(0, 0);
  lcd.print(Time);                              // Display time
}
void Blink() {
  byte j = 0;
  while (j < 10 && (digitalRead(button1) || i >= 5) && digitalRead(button2) && (digitalRead(button3) || i < 5)) {
    j++;
    delay(25);
  }
}
byte edit(byte x, byte y, byte parameter) {
  char text[3];
  while (digitalRead(button1) || digitalRead(button3));   // Wait until button B1 is released
  while (true) {
    while (!digitalRead(button2)) {                         // If button B2 is pressed
      parameter++;
      if (((i == 0) || (i == 5)) && parameter > 23)         // If hours > 23 ==> hours = 0
        parameter = 0;
      if (((i == 1) || (i == 6)) && parameter > 59)         // If minutes > 59 ==> minutes = 0
        parameter = 0;
      if (i == 2 && parameter > 31)                         // If date > 31 ==> date = 1
        parameter = 1;
      if (i == 3 && parameter > 12)                         // If month > 12 ==> month = 1
        parameter = 1;
      if (i == 4 && parameter > 99)                         // If year > 99 ==> year = 0
        parameter = 0;
      if (i == 7 && parameter > 1)                          // For alarms ON or OFF (1: alarm ON, 0: alarm OFF)
        parameter = 0;
      lcd.setCursor(x, y);
      if (i == 7) {                                         // For alarms ON & OFF
        if (parameter == 1)  lcd.print("ON ");
        else                lcd.print("OFF");
      }
      else {
        sprintf(text, "%02u", parameter);
        lcd.print(text);
      }
      if (i >= 5) {
        DS3231_read();                          // Read data from DS3231
        DS3231_display();                       // Display DS3231 time and calendar
      }
      delay(200);                               // Wait 200ms
    }
    lcd.setCursor(x, y);
    lcd.print("  ");                            // Print two spaces
    if (i == 7) lcd.print(" ");                 // Print space (for alarms ON & OFF)
    Blink();                                    // Call Blink function
    lcd.setCursor(x, y);
    if (i == 7) {                               // For alarms ON & OFF
      if (parameter == 1)  lcd.print("ON ");
      else                lcd.print("OFF");
    }
    else {
      sprintf(text, "%02u", parameter);
      lcd.print(text);
    }
    Blink();
    if (i >= 5) {
      DS3231_read();
      DS3231_display();
    }
    if ((digitalRead(button1) && i < 5) || (digitalRead(button3) && i >= 5)) {
      i++;                                      // Increment 'i' for the next parameter
      return parameter;                         // Return parameter value and exit
    }
  }
}

void beepBeep() {
  unsigned long currentTime = millis();  // Get the current time

  switch (currentState) {
    case INITIAL_PAUSE:
      if (currentTime - lastEventTime >= longPause) {
        // Start the first short tone after the initial pause
        tone(buzzerPin, shortToneFreq, shortDuration);
        lastEventTime = currentTime;
        currentState = SHORT_TONE;
        toneCount = 1;  // Reset the short tone count
      }
      break;

    case SHORT_TONE:
      if (currentTime - lastEventTime >= shortDuration) {
        noTone(buzzerPin);  // Stop the tone after the short duration
        lastEventTime = currentTime;
        currentState = SHORT_PAUSE;  // Switch to the pause state
      }
      break;

    case SHORT_PAUSE:
      if (currentTime - lastEventTime >= shortPause) {
        if (toneCount < 3) {
          // Start another short tone
          tone(buzzerPin, shortToneFreq, shortDuration);
          lastEventTime = currentTime;
          currentState = SHORT_TONE;
          toneCount++;  // Increment the tone count
        } else {
          // If 3 short tones are done, start the long tone
          tone(buzzerPin, longToneFreq, longDuration);
          lastEventTime = currentTime;
          currentState = LONG_TONE;
        }
      }
      break;

    case LONG_TONE:
      if (currentTime - lastEventTime >= longDuration) {
        noTone(buzzerPin);  // Stop the tone after the long duration
        lastEventTime = currentTime;
        currentState = LONG_PAUSE;  // Start the longer pause
      }
      break;

    case LONG_PAUSE:
      if (currentTime - lastEventTime >= longPause) {
        // Repeat the cycle after the long pause
        currentState = INITIAL_PAUSE;
        lastEventTime = currentTime;
      }
      break;
  }
}

void loop() {
  if (digitalRead(button2) && digitalRead(button4)) {
    if (mood == 1) {
      mood = 0;
      lcd.setCursor(7, 3);
      lcd.print(" AUTO ");
    }
    else {
      mood = 1;
      lcd.setCursor(7, 3);
      lcd.print("MANUAL");
    }
    delay(200);
  }
  if (digitalRead(button1)) {                  // If B1 button is pressed
    i = 0;
    hour   = edit(0, 0, hour);
    minute = edit(3, 0, minute);
    while (!digitalRead(button1));            // Wait until button B1 released
    while (true) {
      while (digitalRead(button2)) {         // If button B2 button is pressed
        day++;                                // Increment day
        if (day > 7) day = 1;
        calendar_display();                   // Call display_calendar function
        lcd.setCursor(3, 1);
        lcd.print(calendar);                  // Display calendar
        delay(200);
      }
      lcd.setCursor(3, 1);
      lcd.print("   ");                       // Print 3 spaces
      Blink();
      lcd.setCursor(3, 1);
      lcd.print(calendar);                    // Print calendar
      Blink();                                // Call Blink function
      if (!digitalRead(button1))              // If button B1 is pressed
        break;
    }
    date = edit(7, 1, date);                  // Edit date
    month = edit(10, 1, month);                // Edit month
    year = edit(15, 1, year);                 // Edit year
    delay(200);
  }

  if (digitalRead(button4)) {
    if (lcdBacklight) {
      lcd.noBacklight();
      lcdBacklight = false;
    } else {
      lcd.backlight();
      lcdBacklight = true;
    }
    delay(200);
  }
  if (mood == 0) {
    if (digitalRead(button3)) {                // If B3 button is pressed
      while (!digitalRead(button3));            // Wait until button B3 released
      i = 5;
      alarm1_hour   = edit(4,  2, alarm1_hour);
      alarm1_minute = edit(7,  2, alarm1_minute);
      i = 5;
      alarm2_hour   = edit(15,  2, alarm2_hour);
      alarm2_minute = edit(18,  2, alarm2_minute);
      delay(200);                                 // Wait 200ms
    }
    if (digitalRead(button2) && alarming == HIGH) {       // When button B2 pressed with alarm (Reset and turn OFF the alarm)
      Serial.println("OFF");
      alarming = LOW;
      alarming1 = LOW;
      alarm1_status = false;
      alarm2_status = false;
      alarming = LOW;
      alarming1 = LOW;
      //    delay(200);
    }
  }
  DS3231_read();                                // Read time and calendar parameters from DS3231 RTC
  alarms_read_display();                        // Read and display alarms parameters
  DS3231_display();                             // Display time & calendar
  if (mood == 0) {
    if (hour == alarm1_hour && minute == alarm1_minute && second < 2 && alarming == false) {
      Serial.println("ON");
      alarm1_status = true;
      alarming = HIGH;
      alarming1 = HIGH;
      myservo.write(180);
      delay(200);
    }
    if (hour == alarm2_hour && minute == alarm2_minute && second < 2 && alarming == false) {
      alarm2_status = true;
      alarming = HIGH;
      alarming1 = HIGH;
      myservo.write(180);
      delay(200);
    }
    if (alarming == HIGH) {
      motor_open_stop();
    }
    else {
      motor_home_stop();
    }
    if (alarming == HIGH) beepBeep();
  }
  else {
    if (digitalRead(button3)) {
      myservo.write(180);
      delay(200);
      while (1) {
        if (digitalRead(button3)) {
          myservo.write(0);
          delay(200);
          break;
        }
        DS3231_read();                                // Read time and calendar parameters from DS3231 RTC
        alarms_read_display();                        // Read and display alarms parameters
        DS3231_display();                             // Display time & calendar
      }
    }
  }
  delay(0);                                    // increasing the delay will distort the alarm tone
}
// End of code

void motor_home_stop() {
  myservo.write(0);
}

void motor_open_stop() {
  myservo.write(180);
  if (hour == alarm1_hour && minute == alarm1_minute && second > 15 && alarming == true) {
    Serial.println("ON");
    alarm1_status = false;
    alarming = false;
    alarming1 = false;
  }
  if (hour == alarm2_hour && minute == alarm2_minute && second > 15 && alarming == true) {
    alarm2_status = false;
    alarming = false;
    alarming1 = false;
  }
}
