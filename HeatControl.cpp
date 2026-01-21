#include "HeatControl.h"
#include <stdlib.h>
#include <string.h>

// Constructor
HeatControl::HeatControl()
    : strip(NUM_CHIPS, NEOPIXEL_PIN, NEOPIXEL_TYPE),
      num_wells(NUM_WELLS),
      num_chips(NUM_CHIPS)
{}

// payload examples: "1 255", "5,100", "  5 ,  180"
void HeatControl::execute(char* payload, char* return_message, size_t message_size) {
    // Tokenise on space and comma
    char* token = strtok(payload, " ,");
    if (!token) {
        snprintf(return_message, message_size, "ERR: Missing well index");
        return;
    }

    int wellIndexExternal = atoi(token); // 1-based index from host

    token = strtok(nullptr, " ,");
    if (!token) {
        snprintf(return_message, message_size, "ERR: Missing PWM value");
        return;
    }

    int pwmValue = atoi(token);
    if (pwmValue < 0)   pwmValue = 0;
    if (pwmValue > 255) pwmValue = 255;

    // Convert to 0-based internal index
    int wellIndex0 = wellIndexExternal;

    if (wellIndex0 < 0 || wellIndex0 >= num_wells) {
        snprintf(return_message, message_size,
                 "ERR: Well index %d out of range (1..%d)",
                 wellIndexExternal, num_wells);
        return;
    }

    setWellPower(static_cast<uint8_t>(wellIndex0),
                 static_cast<uint8_t>(pwmValue),
                 return_message, message_size);
}

// Map a logical well (0..23) to (chip, channel) and set PWM
void HeatControl::setWellPower(uint8_t wellIndex0, uint8_t pwm,
                               char* return_message, size_t message_size)
{
    // wells grouped 4 per chip
    uint8_t chipIndex = wellIndex0 / WELLS_PER_CHIP; // 0..5
    uint8_t channel   = wellIndex0 % WELLS_PER_CHIP; // 0..3

    if (chipIndex >= num_chips) {
        snprintf(return_message, message_size,
                 "ERR: Internal chip index %d out of range", chipIndex);
        return;
    }

    // Get current colour so we only change one channel
    uint32_t c = strip.getPixelColor(chipIndex);

    // For NEO_RGBW, bytes are: R (MSB), G, B, W (LSB)
    uint8_t r = (c >> 24) & 0xFF;
    uint8_t g = (c >> 16) & 0xFF;
    uint8_t b = (c >>  8) & 0xFF;
    uint8_t w = (c      ) & 0xFF;

    // Channel mapping per your description:
    //   channel 0 → White  (well 1, 5, 9, ...)
    //   channel 1 → Red    (well 2, 6, 10, ...)
    //   channel 2 → Green  (well 3, 7, 11, ...)
    //   channel 3 → Blue   (well 4, 8, 12, ...)
    //
    // So: wellIndexExternal = 1,5,9,... → white channel, etc.
    switch (channel) {
        case 0: // White
            g = pwm;
            break;
        case 1: // Red
            b = pwm;
            break;
        case 2: // Green
            w = pwm;
            break;
        case 3: // Blue
            r = pwm;
            break;
    }

    strip.setPixelColor(chipIndex, strip.Color(g, b, w, r));
    strip.show();
    snprintf(return_message, message_size, "H %u %u", wellIndex0, pwm);
}

void HeatControl::zero_all(char* return_message, size_t message_size) {
    strip.clear();  // sets all pixels to 0
    strip.show();
    snprintf(return_message, message_size, "A");
}