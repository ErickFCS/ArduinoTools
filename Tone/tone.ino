/**
 * @file ToneSerialGenerator.ino
 * @brief This program generates audible tones on a buzzer or speaker using the `tone()` function. 
 * It receives frequency and duration parameters via the Serial interface.
 * * @details 
 * ### **How to Use:**
 * 1. **Hardware Connection:**
 * - Connect the positive terminal of a **Piezo Buzzer** or small speaker to **Digital Pin 12**.
 * - Connect the negative terminal to **GND**.
 * 2. **Serial Setup:**
 * - Open the Serial Monitor.
 * - Set the baud rate to **9600**.
 * 3. **Operation:**
 * - Enter two integer values separated by a space: **[Frequency in Hz] [Duration in ms]**.
 * - Example: `440 500` will play an A4 note for half a second.
 */

/** * @brief Output pin connected to the buzzer or speaker.
 */
#define OUT 12

/**
 * @brief Configures the serial baud rate and the buzzer pin mode.
 */
void setup() {
  /** @details Initialize serial communication at 9600 baud. */
  Serial.begin(9600);
  
  /** @details Set digital pin 12 as an output for the tone signal. */
  pinMode(OUT, OUTPUT);
}

/**
 * @brief Main execution loop that listens for paired integer inputs to trigger audio output.
 */
void loop() {
  /** * @brief Check if there is data pending in the serial buffer.
   */
  while (Serial.available()) {
    
    /** * @var int _tone
     * @brief Stores the frequency of the tone in Hertz (Hz).
     */
    int _tone = Serial.parseInt();
    Serial.print("Tone: ");
    Serial.println(_tone);

    /** * @var int _duration
     * @brief Stores the duration the tone will play in milliseconds (ms).
     */
    int _duration = Serial.parseInt();
    Serial.print("Duration: ");
    Serial.println(_duration);

    /** * @brief Buffer cleanup: Consumes the terminating character (e.g., newline).
     */
    Serial.read();

    /** * @brief Hardware Command: Generates a square wave of the specified frequency 
     * on the OUT pin for the specified duration.
     */
    tone(OUT, _tone, _duration);
  }
}
