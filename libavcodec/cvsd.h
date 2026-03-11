#ifndef CVSD_H
#define CVSD_H
#include <stdio.h>
#include <stdint.h>
//#include "basop/stl.h"

// 需要check interpolation filter的其他参数吗BT spec

#define OVSP 8
#define ROW_FILT OVSP
#define COL_FILT 10
#define LEN_POLY_FILT 10
#define DELTA_MIN 10
#define DELTA_MAX 1280
// #define BETA (1-1.0/1024)
#define MULT_BETA(x) (x * 1023.0 / 1024.0)
#define Y_MAX 32767 // 2^15-1
#define Y_MIN -32768 // -2^15
// #define H (1-1.0/32)
#define MULT_H(x) (x * 31.0 / 32.0)
#define FILT_SCALE (1 << 18)
// #define FILT_SCALE 1.0

#if 0 // moved to cvsd.c
//static const int16_t filt[] = { -69, -227, -402, -572, -712, -795, -798, -702, -498, -190, 207, 661, 1127, 1552, 1877, 2046, 2011, 1737, 1213, 454, -496, -1565, -2656, -3652, -4425, -4848, -4806, -4207, -2994, -1150, 1291, 4248, 7594, 11163, 14763, 18186, 21226, 23694, 25433, 26332, 26332, 25433, 23694, 21226, 18186, 14763, 11163, 7594, 4248, 1291, -1150, -2994, -4207, -4806, -4848, -4425, -3652, -2656, -1565, -496, 454, 1213, 1737, 2011, 2046, 1877, 1552, 1127, 661, 207, -190, -498, -702, -798, -795, -712, -572, -402, -227, -69 };
//// fir1(79,0.1,kaiser(80,3))

static const int16_t filt[] = { 827, 679, 415, 54, -369, -806, -1201, -1494, -1632, -1575, -1303, -823, -168, 600, 1395, 2119, 2668, 2946, 2880, 2429, 1594, 426, -977, -2476, -3897, -5049, -5741, -5804, -5107, -3574, -1201, 1946, 5725, 9929, 14302, 18558, 22403, 25564, 27811, 28978, 28978, 27811, 25564, 22403, 18558, 14302, 9929, 5725, 1946, -1201, -3574, -5107, -5804, -5741, -5049, -3897, -2476, -977, 426, 1594, 2429, 2880, 2946, 2668, 2119, 1395, 600, -168, -823, -1303, -1575, -1632, -1494, -1201, -806, -369, 54, 415, 679, 827 };
// fir1(79,0.11,kaiser(80, 2));
#endif

struct cvsd_enc_struct
{
	double delay_line[LEN_POLY_FILT]; // delay_line[0] is the earliest
	double x_hat;
	uint32_t b; // use MSB to store the last 4 bit, LSB earliest // 令�32bit
	double delta;
};
typedef struct cvsd_enc_struct cvsd_enc_t;

struct cvsd_dec_struct
{
	double delay_line[OVSP * LEN_POLY_FILT]; // delay_line[0] is the earliest
	double x_hat;
	uint32_t b; // use MSB to store the last 4 bit, LSB earliest
	double delta;
};
typedef struct cvsd_dec_struct cvsd_dec_t;

void cvsd_enc(int16_t *in, uint8_t *out, int len, cvsd_enc_t *cvsd_enc_vars);
void cvsd_dec(uint8_t *in, int16_t *out, int len, cvsd_dec_t *cvsd_dec_vars);
void cvsd_enc_init(cvsd_enc_t *cvsd_enc_vars);
void cvsd_dec_init(cvsd_dec_t *cvsd_dec_vars);

#endif