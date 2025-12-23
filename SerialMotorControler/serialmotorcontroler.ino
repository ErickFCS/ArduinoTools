/**
 * @file ServoSerialControl.ino
 * @brief This program allows manual control of a servo motor by sending PWM pulse width values 
 * (in microseconds) via the Serial Monitor.
 * * @details 
 * ### **How to Use:**
 * 1. **Hardware Connection:** * - Connect the Servo Signal wire to **Digital Pin 12**.
 * - Connect Servo VCC and GND to the appropriate power supply.
 * 2. **Serial Setup:** * - Open the Arduino Serial Monitor.
 * - Set the baud rate to **9600**.
 * 3. **Operation:** * - Enter a value (typically between **1000** and **2000**) into the input field and press Enter.
 * - The servo will move to the position corresponding to that specific microsecond pulse.
 */

#include <Servo.h>

/** * @brief Pin definition for the start indicator (Reserved for future use).
 */
#define START 13

/** * @brief Pin definition for the end indicator (Reserved for future use).
 */
#define END 14

/** * @brief Servo object instance to manage hardware PWM signals.
 */
Servo myservo;

void setup() {
  /** @details Initialize serial communication at 9600 bits per second. */
  Serial.begin(9600);
  
  /** @details Attaches the defined Servo object to digital pin 12. */
  myservo.attach(12);
}

void loop() {
  /** * @brief Process incoming serial data if available.
   */
  while (Serial.available()) {
    
    /** * @var int microSeconds
     * @brief Stores the integer parsed from the Serial stream representing microseconds.
     */
    int microSeconds = Serial.parseInt();

    /** * @brief Feedback block: Echoes the received value back to the user via Serial.
     */
    Serial.print("You entered: ");
    Serial.println(microSeconds);

    /** * @brief Hardware command: Sets the servo pulse width.
     */
    myservo.writeMicroseconds(microSeconds);

    /** * @brief Buffer cleanup: Consumes the remaining character (like \n) to prevent loop re-triggering.
     */
    Serial.read();
  }
}
