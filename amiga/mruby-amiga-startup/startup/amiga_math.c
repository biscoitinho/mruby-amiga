/*
** amiga_math.c - floor() and ceil() that do not depend on the math library
**
** See Copyright Notice in mruby.h
**
** libnix's floor() and ceil() call IEEEDPFloor()/IEEEDPCeil() in
** mathieeedoubbas.library.  On a 68040 system (PiMiga under Amiberry) those
** came back truncated: 3.12.ceil was 3, -3.12.floor was -3.  Linked with
** -Wl,--wrap=floor and --wrap=ceil, mruby gets these instead, which work
** on the bits of the double with integer instructions only.
*/

#include <stdint.h>

union dbits { double f; uint64_t i; };

double __wrap_floor(double x);
double __wrap_ceil(double x);

double
__wrap_floor(double x)
{
  union dbits u;
  int e;
  uint64_t m;

  u.f = x;
  e = (int)((u.i >> 52) & 0x7ff) - 0x3ff;
  if (e >= 52) return x;                   /* integral, inf or NaN */
  if (e < 0) {                             /* |x| < 1 */
    if ((u.i << 1) == 0) return x;         /* +0.0 or -0.0 */
    u.i = (u.i >> 63) ? 0xBFF0000000000000ULL /* -1.0 */ : 0; /* +0.0 */
    return u.f;
  }
  m = 0x000FFFFFFFFFFFFFULL >> e;          /* the fraction bits */
  if ((u.i & m) == 0) return x;            /* already integral */
  if (u.i >> 63) u.i += m;                 /* negative: away from zero */
  u.i &= ~m;
  return u.f;
}

double
__wrap_ceil(double x)
{
  union dbits u;

  u.f = x;
  u.i ^= 0x8000000000000000ULL;            /* -x */
  u.f = __wrap_floor(u.f);
  u.i ^= 0x8000000000000000ULL;            /* -floor(-x) */
  return u.f;
}
