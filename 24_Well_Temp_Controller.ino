// Arduino Code for 36 and 24 Well Annealers
// Number of wells is hard coded - this will be changed eventually
#include <WiFi.h>    // Include if using WiFi functions
#include "esp_bt.h"  // Include for btStop()
#include <Arduino.h>
#include <ctype.h>
#include <string.h>
#include "HeatControl.h"
#include "TemperatureSensor.h"
#include <Preferences.h>

//global constants
const int ONE_WIRE_BUS = D3;
const int BUFFER_SIZE = 32;

const char END_MARKER = '\n';
const char GET_TEMPERATURE = 'T';
const char SET_HEAT = 'H';
const char ZERO_ALL = 'A';
const char GET_SENSOR_ADDRESSES = 'C';
const char GET_NUM_WELLS = 'W';
const char GET_SERIAL_NUMBER = 'N';
const char SET_SERIAL_NUMBER = 'S';

// Use a global variable for buffer since it is augmented during loop()
char message_buffer[BUFFER_SIZE];
int buffer_index = 0;
unsigned long time_now;

// Preferences object is for non voltaile storage
Preferences flashMemory;
HeatControl heatControl;
TemperatureSensor temperatureSensor(ONE_WIRE_BUS);

void setup() {
  // Initialize WS2811 array & temperature sensors
  // setCpuFrequencyMhz(80);
  WiFi.mode(WIFI_OFF);
  btStop();
  Serial.begin(115200);
  flashMemory.begin("annealer", false);
  time_now = millis();
}

void loop() {

  if ((millis() - time_now) > 120000) {
    char return_message[256] = {0};
    heatControl.zero_all(return_message, sizeof(return_message));
  }

  while (Serial.available() > 0) {
    char received_char = Serial.read();  // Read the next byte
    if (received_char == END_MARKER) {
      message_buffer[buffer_index] = '\0';  // Null-terminate the string
      processMessage();                     // Parse and handle the message
      buffer_index = 0;                     // Reset buffer index for the next message
    } else {
      // Add character to buffer if space allows
      if (buffer_index < BUFFER_SIZE - 1) {
        message_buffer[buffer_index] = received_char;
        buffer_index++;
      } else {
        Serial.println("ERROR: Message too long: ");
        buffer_index = 0;  // Reset buffer index
      }
    }
  }
}

void processMessage() {

  char command = message_buffer[0];    // First character determines the type
  char return_message[2048] = {0};
  time_now = millis();

  switch (command) {
    case GET_TEMPERATURE:
      {
        char* payload = message_buffer + 2;  // ignores first comma
        if (isValidHexAddress(payload)) {
          temperatureSensor.execute(payload, return_message, sizeof(return_message));
          Serial.println(return_message);
        }
        else
        {
          Serial.print("Invalid Sensor Address");
        }
      }
      break;


    case SET_HEAT:
      {  // Parse two comma-separated integers
        char* payload = message_buffer + 2;  // ignores first comma
        heatControl.execute(payload, return_message, sizeof(return_message));
        Serial.println(return_message);
        break;
      }

    case ZERO_ALL:
      {  // Parse two comma-separated integers
        heatControl.zero_all(return_message, sizeof(return_message));
        Serial.println(return_message);
        break;
      }


    case GET_NUM_WELLS:
      {  // Return constant
        Serial.println(NUM_WELLS);
        break;
      }

    case GET_SENSOR_ADDRESSES:
      {  // Parse and send a series of uint64_t values
        temperatureSensor.get_addresses(return_message, sizeof(return_message));
        Serial.println(return_message);
        break;
      }

    case GET_SERIAL_NUMBER:
      {
        int serial_number = flashMemory.getInt("serial", -1);  // Provide 0 as the default if key doesn't exist
        sprintf(return_message, "%d", serial_number);
        Serial.println(return_message);
        break;
      }

    case SET_SERIAL_NUMBER:
      {
        char* payload = message_buffer + 2;  // ignores first comma
        int serial_number = atoi(payload);
        flashMemory.putInt("serial", serial_number);  // Save the integer with the key "serial"
        sprintf(return_message, "%d", flashMemory.getInt("serial", -1));
        Serial.println(return_message);
        break;
      }

    default:
      Serial.print("ERROR: Unknown Command: ");
      Serial.println(command);
  }
}

// Returns true if 'address' is in the format "XX XX XX XX XX XX XX XX"
bool isValidHexAddress(const char *address) {
    // The expected format has exactly 23 characters:
    // 16 hex digits + 7 spaces = 23 characters.
    if (strlen(address) != 23) {
        return false;
    }
    
    // Loop over each character in the string
    for (int i = 0; i < 23; i++) {
        // Every third character (positions 2, 5, 8, ..., 20 using 0-indexing)
        // should be a space.
        if ((i + 1) % 3 == 0) {
            if (address[i] != ' ') {
                return false;
            }
        } else {
            // For all other positions, the character must be a valid hex digit.
            if (!isxdigit(address[i])) {
                return false;
            }
        }
    }
    return true;
}

