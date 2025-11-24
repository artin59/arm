#ifndef TLE5012B_H
#define TLE5012B_H

#include <stdbool.h>

struct tle5012b_data {
	float position; // radians
};

void tle5012b_init(void);

bool tle5012b_config(void);

void tle5012b_poll(struct tle5012b_data *data);

#endif
