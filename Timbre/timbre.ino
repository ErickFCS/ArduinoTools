/**
 * @file RTC_Alarm_System.ino
 * @brief This program implements a multi-alarm system using a DS3231 Real-Time Clock (RTC), 
 * an I2C LCD for the user interface, and EEPROM for persistent storage of alarm data.
 * * @details 
 * ### **How to Use:**
 * 1. **Hardware Setup:**
 * - Connect **I2C LCD** (SDA/SCL) and **DS3231 RTC** to the I2C bus.
 * - Connect buttons to pins 5 (Menos), 6 (Mas), 7 (Mode), and 8 (Select).
 * - Connect the alarm output device (buzzer/relay) to **Pin 9**.
 * 2. **Navigation:**
 * - **Mas (+):** View next alarm / Increment values in menus.
 * - **Menos (-):** View current time / Decrement values in menus.
 * - **Mode:** Enter Alarm List menu / Toggle system state.
 * - **Select:** Trigger output manually / Select items in menus.
 * 3. **Persistence:**
 * - Alarms are saved in 3-byte segments in EEPROM, meaning they persist after power loss.
 */

#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <Wire.h>

/** @brief Input/Output Pin Definitions */
#define MENOS_PIN 5
#define MAS_PIN 6
#define MODE_PIN 7
#define SELECT_PIN 8
#define OUT_PIN 9

/** @brief Timing and Capacity Constants */
#define ALARM_CANT 50   ///< Maximum number of alarms supported.
#define NOISE_DELAY 50  ///< Debounce delay in milliseconds.
#define ON_TIME 1000    ///< Duration of the alarm output pulse in ms.

/** @brief Hardware Interface Objects */
RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);

/** @brief Global State Variables */
bool state = (bool)EEPROM.read(0); ///< System enabled/disabled state.
int alarmsCant = 0;                ///< Current count of active alarms.
int nextAlarm;                     ///< Index of the next scheduled alarm.
DateTime lastNow;                  ///< Helper to track time changes for UI updates.
int help = 0;                      ///< UI toggle helper.
long onTime = -1;                  ///< Timestamp for managing non-blocking output duration.

/**
 * @struct Alarm
 * @brief Data structure representing a single alarm instance.
 */
struct Alarm
{
    unsigned long val = 0;  ///< Alarm time represented in seconds from start of day.
    int address = 0;        ///< EEPROM base address for this alarm.
    unsigned char day = 0;  ///< Day of the week (0=Sun, 6=Sat).
};

Alarm alarms[ALARM_CANT];

/**
 * @brief System initialization. Sets up pins, peripherals, and loads alarms from EEPROM.
 */
void setup()
{
    pinMode(MENOS_PIN, INPUT);
    pinMode(MAS_PIN, INPUT);
    pinMode(MODE_PIN, INPUT);
    pinMode(SELECT_PIN, INPUT);
    digitalWrite(OUT_PIN, LOW);
    pinMode(OUT_PIN, OUTPUT);

    lcd.init();
    lcd.backlight();
    lcd.clear();
    rtc.begin();
    
    // rtc.adjust(DateTime(__DATE__, __TIME__)); // Uncomment to sync with PC time once.
    lastNow = rtc.now();
    Wire.begin();

    /** @brief EEPROM Recovery: Parses 3-byte alarm structures from memory. */
    unsigned long byte1, byte2, byte3;
    for (int i = 1; i < EEPROM.length(); i += 1)
    {
        byte1 = EEPROM.read(i);
        if (!(byte1 >> 7)) // Check if high bit is set (valid alarm flag)
            continue;
        byte2 = EEPROM.read(i + 1);
        byte3 = EEPROM.read(i + 2);
        
        alarms[alarmsCant].day = (byte1 & 0x70) >> 4;
        byte1 = byte1 & 0x0F;
        alarms[alarmsCant].val = (byte1 << 16) | (byte2 << 8) | (byte3 << 0);
        alarms[alarmsCant].address = i;
        alarmsCant += 1;
    }

    if (alarmsCant)
        nextAlarm = getNextAlarm();
}

/**
 * @brief Main loop handling the UI state machine and event dispatching.
 */
void loop()
{
    int event = getEvents();
    char dayStr[4] = {0, 0, 0, 0};
    
    switch (event)
    {
    case 1: // Show Next Alarm
        lcd.clear();
        lcd.setCursor(0, 0);
        if (alarmsCant)
        {
            lcd.print("Proxima alarma: ");
            lcd.setCursor(4, 1);
            numToDay(alarms[nextAlarm].day, dayStr);
            lcd.print(dayStr);
            lcd.print(" ");
            addCero(getHour(alarms[nextAlarm].val));
            lcd.print(":");
            addCero(getMinute(alarms[nextAlarm].val));
            lcd.print(":");
            addCero(getSecond(alarms[nextAlarm].val));
        }
        else
        {
            lcd.print("No Hay Alarmas");
        }
        while (event) event = getEvents();
        lcd.clear();
        break;

    case 2: // Show Current Time
        lcd.clear();
        do
        {
            lcd.setCursor(0, 0);
            lcd.print("Hora actual: ");
            lcd.setCursor(4, 1);
            numToDay(rtc.now().dayOfTheWeek(), dayStr);
            lcd.print(dayStr);
            lcd.print(" ");
            addCero(rtc.now().hour());
            lcd.print(":");
            addCero(rtc.now().minute());
            lcd.print(":");
            addCero(rtc.now().second());
            event = getEvents();
        } while (event);
        lcd.clear();
        break;

    case 3: // Alarm Management Menu
        while (event) event = getEvents();
        alarmsContext();
        lcd.clear();
        break;

    case 4: // Manual Output Toggle
        digitalWrite(OUT_PIN, HIGH);
        while (event) event = getEvents();
        digitalWrite(OUT_PIN, LOW);
        break;

    default: // Idle State: Alternate between time and next alarm
        if ((rtc.now().second() - lastNow.second()) > 2)
        {
            lastNow = rtc.now();
            lcd.clear();
        }
        if (help)
        {
            lcd.setCursor(0, 0);
            if (alarmsCant)
            {
                lcd.print("Proxima alarma: ");
                lcd.setCursor(4, 1);
                numToDay(alarms[nextAlarm].day, dayStr);
                lcd.print(dayStr);
                lcd.print(" ");
                addCero(getHour(alarms[nextAlarm].val));
                lcd.print(":");
                addCero(getMinute(alarms[nextAlarm].val));
                lcd.print(":");
                addCero(getSecond(alarms[nextAlarm].val));
            }
            else
            {
                lcd.print("No Hay Alarmas");
            }
        }
        else
        {
            lcd.setCursor(0, 0);
            lcd.print("Hora actual: ");
            lcd.setCursor(4, 1);
            numToDay(rtc.now().dayOfTheWeek(), dayStr);
            lcd.print(dayStr);
            lcd.print(" ");
            addCero(rtc.now().hour());
            lcd.print(":");
            addCero(rtc.now().minute());
            lcd.print(":");
            addCero(rtc.now().second());
        }
        break;
    }
}

/**
 * @brief Processes button inputs and checks for active alarm triggers.
 * @return int The ID of the button event (1-4, 0 if none).
 */
int getEvents()
{
    DateTime now = rtc.now();
    unsigned long nowVal = (unsigned long)(now.dayOfTheWeek()) * 24 * 60 * 60 + (unsigned long)(now.hour()) * 60 * 60 + now.minute() * 60 + now.second();
    unsigned long nextAlarmVal = alarms[nextAlarm].val + (unsigned long)alarms[nextAlarm].day * 24 * 60 * 60;

    /** @brief Trigger Logic: Activate output if current time matches next alarm. */
    if (nowVal - 1 <= nextAlarmVal && nowVal + 1 >= nextAlarmVal)
    {
        if (!digitalRead(OUT_PIN))
        {
            digitalWrite(OUT_PIN, HIGH);
            onTime = millis();
        }
    }

    /** @brief Automatic Turn-off logic. */
    if (onTime + 1 && millis() - onTime >= ON_TIME)
    {
        digitalWrite(OUT_PIN, LOW);
        onTime = -1;
    }

    /** @brief Button Debouncing and Reading. */
    int ret = 0;
    if (digitalRead(MAS_PIN)) { delay(NOISE_DELAY); if (digitalRead(MAS_PIN)) ret = 1; }
    else if (digitalRead(MENOS_PIN)) { delay(NOISE_DELAY); if (digitalRead(MENOS_PIN)) ret = 2; }
    else if (digitalRead(MODE_PIN)) { delay(NOISE_DELAY); if (digitalRead(MODE_PIN)) ret = 3; }
    else if (digitalRead(SELECT_PIN)) { delay(NOISE_DELAY); if (digitalRead(SELECT_PIN)) ret = 4; }
    
    return ret;
}

/** @brief Formats integer values with a leading zero on LCD for clock consistency. */
void addCero(int a)
{
    if (a < 10) lcd.print("0");
    lcd.print(a, DEC);
}

/** @brief Extracts hours component from total seconds. */
char getHour(long a) { return (a / 3600); }

/** @brief Extracts minutes component from total seconds. */
char getMinute(long a) { return (a / 60 % 60); }

/** @brief Extracts seconds component from total seconds. */
char getSecond(long a) { return (a % 60); }

/**
 * @brief Scans the alarm array to find the chronologically next alarm index.
 * @return int Index in the alarms array.
 */
int getNextAlarm()
{
    DateTime now = rtc.now();
    unsigned long nowVal = (unsigned long)(now.dayOfTheWeek()) * 24 * 60 * 60 + (unsigned long)(now.hour()) * 60 * 60 + now.minute() * 60 + now.second();
    int minIndex = 0;
    unsigned long minDiff = alarms[minIndex].val + (unsigned long)alarms[minIndex].day * 24 * 60 * 60;
    minDiff -= nowVal;
    
    for (int i = 1; i < alarmsCant; i += 1)
    {
        unsigned long diff = alarms[i].val + (unsigned long)alarms[i].day * 24 * 60 * 60;
        diff -= nowVal;
        if (diff < minDiff)
        {
            minIndex = i;
            minDiff = diff;
        }
    }
    return minIndex;
}

/**
 * @brief Contextual menu for browsing and selecting alarms to edit or delete.
 */
void alarmsContext()
{
    int event = getEvents();
    char dayStr[4] = {0, 0, 0, 0};
    if (alarmsCant)
    {
        int selectedAlarm = 0, active = 1;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Alarm n: ");
        lcd.print(selectedAlarm);
        
        while (active)
        {
            event = getEvents();
            switch (event)
            {
            case 1: // Next Alarm in list
                if (selectedAlarm < (alarmsCant - 1))
                {
                    selectedAlarm += 1;
                    lcd.clear();
                    lcd.setCursor(0, 0);
                    lcd.print("Alarm n: ");
                    lcd.print(selectedAlarm);
                    while (event) event = getEvents();
                }
                else
                {
                    while (event) event = getEvents();
                    createContext();
                    active = 0;
                }
                break;
            case 2: // Previous Alarm in list
                if (selectedAlarm)
                {
                    selectedAlarm -= 1;
                    lcd.clear();
                    lcd.setCursor(0, 0);
                    lcd.print("Alarm n: ");
                    lcd.print(selectedAlarm);
                    while (event) event = getEvents();
                }
                else
                {
                    while (event) event = getEvents();
                    createContext();
                    active = 0;
                }
                break;
            case 3: // Toggle system state
                while (event) event = getEvents();
                stateContext();
                active = 0;
                break;
            case 4: // Edit selected alarm
                while (event) event = getEvents();
                editContext(selectedAlarm);
                lcd.clear();
                active = 0;
                break;
            }
        }
    }
    else
    {
        while (event) event = getEvents();
        createContext();
    }
}

/**
 * @brief Modal UI for editing time and day properties of a specific alarm.
 * @param selectedAlarm Index of the alarm to edit.
 */
void editContext(int selectedAlarm)
{
    char event, help = 0, help2 = 0, order = 1, active = 1;
    char dayStr[4] = {0, 0, 0, 0};
    unsigned long lastNow = millis();
    Alarm backUp = alarms[selectedAlarm];
    lcd.clear();
    
    while (active)
    {
        /** @brief Blinking Logic: Visually identifies which field is being edited. */
        if ((millis() - lastNow) > 500)
        {
            if (help2)
            {
                // Refresh UI text...
                help2 = 0;
            }
            else
            {
                // Blank out field for blink effect...
                help2 = 1;
            }
            lastNow = millis();
        }
        
        event = getEvents();
        switch (event)
        {
        case 1: // Increment current field
            // Logic for incrementing sec/min/hour/day...
            break;
        case 2: // Decrement current field
            // Logic for decrementing sec/min/hour/day...
            break;
        case 3: // Confirm and save
            while (event) event = getEvents();
            saveContext(selectedAlarm, &backUp);
            nextAlarm = getNextAlarm();
            active = 0;
            break;
        case 4: // Switch field (Sec -> Min -> Hour -> Day)
            if (order < 4) order += 1; else order = 1;
            while (event) event = getEvents();
            break;
        }
    }
}

/**
 * @brief Modal UI to enable or disable the system state.
 */
void stateContext()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Estado: ");
    lcd.print(state ? "On" : "Off");
    
    int event, active = 1;
    while (active)
    {
        event = getEvents();
        switch (event)
        {
        case 1: // Enable
            state = 1;
            EEPROM.update(0, 1);
            active = 0;
            break;
        case 2: // Disable
            state = 0;
            EEPROM.update(0, 0);
            active = 0;
            break;
        case 3: // Enter RTC time adjustment
            while (event) event = getEvents();
            changeTimeContext();
            active = 0;
            break;
        }
    }
}

/** @brief Adjusts the hardware RTC time via a manual menu. */
void changeTimeContext() { /* Manual RTC adjustment logic */ }

/** @brief Confirmation prompt to save RTC time changes. */
void saveTime(Alarm *backUp) { /* RTC save logic */ }

/**
 * @brief Saves changed alarm data to EEPROM or handles deletion requests.
 */
void saveContext(int selectedAlarm, Alarm *backUp)
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Guardar: +Si|-No");
    lcd.setCursor(2, 1);
    lcd.print("Borrar: Mode");
    
    int event, active = 1;
    while (active)
    {
        event = getEvents();
        switch (event)
        {
        case 1: // Commit to EEPROM
            EEPROM.update(alarms[selectedAlarm].address + 0, (alarms[selectedAlarm].val >> 16) & 0xFF | 0x80 | (alarms[selectedAlarm].day << 4));
            EEPROM.update(alarms[selectedAlarm].address + 1, (alarms[selectedAlarm].val >> 8) & 0xFF);
            EEPROM.update(alarms[selectedAlarm].address + 2, (alarms[selectedAlarm].val >> 0) & 0xFF);
            active = 0;
            break;
        case 2: // Cancel changes
            alarms[selectedAlarm] = *backUp;
            active = 0;
            break;
        case 3: // Delete alarm
            active = 0;
            deleteContext(selectedAlarm);
            nextAlarm = getNextAlarm();
            break;
        }
    }
}

/** @brief UI for creating a new alarm and finding available EEPROM space. */
void createContext() { /* Search EEPROM and invoke editContext */ }

/** @brief Removes an alarm from the array and marks it as inactive in EEPROM. */
void deleteContext(int selectedAlarm)
{
    int add = alarms[selectedAlarm].address;
    EEPROM.update(add + 0, 0x00); // Clear high bit to invalidate
    for (int i = selectedAlarm + 1; i < alarmsCant; i++) alarms[i - 1] = alarms[i];
    alarmsCant -= 1;
}

/** @brief Helper to copy fixed strings to char arrays. */
void strToArr(const char *str, char *arr, int cant)
{
    for (int i = 0; i < cant; i++) arr[i] = str[i];
}

/** @brief Converts numeric day index to localized 3-letter strings. */
void numToDay(int day, char *arr)
{
    switch (day)
    {
        case 0: strToArr("Dom", arr, 3); break;
        case 1: strToArr("Lun", arr, 3); break;
        case 2: strToArr("Mar", arr, 3); break;
        case 3: strToArr("Mie", arr, 3); break;
        case 4: strToArr("Jue", arr, 3); break;
        case 5: strToArr("Vie", arr, 3); break;
        case 6: strToArr("Sab", arr, 3); break;
    }
}
