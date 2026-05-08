#pragma once
#include <cstdint>

// Button indices
enum class GBButton : uint8_t {
    Right = 0, Left, Up, Down,
    A, B, Select, Start
};

class Joypad {
public:
    void initialize();
    void press(GBButton btn);
    void release(GBButton btn);
    uint8_t read() const;
    void    write(uint8_t val);

private:
    uint8_t buttons{0xFF};  // active low
    uint8_t select{0xFF};   // written by game
};
