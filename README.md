# Plant Monitor Online 🌱 (Tinkercad)

This project sends a plant's moisture readings to another device, and it
keeps working when the connection drops out.

If the connection is lost, the board doesn't throw readings away. It keeps
them in a waiting list, keeps trying to reconnect, and sends everything
once the connection is back.

## An honest note about the "network"
Tinkercad can't do WiFi or MQTT. So I built the same idea with **two
Arduino boards**:

- **Sender board:** reads the soil sensor and sends the readings.
- **Receiver board:** stands in for the MQTT broker. It receives the
  readings and prints them, which is my proof that the data arrived.

The wire between the two boards is my stand-in for the network. The code
on the sender uses the same logic a real WiFi/MQTT device would use:
a buffer, a reconnect timer that waits longer after each failure, and
sending in order. A button on the sender pretends the network has been
switched off, so I can test the offline case.

## What it does
1. Every 3 seconds, the sender takes a moisture reading.
2. Every reading goes into a small waiting list (the buffer) first.
3. If the connection is up, readings are sent from the list, oldest first.
   A reading is removed from the list only **after** it was sent.
4. If the connection is down, readings wait in the list. The LED turns off.
5. The sender tries to reconnect by itself. It waits 2 seconds, then 4,
   then 8, then 10, and keeps trying every 10 seconds after that.
6. When it reconnects, the LED turns on and the waiting readings are sent
   in order.

## What I used
- 2 x Arduino Uno
- Soil moisture sensor
- LED and a 1 kΩ resistor (shows if the connection is up)
- Push button (pretends the network is off or on)
- Jumper wires

## How it's connected
![Wiring diagram](wiring-diagram.png)

**Sender board (Uno 1)**
- Sensor power pin → 5V
- Sensor ground pin → GND
- Sensor signal pin → A0
- LED bent leg → resistor → pin 8
- LED straight leg → GND
- Button, one leg → pin 2
- Button, leg on the opposite side → GND
- Pin 1 (TX) → receiver board pin 0 (RX) (the "network" wire)
- GND → receiver board GND

**Receiver board (Uno 2)**
- Pin 0 (RX) ← sender board pin 1 (TX)
- GND ← sender board GND

## What gets sent
Each reading is sent as a small message like this:

```
{"seq":7,"age_s":0,"raw":512,"moisture":58}
```

- `seq` is the reading number (1, 2, 3...). If a number is missing, a
  reading was lost.
- `age_s` is how long the reading waited before it was sent. It's 0 when
  the connection is fine, and bigger for readings that were buffered.
- `raw` is the raw sensor number, and `moisture` is that as a percentage.

## How to test it
1. Start the simulation and open the Serial Monitor for each board.
2. Wait for a few readings. The sender prints `SENT` and the receiver
   prints `RECEIVED`. The LED is on.
3. Click the **button**. The sender prints that the connection was lost,
   and the LED turns off.
4. Wait for 3 or 4 readings. They say `offline - N waiting in buffer`, and
   the receiver gets nothing.
5. Click the button again. After the next retry (up to 10 seconds) the
   sender prints `connected!`, the LED turns on, and all the waiting
   readings are sent in order. The receiver shows them arriving, and
   their `age_s` is bigger than 0.

## Evidence that the data arrived
- `evidence/receiver-log.png`: the receiver's Serial Monitor, showing
  readings arriving, a gap while offline, then the buffered readings
  arriving together.
- `evidence/sender-log.png`: the sender's Serial Monitor, showing the
  connection lost, the readings being buffered, the retries, and the
  reconnect.

![Receiver log](evidence/receiver-log.png)
![Sender log](evidence/sender-log.png)

## Choices I made
- **Every reading goes through the buffer.** There's one path for the
  data, online or offline, so there's less that can go wrong.
- **Remove only after sending.** A reading leaves the list only once it
  has been sent.
- **Waiting longer between retries.** 2, 4, 8, then 10 seconds. This
  avoids hammering the network while it's down, but still reconnects
  quickly. I stopped at 10 seconds so the test doesn't take too long.
- **One reading at a time.** When the connection comes back, the waiting
  readings are sent one every 0.2 seconds, not all at once. The receiver
  is slow at printing, so a sudden burst could overload it.
- **No `delay()`.** The timing uses `millis()`, like in my last project,
  so the board keeps working while it waits to reconnect.
- **Buffer of 12 readings.** The Uno has very little memory. If the list
  is full, the **oldest** reading is thrown away, because the newest data
  matters most for a plant. The board prints a message when this happens.
- **A button to test offline mode.** It's the easy way to cut the
  "network" and bring it back during the simulation.
- **LED as a connection light.** On means connected, off means offline.

## Things to know
- The boards are joined using the normal serial pins (TX and RX). The
  wire carries everything the sender prints, so the receiver only shows
  the lines that contain a message and ignores the rest. On a real Uno,
  pins 0 and 1 are shared with the USB cable, so the wire would need to
  be unplugged while uploading code.
- This is a simulation of the network, not real WiFi or MQTT. The same
  buffer and reconnect logic would work with a WiFi board and an MQTT
  library, with the sending and connecting parts swapped.
- The receiver doesn't reply to confirm it got a message. The sender
  counts a message as sent once it has gone onto the wire.
- The buffer is kept in memory, so if the board restarts, waiting
  readings are lost.
- There's no real clock, so times are "seconds since the board started".

## How to run it
1. Open the circuit in Tinkercad (or build it from the wiring above).
2. Put `plant_sender.ino` on the first Arduino and `plant_receiver.ino`
   on the second one.
3. Press Start Simulation and open the Serial Monitor for each board.
4. Follow "How to test it" above.
