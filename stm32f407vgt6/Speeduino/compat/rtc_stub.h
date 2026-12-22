/**
 * rtc_stub.h - Stub de RTC para a Fase 1 (RTC entra na Fase 3).
 */
#ifndef RTC_STUB_H
#define RTC_STUB_H

#include <stdint.h>
#include <time.h>

// Interface minima no estilo STM32RTC para satisfazer referencias.
class RtcStub {
public:
  void begin() {}
  bool fill(tm* t) { (void)t; return false; }
  bool set(tm* t) { (void)t; return false; }
};

extern RtcStub rtc;

#endif // RTC_STUB_H
