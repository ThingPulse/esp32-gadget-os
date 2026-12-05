#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>

// ILI9488 TEON (35h), M=0: vertical blanking only. TE is an output from
// the panel, NOT a busy pin. No frame allocation or display readback needed.
// One instance per GPIO; calls other than edge() belong to the display thread.
class ProDisplayTe {
public:
  struct Sample { uint32_t edges, period_us, valid_periods; };
  bool begin(lgfx::LGFX_Device &lcd, int pin) {
    if (pin < 0) return false;
    if (pin_ >= 0) detachInterrupt(pin_);
    edges_=last_=period_=valid_periods_=0;
    timeouts_=misses_=0;enabled_=false;
    pin_ = pin;
    pinMode(pin_, INPUT_PULLDOWN); // A disconnected wire must fail closed.
    attachInterruptArg(pin_, edge, this, RISING);
    lcd.startWrite(); lcd.writeCommand(0x35); lcd.writeData(0x00); lcd.endWrite();
    const uint32_t start = micros();
    while (uint32_t(micros()-start) < 300000 && sample().valid_periods < 4) delay(1);
    enabled_ = sample().valid_periods >= 4;
    Serial.printf("[Display TE] pin=%d edges=%lu period_us=%lu enabled=%u\n",
                  pin_, (unsigned long)sample().edges, (unsigned long)sample().period_us, enabled_);
    if (!enabled_) detachInterrupt(pin_);
    return enabled_;
  }
  Sample sample() {
    portENTER_CRITICAL(&mux_);
    Sample result{edges_, period_, valid_periods_};
    portEXIT_CRITICAL(&mux_);
    return result;
  }
  bool enabled() const { return enabled_; }
  uint32_t timeouts() const { return timeouts_; }
  // Wait for a NEW edge, never a pulse left over from a previous frame.
  // Three consecutive misses disable waiting for the rest of this boot.
  bool wait() {
    if (!enabled_) return false;
    const auto initial = sample();
    uint32_t deadline = initial.period_us * 2 + 2000;
    if (deadline > 50000) deadline = 50000;
    if (deadline < 12000) deadline = 12000;
    const uint32_t start = micros();
    for (;;) {
      const auto current = sample();
      if (current.edges != initial.edges && current.valid_periods >= 4) { misses_ = 0; return true; }
      if (uint32_t(micros()-start) >= deadline) break;
      delayMicroseconds(40);
    }
    ++timeouts_;
    if (++misses_ >= 3) {
      enabled_ = false;
      detachInterrupt(pin_);
      Serial.println("[Display TE] signal lost; continuing without synchronization");
    }
    return false;
  }
  void end(lgfx::LGFX_Device &lcd) {
    enabled_ = false;
    if (pin_ >= 0) detachInterrupt(pin_);
    pin_ = -1;
    lcd.startWrite(); lcd.writeCommand(0x34); lcd.endWrite();
  }
private:
  static void ARDUINO_ISR_ATTR edge(void *arg) {
    auto *self = static_cast<ProDisplayTe *>(arg);
    const uint32_t now = micros();
    portENTER_CRITICAL_ISR(&self->mux_);
    if (self->edges_) {
      const uint32_t period = now-self->last_;
      self->period_ = period;
      if (period >= 5000 && period <= 50000) ++self->valid_periods_;
      else self->valid_periods_ = 0;
    }
    self->last_ = now; ++self->edges_;
    portEXIT_CRITICAL_ISR(&self->mux_);
  }
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  volatile uint32_t edges_=0, last_=0, period_=0, valid_periods_=0;
  int pin_=-1;
  bool enabled_=false;
  uint32_t timeouts_=0, misses_=0;
};
