// Plant monitor RECEIVER (Arduino 2) - Tinkercad version
//
// This board stands in for the MQTT broker. It listens on the wire from the
// sender and prints every message that arrives, with the time it arrived.
// This is the evidence of the data arriving.
//
// The sender's wire also carries its other log lines (like "Reading #3"),
// so the receiver only shows lines that contain a message (they have a { ).
//
// Wiring (Arduino 2):
//   Pin 0 (RX) <- sender pin 1 (TX)
//   GND        <- sender GND

char text[90];
int textLength = 0;

void setup()
{
  Serial.begin(9600);
  Serial.println("Receiver ready - waiting for readings");
}

void loop()
{
  while (Serial.available() > 0)
  {
    char c = Serial.read();

    if (c == '\n')   // end of one line
    {
      text[textLength] = '\0';

      // look for the { where the message starts
      int start = -1;
      for (int i = 0; i < textLength; i++)
      {
        if (text[i] == '{')
        {
          start = i;
          break;
        }
      }

      if (start >= 0)
      {
        Serial.print("[");
        Serial.print(millis() / 1000);
        Serial.print(" s] RECEIVED: ");
        Serial.println(&text[start]);
      }
      textLength = 0;
    }
    else if (c != '\r' && textLength < 89)
    {
      text[textLength] = c;
      textLength++;
    }
  }
}
