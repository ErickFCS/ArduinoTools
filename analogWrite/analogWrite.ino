/**
 * @file PWM_Serial_Control.ino
 * @brief This program controls the brightness of an LED or the speed of a motor using 
 * Pulse Width Modulation (PWM) based on integer values received via Serial communication.
 * * @details 
 * ### **How to Use:**
 * 1. **Hardware Connection:** * - Connect the positive terminal of an LED (with a resistor) or a logic-level MOSFET to **Digital Pin 11**.
 * - Ensure common ground with the Arduino.
 * 2. **Serial Setup:** * - Open the Serial Monitor.
 * - Set the baud rate to **9600**.
 * 3. **Operation:** * - Enter a value between **0** (0% duty cycle) and **255** (100% duty cycle).
 * - Press Enter to apply the PWM signal to the output pin.
 */

/** * @brief Pin definition for the PWM output.
 */
#define OUT 11

/**
 * @brief Initializes serial communication and configures the output pin mode.
 */
void setup() {
  /** @details Initialize serial communication at 9600 baud. */
  Serial.begin(9600);
  
  /** @details Configures the defined OUT pin as an OUTPUT. */
  pinMode(OUT, OUTPUT);
}

/**
 * @brief Main execution loop that processes incoming serial data to update the PWM duty cycle.
 */
void loop() {
  /** * @brief Monitors the serial buffer for incoming data.
   */
  while (Serial.available()) {
    
    /** * @var int val
     * @brief Stores the integer parsed from the Serial buffer (expected range: 0-255).
     */
    int val = Serial.parseInt();

    /** * @brief Feedback block: Displays the received value in the Serial Monitor.
     */
    Serial.print("Value: ");
    Serial.println(val);

    /** * @brief Updates the PWM duty cycle on the specified output pin.
     * @note On standard Arduino boards, this value should be between 0 and 255.
     */
    analogWrite(OUT, val);

    /** * @brief Buffer cleanup: Reads the terminating character to clear the serial buffer.
     */
    Serial.read();
  }
}
