#include "fpsqrt.h"

#include <limits.h>
#include <stdio.h>

/*
  Computing the square root of an integer or a fixed point integer into a 
  fixed point integer. A fixed point is a 32 bit value with the decimal point
  between the bits 15 and 16, where bit 0 is the less significant bit of the value. 

  The functions sqrt_i32_to_fx16_16 and sqrt_fx16_16_to_fx16_16 compute the 
  square root by using only 32 bit registers, addition, subtraction and
  shifts. 

  When 64bit registers and operations are available, one can produce the same
  result by simply using the 64bit integer square root as shown below:

  fx16_16_t sqrt_i32_to_fx16_16(int32_t v) {
      return (fx16_16_t)sqrt_i64((int64_t)v << 32);
  }

  fx16_16_t sqrt_fx16_16_to_fx16_16(fx16_16_t v) {
      return (fx16_16_t)sqrt_i64((int64_t)v << 16);
  }

  We can thus compute the square root of a fixed point with any number of
  fractional bits. Below are examples for fixed point with 6 bit fractional
  part.

  fx26_6_t sqrt_i32_to_fx26_6(int32_t v) {
      return (fx26_6_t)sqrt_i64((int64_t)v << 12);
  }

  fx26_6_t sqrt_fx26_6_to_fx26_6(fx26_6_t v) {
      return (fx26_6_t)sqrt_i64((int64_t)v << 6);
  }
 
  Algorithm and code Author Christophe Meessen 1993. 
  Initially published in usenet comp.lang.c, Thu, 28 Jan 1993 08:35:23 GMT, 
  Subject: Fixed point sqrt ; by Meessen Christophe
  
  https://groups.google.com/forum/?hl=fr%05aacf5997b615c37&fromgroups#!topic/comp.lang.c/IpwKbw0MAxw/discussion
  Note: there was a bug in the published sqrtL2L routine. It is corrected in
        this implementation.
  
*/



static inline unsigned fpsqrt_clz32(uint32_t x) {
#if (defined(__GNUC__) || defined(__clang__)) && (UINT_MAX >= 0xFFFFFFFFU)
    return (unsigned)__builtin_clz((unsigned int)x) -
           (unsigned)(sizeof(unsigned int) * CHAR_BIT - 32U);
#elif (defined(__GNUC__) || defined(__clang__)) && (ULONG_MAX >= 0xFFFFFFFFU)
    return (unsigned)__builtin_clzl((unsigned long)x) -
           (unsigned)(sizeof(unsigned long) * CHAR_BIT - 32U);
#else
    unsigned n = 0;
    if (x <= 0x0000FFFFU) { n += 16; x <<= 16; }
    if (x <= 0x00FFFFFFU) { n += 8;  x <<= 8;  }
    if (x <= 0x0FFFFFFFU) { n += 4;  x <<= 4;  }
    if (x <= 0x3FFFFFFFU) { n += 2;  x <<= 2;  }
    if (x <= 0x7FFFFFFFU) { n += 1; }
    return n;
#endif
}

static inline unsigned fpsqrt_clz64(uint64_t x) {
#if (defined(__GNUC__) || defined(__clang__)) && (ULLONG_MAX >= 0xFFFFFFFFFFFFFFFFULL)
    return (unsigned)__builtin_clzll((unsigned long long)x) -
           (unsigned)(sizeof(unsigned long long) * CHAR_BIT - 64U);
#else
    unsigned n = 0;
    if (x <= UINT64_C(0x00000000FFFFFFFF)) { n += 32; x <<= 32; }
    if (x <= UINT64_C(0x0000FFFFFFFFFFFF)) { n += 16; x <<= 16; }
    if (x <= UINT64_C(0x00FFFFFFFFFFFFFF)) { n += 8;  x <<= 8;  }
    if (x <= UINT64_C(0x0FFFFFFFFFFFFFFF)) { n += 4;  x <<= 4;  }
    if (x <= UINT64_C(0x3FFFFFFFFFFFFFFF)) { n += 2;  x <<= 2;  }
    if (x <= UINT64_C(0x7FFFFFFFFFFFFFFF)) { n += 1; }
    return n;
#endif
}

// sqrt_i32 computes the squrare root of a 32bit integer and returns
// a 32bit integer value. It requires that v is positive.
int32_t sqrt_i32(int32_t v) {
    uint32_t r = (uint32_t)v;
    if (r == 0) return 0;
    uint32_t b = UINT32_C(1) << ((31U - fpsqrt_clz32(r)) & ~1U);
    uint32_t q = b;
    r -= b;
    b >>= 2;
    while (b > 0) {
        uint32_t t = q + b;
        q >>= 1;
        if (r >= t) {
            r -= t;
            q += b;
        }
        b >>= 2;
    }
    return (int32_t)q;
}

// sqrt_i64 computes the squrare root of a 64bit integer and returns
// a 64bit integer value. It requires that v is positive.
int64_t sqrt_i64(int64_t v) {
    uint64_t r = (uint64_t)v;
    if (r == 0) return 0;
    uint64_t b = UINT64_C(1) << ((63U - fpsqrt_clz64(r)) & ~1U);
    uint64_t q = b;
    r -= b;
    b >>= 2;
    while (b > 0) {
        uint64_t t = q + b;
        q >>= 1;
        if (r >= t) {
            r -= t;
            q += b;
        }
        b >>= 2;
    }
    return (int64_t)q;
}

// sqrt_i32_to_fx16_16 computes the squrare root of a 32bit integer and returns
// a fixed point value with 16bit fractional part. It requires that v is positive.
// The computation use only 32 bit registers and simple operations.
fx16_16_t sqrt_i32_to_fx16_16(int32_t v) {
    if (v == 0) return 0;
    uint32_t r = (uint32_t)v;
    unsigned k = fpsqrt_clz32(r) >> 1;
    r <<= k;
    uint32_t b = UINT32_C(0x40000000) >> k;
    r -= b;
    uint32_t q = b << 1;
    r <<= 1;
    b >>= 1;
    do {
        uint32_t t = q + b;
        uint32_t m = -(uint32_t)(r >= t);
        uint32_t r_sub = r - t;
        uint32_t q_add = t + b;
        r = (r ^ ((r ^ r_sub) & m)) << 1;
        q = q ^ ((q ^ q_add) & m);
        b >>= 1;
    } while (b > 0);
    if (r > q) ++q;
    return (fx16_16_t)q;
}

// sqrt_fx16_16_to_fx16_16 computes the squrare root of a fixed point with 16 bit
// fractional part and returns a fixed point with 16 bit fractional part. It 
// requires that v is positive. The computation use only 32 bit registers and 
// simple operations.
fx16_16_t sqrt_fx16_16_to_fx16_16(fx16_16_t v) {
    uint32_t t, q, b, r;
    r = (int32_t)v; 
    q = 0;          
    b = 0x40000000UL;
    if( r < 0x40000200 )
    {
        while( b != 0x40 )
        {
            t = q + b;
            if( r >= t )
            {
                r -= t;
                q = t + b; // equivalent to q += 2*b
            }
            r <<= 1;
            b >>= 1;
        }
        q >>= 8;
        return q;
    }
    while( b > 0x40 )
    {
        t = q + b;
        if( r >= t )
        {
            r -= t;
            q = t + b; // equivalent to q += 2*b
        }
        if( (r & 0x80000000) != 0 )
        {
            q >>= 1;
            b >>= 1;
            r >>= 1;
            while( b > 0x20 )
            {
                t = q + b;
                if( r >= t )
                {
                    r -= t;
                    q = t + b;
                }
                r <<= 1;
                b >>= 1;
            }
            q >>= 7;
            return q;
        }
        r <<= 1;
        b >>= 1;
    }
    q >>= 8;
    return q;
}

