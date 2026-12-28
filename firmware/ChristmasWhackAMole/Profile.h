#pragma once
#include <stdint.h>

// Entries 0..8 correspond to printed windows 1..9. Entry 9 hides all faces.
// Values are observed pulse widths, never calculated from a presumed servo range.
struct Profile {
    static constexpr uint16_t minPulse = 750, maxPulse = 2250;
    uint16_t version = 1;
    uint16_t stops[10] = {};
    uint16_t speed = 160;  // Estimated milliseconds per 60 degrees under load.
    uint16_t settle = 80;  // Extra time for the card fork to come to rest.

    const char* problem() const {
        if (version != 1 || speed < 100 || speed > 400 || settle < 20 || settle > 300)
            return "Check the speed and settling time.";
        for (auto us : stops) {
            if (us == 0) return "Mark all nine windows and Blank first.";
            if (us < minPulse || us > maxPulse || us % 5) return "Invalid position.";
        }
        // Clockwise on the actual 1:1 drawing. Either shaft direction works.
        const uint8_t order[] = {6,3,7,4,8,5,0,9,1,2};
        const int direction = stops[2] > stops[6] ? 1 : -1;
        for (int i=1; i<10; ++i) {
            int gap = int(stops[order[i]]) - int(stops[order[i-1]]);
            if (gap * direction < 10)
                return "Check 7, 4, 8, 5, 9, 6, 1, Blank, 2, 3. Use one direction with gaps of at least 10 us.";
        }
        return nullptr;
    }
    uint16_t travelMs(int from, int to) const {
        if (from == to) return 0;
        // Nominal separation from the printed artwork, used for timing ONLY.
        static const int angle[] = {26,44,62,-47,-17,13,-62,-32,-2,35};
        int degrees = angle[from] - angle[to];
        if (degrees < 0) degrees = -degrees;
        return uint16_t((degrees*speed+59)/60 + 24 + settle);
    }
};
static_assert(sizeof(Profile) == 26, "Check the NVS format before changing Profile");
