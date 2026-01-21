#include "TemperatureSensor.h"


// Helper macro to get the array size.

// Constructor: Initialize the OneWire instance with the provided data pin
TemperatureSensor::TemperatureSensor(uint8_t data_pin) : oneWire(data_pin), one_wire_pin(data_pin) {}

// Method to parse a comma-separated string into a 64-bit address
void TemperatureSensor::parse_address(const char *addressHex, uint8_t *addressBuffer)
{
    char temp[3] = {0}; // Temporary buffer for parsing hex pairs
    for (int i = 0; i < 8; i++)
    {
        strncpy(temp, addressHex + i * 3, 2);          // Copy 2 characters for each byte
        temp[2] = '\0'; // Explicit null termination
        addressBuffer[i] = strtoul(temp, nullptr, 16); // Convert hex pair to a byte
    }
}

// Execute method: Read temperature from the sensor with the specified 64-bit address
void TemperatureSensor::execute(const char *addressHex, char *return_message, size_t message_size)
{

    uint8_t address[8]; // Buffer to store the parsed address
    const size_t DATA_SIZE = 100;
    byte data[DATA_SIZE] = {0};     // 3B command, 32x2B FIFO, 2B CRC + margin
    byte present = 0;
    int16_t raw;

    parse_address(addressHex, address);

    // Verify the CRC
    if (OneWire::crc8(address, 7) != address[7])
    {
        snprintf(return_message, message_size, "ERROR: CRC is not valid.");
        return;
    }

    if (!oneWire.reset())
    {
        snprintf(return_message, message_size, "ERROR: Unable to reset One Wire Bus.");
        return;
    }

    oneWire.select(address); // Select the sensor with the given address
    oneWire.write(0x44, 1);  // Send the Convert T command
    delay (30);

    data[0] = 0x44;
    if (1 + 2 > DATA_SIZE) { // Bounds check
        snprintf(return_message, message_size, "ERROR: Data buffer overflow (first read).");
        return;
    }
    oneWire.read_bytes(&data[1], 2);

    pinMode(one_wire_pin, OUTPUT);       // pin to output (was input after reading)
    digitalWrite(one_wire_pin, HIGH);    // sets strong pullup on DQ line

    delay(30);                       // in case of parasite supply, 17.5ms is maximum conversion time for MAX31888

    digitalWrite(one_wire_pin, LOW);     // sets DQ low
    pinMode(one_wire_pin, INPUT);        // and input direction (jus after reading)


    if (!oneWire.check_crc16(data, 1, &data[1]))
    {
        snprintf(return_message, message_size, "ERROR: CRC Error after write (1).");
        return;
    }
    else
    {
        present = oneWire.reset();
        oneWire.select(address);
        data[0] = 0x33; // Read Register
        data[1] = 0x08; // Starting Adddress -> FIFO Data Register
        data[2] = 0x01; // Length (Bytes -1) -> 2 Bytes
        oneWire.write_bytes(data, 3);

        if (3 + 4 > DATA_SIZE) {
            snprintf(return_message, message_size, "ERROR: Data buffer overflow (second read).");
            return;
        }
        oneWire.read_bytes(&data[3], 4);  // Read 4 bytes: 2 bytes data + 2 bytes CRC16
        if (!oneWire.check_crc16(data, 5, &data[5])) {
            snprintf(return_message, message_size, "ERROR: CRC Error after second read.");
            return;
        }
    }


    if (3 < DATA_SIZE && 4 < DATA_SIZE) {
        int16_t raw = (data[3] << 8) | data[4];
        snprintf(return_message, message_size, "%d", raw);
    }
    else {
        snprintf(return_message, message_size, "ERROR: Data index out of bounds.");
    }

}

// Get addresses method: Scan the 1-Wire bus for all sensor addresses
void TemperatureSensor::get_addresses(char *addresses, size_t message_size)
{

    uint8_t address[8];
    oneWire.reset_search(); // Start scanning from the beginning
    while (oneWire.search(address))
    {
        for (int i = 0; i < 8; i++)
        {
            snprintf(addresses + strlen(addresses), message_size - strlen(addresses), "%02X", address[i]);
            if (i < 7)
            {
                snprintf(addresses + strlen(addresses), message_size - strlen(addresses), " ");
            }
        }
        snprintf(addresses + strlen(addresses), message_size - strlen(addresses), "*");
    }

    if (strlen(addresses) == 0)
    {
        snprintf(addresses, message_size, "ERROR: No sensors found on the bus.");
    }
}



