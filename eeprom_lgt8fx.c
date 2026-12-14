/*
 *  LGT8F328P emulated EEPROM functions for the m-firmware
 *
 *  avr-libc's eeprom_*() functions do not work on the LGT8F328P:
 *  they use EECR = 0x06 (EEMPE|EEPE), while the LGT needs the
 *  sequence EECR = 0x04 followed by EECR = 0x02.  The emulated E2PROM
 *  also stores two page-state bytes per 1 KB page, so the last 4 bytes
 *  of each 1 KB page are not usable.
 *
 *  Based on eeprom_lgt8fx.c from the lgt8fx Arduino core
 *  (dbuezas/lgt8fx, LGPL) and adapted for the bare-metal m-firmware.
 */

#include <avr/io.h>
#include <avr/eeprom.h>
#include <stdint.h>
#include "config.h"

#if defined(__LGT8FX8P__)

#ifndef LGT_ECCR
  #define LGT_ECCR  (*((volatile uint8_t *)0x56))
#endif

#define LGT_EE_PAGE_DATA 1020   /* usable bytes in each 1 KB emulated page */

static uint8_t lgt_ee_valid(uint16_t addr)
{
  uint8_t eccr = LGT_ECCR;

  if (!(eccr & 0x40)) return 0;                       /* EEN: emulation off */
  if (addr >= (1024u << (eccr & 0x03))) return 0;     /* ECS: 1/2/4/8 KB */
  return (addr & 0x3ff) < LGT_EE_PAGE_DATA;
}

static void lgt_ee_wait(void)
{
  while (EECR & (1 << EEPE));
}

uint8_t eeprom_read_byte(const uint8_t *p)
{
  uint16_t addr = (uint16_t)p;

  if (!lgt_ee_valid(addr)) return 0xff;

  lgt_ee_wait();
  EEARL = addr & 0xff;
  EEARH = addr >> 8;
  EECR = (1 << EERE);          /* also selects 8-bit mode */
  __asm__ __volatile__ ("nop\n\tnop" ::);
  return EEDR;
}

static void lgt_ee_write(uint16_t addr, uint8_t value)
{
  uint8_t sreg;

  if (!lgt_ee_valid(addr)) return;

  lgt_ee_wait();
  EEARL = addr & 0xff;
  EEARH = addr >> 8;
  EEDR = value;
  sreg = SREG;
  __asm__ __volatile__ ("cli" ::: "memory");
  EECR = (1 << EEMPE);         /* 0x04 */
  EECR = (1 << EEPE);          /* 0x02: LGT write sequence */
  SREG = sreg;
  lgt_ee_wait();
}

void eeprom_write_byte(uint8_t *p, uint8_t value)
{
  lgt_ee_write((uint16_t)p, value);
}

void eeprom_update_byte(uint8_t *p, uint8_t value)
{
  if (eeprom_read_byte(p) != value)
    lgt_ee_write((uint16_t)p, value);
}

void eeprom_read_block(void *dst, const void *src, size_t n)
{
  uint8_t *d = (uint8_t *)dst;
  const uint8_t *s = (const uint8_t *)src;

  while (n--) *d++ = eeprom_read_byte(s++);
}

void eeprom_write_block(const void *src, void *dst, size_t n)
{
  const uint8_t *s = (const uint8_t *)src;
  uint8_t *d = (uint8_t *)dst;

  while (n--) eeprom_write_byte(d++, *s++);
}

void eeprom_update_block(const void *src, void *dst, size_t n)
{
  const uint8_t *s = (const uint8_t *)src;
  uint8_t *d = (uint8_t *)dst;

  while (n--) eeprom_update_byte(d++, *s++);
}

uint16_t eeprom_read_word(const uint16_t *p)
{
  uint16_t v;

  eeprom_read_block(&v, p, sizeof(v));
  return v;
}

uint32_t eeprom_read_dword(const uint32_t *p)
{
  uint32_t v;

  eeprom_read_block(&v, p, sizeof(v));
  return v;
}

float eeprom_read_float(const float *p)
{
  float v;

  eeprom_read_block(&v, p, sizeof(v));
  return v;
}

void eeprom_write_word(uint16_t *p, uint16_t value)
{
  eeprom_write_block(&value, p, sizeof(value));
}

void eeprom_write_dword(uint32_t *p, uint32_t value)
{
  eeprom_write_block(&value, p, sizeof(value));
}

void eeprom_write_float(float *p, float value)
{
  eeprom_write_block(&value, p, sizeof(value));
}

void eeprom_update_word(uint16_t *p, uint16_t value)
{
  eeprom_update_block(&value, p, sizeof(value));
}

void eeprom_update_dword(uint32_t *p, uint32_t value)
{
  eeprom_update_block(&value, p, sizeof(value));
}

void eeprom_update_float(float *p, float value)
{
  eeprom_update_block(&value, p, sizeof(value));
}

#endif
