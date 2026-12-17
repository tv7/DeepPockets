// The mouse while the screen is open. The game holds Windows' own cursor still, so where it points is added up here
// from how far it was pushed, and its buttons and wheel are kept from the game. The keys too: ViceHook looks at the
// keyboard once a frame, and a quick tap fits between two looks.
#pragma once

namespace mouse {
struct Now {
    float x, y;        // on the page of 1280 x 720
    bool down;         // the left button
    int clicks, ups;   // pressed and let go since the last look
    int right, wheel;  // right presses; notches, away from you is up
    bool moved;        // since the last look
};
void start();            // once
void stop();             // before the mod is unloaded
void listen(bool on);    // only while the screen is open
void put(float x, float y);
bool key(unsigned long* key, unsigned char* scan, bool* up);  // the next press or release since the last look
Now look();              // once a frame
}  // namespace mouse
