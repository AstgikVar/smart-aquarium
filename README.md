# Smart Aquarium Monitor & Feeder

## Concept
This is my Smart Aquarium project, built on an Arduino UNO and connected to a Node-RED Dashboard. The system measures water temperature using a DallasTemperature sensor and light levels using a photoresistor (LDR). When feeding via the IR remote—which works through an IR receiver module—the physical push button, or the Dashboard's FEED button, the servo motor rotates and the yellow LED turns on. The red LED serves as a warning light: when the temperature rises above the set threshold or the aquarium's lighting drops below the minimum level set by the potentiometer, the red LED turns on and only turns off once the conditions return to normal. Additionally, the Dashboard allows remote control of the lights and resetting the counters.

## Tier
Implemented Tier 2 requirements:
- Inputs: Temperature sensor (Pin 2), LDR / photoresistor (A0), potentiometer (A1), physical push button (Pin 4), and IR receiver module (Pin 3).
- Outputs: Servo feeder (Pin 10), warning LED, and aquarium light LED.
- Node-RED & Serial: Streams telemetry over Serial (9600 baud), displays live readings, charts, and feeding counters on the Dashboard, and sends control/reset commands back to Arduino.

## Statistics
The Dashboard tracks live metrics and counters:
- TEMP, LIGHT_PCT, and POT_PCT: Water temperature, light level percentage, and potentiometer threshold to help maintain a stable environment for fish.
- BUTTON_FEED, REMOTE_FEED, and OVERALL_FEED: Feeding counts to help prevent overfeeding or missed feedings.

## Setup & Run
1. Wiring: Connect components to the Arduino UNO according to docs/wiring-diagram.png and view setup photos in docs/.
2. Arduino: Open the sketch in arduino/ in the Arduino IDE, select Arduino UNO and the serial port, and upload.
3. Node-RED: Start Node-RED, import the flow from node-red/ (with any required nodes listed there), configure the serial port (9600 baud), and click Deploy.
4. Dashboard: Open http://127.0.0.1:1880/ui in your browser.

## Process & Reflection
Building Smart Aquarium involved wiring the sensors, LEDs, button, potentiometer, IR receiver, and servo, configuring Serial communication between Arduino and Node-RED, building the Dashboard with live charts, gauges, indicators, and counters, recording the demo video, and organizing the repository files and documentation. Matching the serial port, keeping pin definitions consistent across code, diagram, and README, and converting photos to PNG in docs/ were key parts of finishing the project cleanly.