#include "sensor.hh"

void initADC() {
    DDRF &= ~((1 << PF0) | (1 << PF1)); // A0 and A1 -> INPUT
    DIDR0 |= (1 << ADC1D) | (1 << ADC0D); // disable A0 and A1 digital input buffer
    ADMUX = (1 << REFS0); // Reference voltage AVcc
    ADCSRA = (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0) | (1 << ADEN); // 128 prescaler and enable ADC
}

uint16_t readAnalog(uint8_t channel) {
    ADMUX = (ADMUX & ~0b00011111) | (channel & 0x07); // select channel
    // Start ADC conv and return the result
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

int getDistance(uint8_t sensor){
    uint8_t channel = (sensor == A0) ? 0 : 1;

    int highest = -1;
    int lowest = 2000;
    long totalADC = 0;

    for (int i = 0; i < NUM_READINGS; i++) {
        int rawADC = readAnalog(channel);
        if (rawADC > highest) highest = rawADC;
        if (rawADC < lowest) lowest = rawADC;
        
        totalADC += rawADC;

        game.stats.distanceReadTimes++;
    }

    long filteredTotal = totalADC - highest - lowest;
    float averageADC = filteredTotal / 3.0; 
    float distance_cm = (averageADC / ADC_STEPS) * 520.0;

    distance_cm = (int) distance_cm;

    if (printSensor) {
        Serial.print(F("sensor("));
        Serial.print(channel);
        Serial.println(") = " + String(distance_cm) + " cm");
    }

    return distance_cm;
}