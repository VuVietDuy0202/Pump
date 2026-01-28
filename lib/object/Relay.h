#ifndef ROLE_H
#define ROLE_H

#include <Arduino.h>

///////////////////////////////////////////////////////
// ============== TANK (Bể chứa) ======================
class Tank
{
private:
    String name;
    float volume; // Lượng hiện tại
    float maxVol; // Dung tích tối đa
    uint8_t sensorPin;

public:
    Tank(String n, float max, uint8_t pin);
    void set(float vol); // Set lượng hiện tại
    float get();         // Lấy lượng hiện tại
    float getMax();      // Lấy dung tích max
    float percent();     // Phần trăm %
    String getName();    // Lấy tên
};

///////////////////////////////////////////////////////
// ============== RELAY (Van điều khiển) ==============
class Relay
{
private:
    String name;
    uint8_t pin;
    bool state; // true = ON, false = OFF

public:
    Relay(String n, uint8_t p);

    void on();
    void off();
    String getName();
};

///////////////////////////////////////////////////////
// ============== PUMP (Máy bơm) ======================
class Pump
{
private:
    String name;
    uint8_t pin;
    bool state;

public:
    Pump(String n, uint8_t p);

    void on();
    void off();
    String getName();
};

#endif // ROLE_H