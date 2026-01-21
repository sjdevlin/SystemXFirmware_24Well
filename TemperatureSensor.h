#ifndef TEMPERATURESENSOR_H
#define TEMPERATURESENSOR_H

#include <OneWire.h>

class TemperatureSensor {
public:
    // Constructor
    explicit TemperatureSensor(uint8_t data_pin);

    // Execute method: Reads temperature from a sensor at the given 64-bit address
    void execute(const char* addressHex, char* return_message, size_t message_size);

    // Get all addresses on the 1-Wire network
    void get_addresses(char* return_message, size_t message_size);

private:
    // Helper function to parse a string into a 64-bit address
    void parse_address(const char* addressHex, uint8_t* addressBuffer);
    uint8_t one_wire_pin;     // Store the data pin
    OneWire oneWire; // OneWire instance
};

#endif // TEMPERATURESENSOR_H