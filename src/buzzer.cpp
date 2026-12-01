#include "buzzer.hh"
#include <Arduino.h>

namespace Buzzer {
    volatile uint16_t toggles_left = 0;
    constexpr uint16_t MILLISECONDS = 1000;
    constexpr uint16_t PRESCALER = 256;
    constexpr uint8_t PRESCALER_BITS = (1 << CS22) | (1 << CS21);

    constexpr uint16_t PADDLE_FREQ = 2200;
    constexpr uint8_t PADDLE_TIME_MS = 30;

    constexpr uint16_t SCORE_FREQ = 1500;
    constexpr uint8_t SCORE_TIME_MS = 80;

    constexpr uint16_t SETTING_FREQ = 1700;
    constexpr uint8_t SETTING_TIME_MS = 50;

    void stopPWM() {
        uint8_t old_sreg = SREG;
        cli();
        // Clear interrupt register, control register and counter
        TIMSK2 = 0;
        TCCR2A = 0;
        TCCR2B = 0;
        TCNT2 = 0;

        PORTB &= ~(1 << PB4); // D10 pin -> LOW
        SREG = old_sreg;
    }

    void startPWM(uint16_t freq, uint16_t time) {
        if (freq == 0 || time == 0) { stopPWM(); return; }
        uint32_t ocrnx = (F_CPU / (2UL * PRESCALER * freq)) - 1; // from datasheet's output frequency formula
        if (ocrnx > 255) ocrnx = 255;
        uint16_t toggles_total = (2UL * freq * time) / MILLISECONDS; // total LOW <-> HIGH switches in the set time

        uint8_t old_sreg = SREG;
        cli();
        TCCR2B = 0; // clear control register B
        TCNT2 = 0; // clear counter value
        toggles_left = toggles_total;
        OCR2A = (uint8_t)ocrnx;
        TCCR2A = (1 << WGM21) | (1 << COM2A0); // CTC mode ON and toggle OC2A state on match
        TIFR2 = (1 << OCF2A); // clear interrupt flag (if there would be old one hanging)
        TIMSK2 = (1 << OCIE2A); // to compare interrupt
        TCCR2B = PRESCALER_BITS;
        SREG = old_sreg;
    }

    void play(Sound sound) {
        switch (sound) {
        case PADDLE: startPWM(PADDLE_FREQ, PADDLE_TIME_MS); break;
        case SCORE: startPWM(SCORE_FREQ, SCORE_TIME_MS); break;
        case SETTING: startPWM(SETTING_FREQ, SETTING_TIME_MS); break;
        default: break;
        }
    }

    void initialization() {
        DDRB |= (1 << PB4); // D10 pin -> OUTPUT
        stopPWM();
    }
}

ISR(TIMER2_COMPA_vect) {
    if (Buzzer::toggles_left > 0) {
        Buzzer::toggles_left--;
    } else {
        Buzzer::stopPWM();
    }
}