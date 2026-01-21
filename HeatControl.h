#ifndef HEATCONTROL_H
#define HEATCONTROL_H

#include <Adafruit_NeoPixel.h>

// ----- Hardware config for 24-well WS2814 board -----

// Logical wells
constexpr int NUM_WELLS = 24;

// Each WS2814 chip has 4 heater channels (W, R, G, B)
constexpr int WELLS_PER_CHIP = 4;
constexpr int NUM_CHIPS      = NUM_WELLS / WELLS_PER_CHIP;

// Data pin driving the WS2814 chain (change to whatever you use)
#define NEOPIXEL_PIN  D1      // e.g. GPIO5 on ESP32

// WS2814 is RGBW at 800 kHz. GRBW order is typical for RGBW strips.
#define NEOPIXEL_TYPE (NEO_RGBW + NEO_KHZ800)

class HeatControl {
public:
    // numWells should be 24 for this architecture
    explicit HeatControl();

    void begin();

    // Parse payload for 'H' command: "index pwm", e.g. "1 255"
    void execute(char* payload, char* return_message, size_t message_size);

    // Set all wells to zero
    void zero_all(char* return_message, size_t message_size);

private:
    void setWellPower(uint8_t wellIndex0, uint8_t pwm,
                      char* return_message, size_t message_size);

    Adafruit_NeoPixel strip;
    int num_wells;
    int num_chips;
};

#endif // HEATCONTROL_H