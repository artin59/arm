#ifndef MESSAGE_UTIL_H
#define MESSAGE_UTIL_H

static inline void write_u32(uint8_t buf[4], uint32_t val) {
	buf[0] = (val >> 24) & 0xff;
	buf[1] = (val >> 16) & 0xff;
	buf[2] = (val >> 8) & 0xff;
	buf[3] = val & 0xff;
}

static inline uint32_t read_u32(const uint8_t buf[4]) {
	return
		((buf[0] & 0xff) << 24) |
		((buf[1] & 0xff) << 16) |
		((buf[2] & 0xff) << 8) |
		(buf[3] & 0xff);
}

static inline void write_i32(uint8_t buf[4], int32_t val) {
	write_u32(buf, val);
}

static inline int32_t read_i32(const uint8_t buf[4]) {
	return read_u32(buf);
}

static inline void write_float(uint8_t buf[4], float val) {
	union {
		uint32_t u32;
		float f32;
	} v;
	v.f32 = val;
	write_u32(buf, v.u32);
}

static inline float read_float(const uint8_t buf[4]) {
	union {
		uint32_t u32;
		float f32;
	} v;
	v.u32 = read_u32(buf);
	return v.f32;
}

static inline void write_u16(uint8_t buf[2], uint16_t val) {
	buf[0] = (val >> 8) & 0xff;
	buf[1] = val & 0xff;
}

static inline uint16_t read_u16(const uint8_t buf[2]) {
	return
		((buf[0] & 0xff) << 8) |
		(buf[1] & 0xff);
}

static inline void write_i16(uint8_t buf[2], int16_t val) {
	write_u16(buf, val);
}

static inline int16_t read_i16(const uint8_t buf[2]) {
	return read_u16(buf);
}

#endif
