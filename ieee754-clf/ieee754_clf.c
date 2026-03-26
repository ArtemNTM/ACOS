#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "ieee754_clf.h"

float_class_t classify(double x) {
    uint64_t value;
    memcpy(&value, &x, sizeof(value));
    uint8_t sign = (value >> 63) & 1;
    uint64_t exp = (value >> 52) & ((1ULL << 11) - 1);
    uint64_t mantissa = value & ~((value >> 52) << 52);

    if (exp == 0 && mantissa == 0) {
        if (sign == 0) {
            return Zero;
        }
        return MinusZero;
    }
    
    if (exp != 0 && exp != ((1 << 11) - 1) && (mantissa >> 51) == 1) {
        if (sign == 0) {
            return Regular;
        }
        return MinusRegular;
    }
    if (exp == 0 && (mantissa >> 51) == 0) {
        if (sign == 0) {
            return Denormal;
        }
        return MinusDenormal;
    }
    if (exp == ((1 << 11) - 1) && mantissa == 0) {
        if (sign == 0) {
            return Inf;
        }
        return MinusInf;
    }
    return NaN;
}