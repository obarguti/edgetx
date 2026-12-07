/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "rtc.h"
#include "hal.h"
#include "hal/i2c_driver.h"
#include "stm32_i2c_driver.h"
#include "debug.h"

// RTC driver for an external DS3231 on I2C1 (J30: PB8 = SCL, PB9 = SDA).
// The STM32 RTC is not used: there is no coin cell on the core board.
//
// EdgeTX keeps its own one second counter (g_rtcTime), so the chip is only
// read once at start-up and written when the user sets the clock.

#define DS3231_BUS         I2C_Bus_1
#define DS3231_ADDR        0x68       // 7-bit address
#define DS3231_REG_TIME    0x00       // sec, min, hour, wday, date, month, year
#define DS3231_REG_STATUS  0x0F
#define DS3231_OSF         0x80       // oscillator stopped: time is not valid

static uint8_t bcdToBin(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t binToBcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

// Day of the week, 0 = Sunday (Sakamoto)
static uint8_t dayOfWeek(int y, int m, int d)
{
  static const uint8_t t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y--;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

// Reported when there is no usable chip: year 2000, which rtcIsValid() rejects
static void invalidTime(struct gtm* t)
{
  *t = {};
  t->tm_year = 100;
  t->tm_mon = 0;
  t->tm_mday = 1;
}

#if !defined(BOOT)

static bool _present = false;

static bool readTime(struct gtm* t)
{
  uint8_t status = 0;
  uint8_t r[7];

  if (i2c_read(DS3231_BUS, DS3231_ADDR, DS3231_REG_STATUS, 1, &status, 1) < 0 ||
      i2c_read(DS3231_BUS, DS3231_ADDR, DS3231_REG_TIME, 1, r, sizeof(r)) < 0) {
    return false;
  }

  // the oscillator stopped since the time was last set (first power-up, or
  // the backup cell ran flat)
  if (status & DS3231_OSF) return false;

  uint8_t hour;
  if (r[2] & 0x40) {  // 12 hour mode
    hour = bcdToBin(r[2] & 0x1F) % 12;
    if (r[2] & 0x20) hour += 12;
  } else {
    hour = bcdToBin(r[2] & 0x3F);
  }

  uint8_t sec = bcdToBin(r[0] & 0x7F);
  uint8_t min = bcdToBin(r[1] & 0x7F);
  uint8_t mday = bcdToBin(r[4] & 0x3F);
  uint8_t mon = bcdToBin(r[5] & 0x1F);
  uint8_t year = bcdToBin(r[6]);

  if (sec > 59 || min > 59 || hour > 23 || mday < 1 || mday > 31 || mon < 1 ||
      mon > 12 || year > 99) {
    return false;
  }

  *t = {};
  t->tm_sec = sec;
  t->tm_min = min;
  t->tm_hour = hour;
  t->tm_mday = mday;
  t->tm_mon = mon - 1;
  t->tm_year = 100 + year;  // years since 1900
  return true;
}

void rtcInit()
{
  g_rtcTime = 0;

  if (i2c_init(DS3231_BUS) < 0 || i2c_dev_ready(DS3231_BUS, DS3231_ADDR) < 0) {
    TRACE("RTC: DS3231 not found on I2C1");
    return;
  }
  _present = true;

  struct gtm t;
  if (readTime(&t)) {
    g_rtcTime = gmktime(&t);
    TRACE("RTC: DS3231 time %04d-%02d-%02d %02d:%02d:%02d", t.tm_year + 1900,
          t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  } else {
    TRACE("RTC: DS3231 found, time not set");
  }
}

void rtcDriverSetTime(const struct gtm* t)
{
  g_ms100 = 0;  // start of next second begins now
  if (!_present) return;

  uint8_t year = t->tm_year >= 100 ? t->tm_year - 100 : 0;
  uint8_t r[7] = {
      binToBcd(t->tm_sec),
      binToBcd(t->tm_min),
      binToBcd(t->tm_hour),  // bit 6 clear = 24 hour mode
      (uint8_t)(dayOfWeek(2000 + year, t->tm_mon + 1, t->tm_mday) + 1),
      binToBcd(t->tm_mday),
      binToBcd(t->tm_mon + 1),
      binToBcd(year),
  };
  if (i2c_write(DS3231_BUS, DS3231_ADDR, DS3231_REG_TIME, 1, r, sizeof(r)) < 0) {
    TRACE("RTC: DS3231 write failed");
    return;
  }

  // the time is valid now: clear the oscillator stopped flag
  uint8_t status = 0;
  if (i2c_read(DS3231_BUS, DS3231_ADDR, DS3231_REG_STATUS, 1, &status, 1) >= 0 &&
      (status & DS3231_OSF)) {
    status &= ~DS3231_OSF;
    i2c_write(DS3231_BUS, DS3231_ADDR, DS3231_REG_STATUS, 1, &status, 1);
  }
}

uint16_t rtcGetTimeMs(struct gtm* t)
{
  if (!_present || !readTime(t)) invalidTime(t);
  return 0;  // the DS3231 has a one second resolution
}

#else  // bootloader: no clock

void rtcInit() {}
void rtcDriverSetTime(const struct gtm*) {}
uint16_t rtcGetTimeMs(struct gtm* t)
{
  invalidTime(t);
  return 0;
}

#endif

void rtcGetTime(struct gtm* t) { rtcGetTimeMs(t); }

void rtcDisableBackupReg() {}

// No smooth calibration on the DS3231 (it is temperature compensated)
int32_t rtcGetCalibration() { return 0; }
void rtcSetCalibration(int32_t units) { (void)units; }
gtime_t rtcGetCalibrationRef() { return 0; }
void rtcSetCalibrationRef(gtime_t t) { (void)t; }
void rtcClearCalibrationRef() {}
