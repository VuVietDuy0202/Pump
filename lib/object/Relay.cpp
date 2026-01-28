#include "Role.h"

///////////////////////////////////////////////////////
// ============== TANK ================================

Tank::Tank(String n, float max, uint8_t pin)
    : name(n), maxVol(max), sensorPin(pin), volume(0.0f)
{
    pinMode(sensorPin, INPUT);
    volume = 0.0f;
}

void Tank::set(float vol) 
{
    volume = constrain(vol, 0, maxVol);
}

float Tank::get()
{
    return volume;
}

float Tank::getMax()
{
    return maxVol;
}

float Tank::percent()
{
    if (maxVol <= 0.0f)
        return 0.0f;
    return (volume / maxVol) * 100.0f;
}

String Tank::getName()
{
    return name;
}

///////////////////////////////////////////////////////
// ============== RELAY ===============================

Relay::Relay(String n, uint8_t p)
    : name(n), pin(p), state(false)
{
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH); // OFF (Active LOW)
}

void Relay::on()
{
    digitalWrite(pin, LOW);
    state = true;
}

void Relay::off()
{
    digitalWrite(pin, HIGH);
    state = false;
}

String Relay::getName()
{
    return name;
}

///////////////////////////////////////////////////////
// ============== PUMP ================================

Pump::Pump(String n, uint8_t p)
    : name(n), pin(p), state(false)
{
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH); // OFF
}

void Pump::on()
{
    digitalWrite(pin, LOW);
    state = true;
}

void Pump::off()
{
    digitalWrite(pin, HIGH);
    state = false;
}

String Pump::getName()
{
    return name;
}