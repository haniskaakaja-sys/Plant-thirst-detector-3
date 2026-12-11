// Plant monitor SENDER (Arduino 1) - Tinkercad version
//
// Tinkercad has no WiFi, so a second Arduino (the receiver) stands in for
// the MQTT broker. The two boards are joined by a wire: this board's TX pin
// (pin 1) carries everything it prints to the receiver's RX pin (pin 0).
//
// How the three requirements are covered:
//   1. Data published   -> sendOldest() sends a message to the receiver
//   2. Reconnect logic  -> checkConnection() retries, waiting longer each time
//   3. Buffered offline -> every reading waits in the buffer until it is sent
//
// No delay() is used, so the board never freezes.
//
// Wiring (Arduino 1):
//   Sensor: VCC -> 5V, GND -> GND, SIG -> A0
//   LED: bent leg -> resistor -> pin 8, straight leg -> GND
//   Button: one leg -> pin 2, opposite leg -> GND
//   Pin 1 (TX) -> receiver pin 0 (RX), GND -> receiver GND

const int sensorPin = A0;
const int ledPin = 8;       // ON = connected, OFF = offline
const int buttonPin = 2;    // press = switch the pretend network off / on

const unsigned long readEvery = 3000;   // take a reading every 3 seconds
const unsigned long sendEvery = 200;    // send one waiting reading every 0.2 seconds
const unsigned long firstWait = 2000;   // first retry after 2 seconds
const unsigned long maxWait = 10000;    // never wait longer than 10 seconds
const int BUFFER_SIZE = 12;                    // the buffer holds 12 readings

// The buffer: readings that are waiting to be sent
int rawValue[BUFFER_SIZE];
unsigned long takenAt[BUFFER_SIZE];
unsigned int readingNumber[BUFFER_SIZE];
int oldest = 0;       // position of the oldest waiting reading
int waiting = 0;      // how many readings are waiting
unsigned int nextNumber = 1;

bool networkOff = false;   // changed by the button (the pretend outage)
bool online = false;       // is the board "connected"?
bool buttonWasUp = true;

unsigned long lastRead = 0;
unsigned long lastSend = 0;
unsigned long lastTry = 0;
unsigned long lastPress = 0;
unsigned long waitTime = firstWait;

// Turns the raw sensor number into 0-100 percent
int toPercent(int raw)
{
  long percent = (long)raw * 100 / 876;   // 876 = highest sensor reading in Tinkercad
  if (percent > 100) percent = 100;
  return (int)percent;
}

// REQUIREMENT 3: every new reading goes into the buffer first
void saveReading()
{
  if (waiting == BUFFER_SIZE)
  {
    // List is full: drop the OLDEST reading so the newest data is kept
    oldest = (oldest + 1) % BUFFER_SIZE;
    waiting--;
    Serial.println(F("Buffer full - oldest reading dropped"));
  }

  int slot = (oldest + waiting) % BUFFER_SIZE;
  rawValue[slot] = analogRead(sensorPin);
  takenAt[slot] = millis();
  readingNumber[slot] = nextNumber;
  waiting++;

  Serial.print(F("Reading #"));
  Serial.print(nextNumber);
  Serial.print(F(": moisture="));
  Serial.print(toPercent(rawValue[slot]));
  Serial.print(F("%"));
  if (!online)
  {
    Serial.print(F("   (offline - "));
    Serial.print(waiting);
    Serial.print(F(" waiting)"));
  }
  Serial.println();

  nextNumber++;
}

// REQUIREMENT 1: publish the oldest waiting reading to the receiver
void sendOldest()
{
  // age_s = how long the reading waited: 0 normally, bigger if it was buffered
  char message[70];
  snprintf(message, sizeof(message),
           "{\"seq\":%u,\"age_s\":%lu,\"raw\":%d,\"moisture\":%d}",
           readingNumber[oldest],
           (millis() - takenAt[oldest]) / 1000,
           rawValue[oldest],
           toPercent(rawValue[oldest]));

  // Serial goes to the Serial Monitor AND out of pin 1 to the receiver
  Serial.print(F("SENT: "));
  Serial.println(message);

  // Only removed from the buffer AFTER it was sent
  oldest = (oldest + 1) % BUFFER_SIZE;
  waiting--;
}

// REQUIREMENT 2: notice a lost connection and keep trying to get it back
void checkConnection()
{
  if (online && networkOff)
  {
    online = false;
    waitTime = firstWait;
    lastTry = millis();
    Serial.println(F("*** Connection lost ***"));
  }

  if (!online && millis() - lastTry >= waitTime)
  {
    lastTry = millis();
    Serial.print(F("Trying to reconnect... "));

    if (!networkOff)
    {
      online = true;
      waitTime = firstWait;
      Serial.println(F("connected!"));
    }
    else
    {
      waitTime = (waitTime * 2 > maxWait) ? maxWait : waitTime * 2;   // wait longer next time
      Serial.print(F("failed. Next try in "));
      Serial.print(waitTime / 1000);
      Serial.println(F(" s"));
    }
  }
}

// The button pretends the network is switched off or on
void checkButton()
{
  bool isUp = (digitalRead(buttonPin) == HIGH);

  if (!isUp && buttonWasUp && millis() - lastPress > 200)   // just pressed
  {
    lastPress = millis();
    networkOff = !networkOff;

    if (networkOff)
    {
      Serial.println(F("*** BUTTON: network switched OFF ***"));
    }
    else
    {
      Serial.println(F("*** BUTTON: network switched back ON ***"));
    }
  }
  buttonWasUp = isUp;
}

void setup()
{
  Serial.begin(9600);
  pinMode(ledPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  lastTry = millis() - firstWait;   // connect straight away at start-up
  Serial.println(F("Plant monitor sender starting"));
}

void loop()
{
  checkButton();
  checkConnection();

  if (millis() - lastRead >= readEvery)
  {
    lastRead += readEvery;
    saveReading();
  }

  // Send waiting readings one at a time, oldest first, with a short pause
  // between them so the receiver can keep up
  if (online && waiting > 0 && millis() - lastSend >= sendEvery)
  {
    lastSend = millis();
    sendOldest();
  }

  digitalWrite(ledPin, online ? HIGH : LOW);   // link light
}
