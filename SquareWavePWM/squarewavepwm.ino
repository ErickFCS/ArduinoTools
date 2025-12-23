/**
 * @file ManualPWM.ino
 * @brief This program generates a manual Pulse Width Modulation (PWM) signal on a digital pin.
 * It allows the user to dynamically change the frequency (Hz) and duty cycle (%) via Serial.
 * * @details 
 * ### **How to Use:**
 * 1. **Hardware Connection:** * - Connect the component (e.g., an oscilloscope or LED) to **Digital Pin 12**.
 * 2. **Serial Setup:** * - Open the Serial Monitor and set the baud rate to **9600**.
 * 3. **Operation:** * - Send two integer values separated by a space or newline: **[Frequency] [Duty Cycle]**.
 * - Example: Sending `100 25` will set the signal to 100Hz with a 25% duty cycle.
 * - The frequency determines the total period, and the duty cycle determines the "ON" time.
 */

/** * @brief Pin defined for the pulse output.
 */
#define OUT 12

/** * @brief Default frequency in Hertz.
 */
#define HZ 50

/** * @brief Default duty cycle percentage (0-100).
 */
#define DUTY 50

/** * @var unsigned long int thigh
 * @brief Calculated time in microseconds that the signal remains in HIGH state.
 */
unsigned long int thigh = (1000000 / HZ) * DUTY / 100;

/** * @var unsigned long int tlow
 * @brief Calculated time in microseconds that the signal remains in LOW state.
 */
unsigned long int tlow = (1000000 / HZ) - thigh;

/** * @brief Buffer array for potential string manipulation (currently reserved).
 */
char arr[50];

/**
 * @brief Configures the serial interface and defines the output pin hardware state.
 */
void setup() {
  Serial.begin(9600);
  pinMode(12, OUTPUT);
}

/**
 * @brief Main loop responsible for signal generation and processing user input for frequency/duty changes.
 */
void loop() {
  
  /** * @brief Serial input block: Updates pulse timing based on user-provided Frequency and Duty Cycle.
   */
  while (Serial.available()) {
    int hz = Serial.parseInt();
    int duty = Serial.parseInt();

    /** @details Logs the updated parameters to the Serial Monitor. */
    Serial.print("HZ: ");
    Serial.println(hz);
    Serial.print("DUTY: ");
    Serial.println(duty);
    
    /** @details Clears the buffer to ensure clean parsing on the next iteration. */
    Serial.read();

    /** @details Recalculates microsecond intervals for the bit-banging PWM logic. */
    thigh = (1000000 / hz) * duty / 100;
    tlow = (1000000 / hz) - thigh;
  }

  /** * @brief Signal Generation block (Bit-banging):
   * Manually toggles the pin state using calculated microsecond delays.
   */
  digitalWrite(OUT, HIGH);
  delayMicroseconds(thigh);
  digitalWrite(OUT, LOW);
  delayMicroseconds(tlow);
}
