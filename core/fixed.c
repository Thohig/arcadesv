/* Fixed point helpers. The sine table was generated once with Python (quarter wave, 64 steps). */
#include "fixed.h"

static const fx quarter_sine[65] = {
    0, 1608, 3216, 4821, 6424, 8022, 9616, 11204,
    12785, 14359, 15924, 17479, 19024, 20557, 22078, 23586,
    25080, 26558, 28020, 29466, 30893, 32303, 33692, 35062,
    36410, 37736, 39040, 40320, 41576, 42806, 44011, 45190,
    46341, 47464, 48559, 49624, 50660, 51665, 52639, 53581,
    54491, 55368, 56212, 57022, 57798, 58538, 59244, 59914,
    60547, 61145, 61705, 62228, 62714, 63162, 63572, 63944,
    64277, 64571, 64827, 65043, 65220, 65358, 65457, 65516,
    65536,
};

fx fx_sin(fx angle)
{
    /* Position in the 256-step circle with a 16-bit fraction. */
    uint32_t a = (uint32_t)angle;
    uint32_t idx = (a >> FX_SHIFT) & 255u;
    fx frac = (fx)(a & 0xFFFFu);
    fx s0, s1;
    uint32_t q = idx >> 6, i = idx & 63u;
    switch (q) {
    case 0: s0 = quarter_sine[i];      s1 = quarter_sine[i + 1];   break;
    case 1: s0 = quarter_sine[64 - i]; s1 = quarter_sine[63 - i];  break;
    case 2: s0 = -quarter_sine[i];     s1 = -quarter_sine[i + 1];  break;
    default: s0 = -quarter_sine[64 - i]; s1 = -quarter_sine[63 - i]; break;
    }
    return s0 + fx_mul(s1 - s0, frac);
}
