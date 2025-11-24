#include "ntc.h"

#include <math.h>

static const float T0 = 298.15;
static const float R0 = 10000;
static const float Rpull = 10000;
static const float beta = 3380;

float ntc_calc(float vfs) {
	if (vfs == 0) return INFINITY;
	float r = (-Rpull * vfs) / (vfs - 1);
	return (T0 * beta) / (T0 * logf(r/R0) + beta);
}
