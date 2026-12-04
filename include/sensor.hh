// this is a header file containing sensor related variables and function definitions
#pragma once

#include <Arduino.h>
#include "game.hh"

extern Game game;
extern bool printSensor;

// ADC
const float V_REF = 5.0;        // Analog reference voltage ( 5V )
const float R_BITS = 10.0;      // ADC resolution (bits)
const float ADC_STEPS = (1 << int(R_BITS)) - 1; // Number of steps (2^R_BITS - 1)
const int NUM_READINGS = 5;     // how many times distance is measured per result (higher = more accurate result but slower performance)

void initADC();
uint16_t readAnalog(uint8_t channel);
int getDistance(uint8_t sensor);