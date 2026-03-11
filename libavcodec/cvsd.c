/*
 * CVSD (Continuously Variable Slope Delta modulation) encoder/decoder
 *
 * This file is part of FFmpeg.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include <math.h>
#include <stdint.h>

#include "libavutil/channel_layout.h"
#include "libavutil/common.h"
#include "libavutil/opt.h"
#include "libavutil/version.h"

#include "avcodec.h"
#include "codec_internal.h"
#include "decode.h"
#include "encode.h"

#include "cvsd.h"

static const AVOption cvsd_options[] = {
	{ NULL },
};

static const AVClass cvsd_decoder_class = {
	.class_name = "cvsd decoder",
	.item_name  = av_default_item_name,
	.option     = cvsd_options,
	.version    = LIBAVUTIL_VERSION_INT,
};

static const AVClass cvsd_encoder_class = {
	.class_name = "cvsd encoder",
	.item_name  = av_default_item_name,
	.option     = cvsd_options,
	.version    = LIBAVUTIL_VERSION_INT,
};

// const double filt[] = {-0.0002605651251044865400000, -0.0008655825785706298200000, -0.0015318015772483530000000, -0.0021791827181114427000000, -0.0027123144592656749000000, -0.0030308628338594009000000, -0.0030424932160629317000000, -0.0026768970740974249000000, -0.0018992283876042360000000, -0.0007211076643296078400000, 0.0007925761156932043900000, 0.0025225306705839649000000, 0.0043005359573817003000000, 0.0059217780031676345000000, 0.0071634889692992173000000, 0.0078085243586673136000000, 0.0076717710560538941000000, 0.0066267174704051530000000, 0.0046292108732211611000000, 0.0017354342759108438000000, -0.0018885196796359022000000, -0.0059674305902370035000000, -0.0101290980767271470000000, -0.0139277366550948670000000, -0.0168772966729381250000000, -0.0184922431308277010000000, -0.0183323614537181760000000, -0.0160474967453130630000000, -0.0114178592318967460000000, -0.0043856934313921151000000, 0.0049252837421871459000000, 0.0162052640563650830000000, 0.0289698194548476850000000, 0.0425872335662718510000000, 0.0563199259080706880000000, 0.0693767870896851440000000, 0.0809721006385902970000000, 0.0903859801679997020000000, 0.0970209845222659160000000, 0.1004498244053674800000000, 0.1004498244053674800000000, 0.0970209845222659160000000, 0.0903859801679997020000000, 0.0809721006385902970000000, 0.0693767870896851440000000, 0.0563199259080706880000000, 0.0425872335662718510000000, 0.0289698194548476850000000, 0.0162052640563650830000000, 0.0049252837421871459000000, -0.0043856934313921151000000, -0.0114178592318967460000000, -0.0160474967453130630000000, -0.0183323614537181760000000, -0.0184922431308277010000000, -0.0168772966729381250000000, -0.0139277366550948670000000, -0.0101290980767271470000000, -0.0059674305902370035000000, -0.0018885196796359022000000, 0.0017354342759108438000000, 0.0046292108732211611000000, 0.0066267174704051530000000, 0.0076717710560538941000000, 0.0078085243586673136000000, 0.0071634889692992173000000, 0.0059217780031676345000000, 0.0043005359573817003000000, 0.0025225306705839649000000, 0.0007925761156932043900000, -0.0007211076643296078400000, -0.0018992283876042360000000, -0.0026768970740974249000000, -0.0030424932160629317000000, -0.0030308628338594009000000, -0.0027123144592656749000000, -0.0021791827181114427000000, -0.0015318015772483530000000, -0.0008655825785706298200000, -0.0002605651251044865400000};
// const int32_t filt[] = {-4476475, -14870596, -26316151, -37438075, -46597208, -52069828, -52269636, -45988742, -32628496, -12388536, 13616353, 43336746, 73882645, 101735371, 123067803, 134149427, 131800023, 113846139, 79529237, 29814533, -32444522, -102519677, -174016580, -239276694, -289949750, -317694318, -314947572, -275693895, -196157328, -75345640, 84615730, 278404316, 497697708, 731643101, 967568959, 1191884126, 1391090096, 1552819315, 1666807822, 1725714842, 1725714842, 1666807822, 1552819315, 1391090096, 1191884126, 967568959, 731643101, 497697708, 278404316, 84615730, -75345640, -196157328, -275693895, -314947572, -317694318, -289949750, -239276694, -174016580, -102519677, -32444522, 29814533, 79529237, 113846139, 131800023, 134149427, 123067803, 101735371, 73882645, 43336746, 13616353, -12388536, -32628496, -45988742, -52269636, -52069828, -46597208, -37438075, -26316151, -14870596, -4476475};
//const int16_t filt[] = { -69, -227, -402, -572, -712, -795, -798, -702, -498, -190, 207, 661, 1127, 1552, 1877, 2046, 2011, 1737, 1213, 454, -496, -1565, -2656, -3652, -4425, -4848, -4806, -4207, -2994, -1150, 1291, 4248, 7594, 11163, 14763, 18186, 21226, 23694, 25433, 26332, 26332, 25433, 23694, 21226, 18186, 14763, 11163, 7594, 4248, 1291, -1150, -2994, -4207, -4806, -4848, -4425, -3652, -2656, -1565, -496, 454, 1213, 1737, 2011, 2046, 1877, 1552, 1127, 661, 207, -190, -498, -702, -798, -795, -712, -572, -402, -227, -69 };
// fir1(79,0.1,kaiser(80,3))

#if 1
//static const int16_t filt[] = { -69, -227, -402, -572, -712, -795, -798, -702, -498, -190, 207, 661, 1127, 1552, 1877, 2046, 2011, 1737, 1213, 454, -496, -1565, -2656, -3652, -4425, -4848, -4806, -4207, -2994, -1150, 1291, 4248, 7594, 11163, 14763, 18186, 21226, 23694, 25433, 26332, 26332, 25433, 23694, 21226, 18186, 14763, 11163, 7594, 4248, 1291, -1150, -2994, -4207, -4806, -4848, -4425, -3652, -2656, -1565, -496, 454, 1213, 1737, 2011, 2046, 1877, 1552, 1127, 661, 207, -190, -498, -702, -798, -795, -712, -572, -402, -227, -69 };
//// fir1(79,0.1,kaiser(80,3))

static const int16_t filt[] = { 827, 679, 415, 54, -369, -806, -1201, -1494, -1632, -1575, -1303, -823, -168, 600, 1395, 2119, 2668, 2946, 2880, 2429, 1594, 426, -977, -2476, -3897, -5049, -5741, -5804, -5107, -3574, -1201, 1946, 5725, 9929, 14302, 18558, 22403, 25564, 27811, 28978, 28978, 27811, 25564, 22403, 18558, 14302, 9929, 5725, 1946, -1201, -3574, -5107, -5804, -5741, -5049, -3897, -2476, -977, 426, 1594, 2429, 2880, 2946, 2668, 2119, 1395, 600, -168, -823, -1303, -1575, -1632, -1494, -1201, -806, -369, 54, 415, 679, 827 };
// fir1(79,0.11,kaiser(80, 2));
#endif

void cvsd_enc(int16_t *in, uint8_t *out, int len, cvsd_enc_t *cvsd_enc_vars)
{
	//static int16_t delay_line[LEN_POLY_FILT] = { 0 }; // delay_line[0] is the earliest
	//static int16_t x_hat = 0;
	//static uint8_t b = 0; // use MSB to store the last 4 bit, LSB earliest, 令S令S�n�D�N��32bit
	//static int16_t delta = 0;
	// �H�W���ۼƥi�H�]��struct�qmain�ǤJ
	// static FILE* fp_debug = NULL;

	double x;
	int n, k, m, l;
	double y;
	int next = 0;

	/*if (fp_debug == NULL)
		fp_debug = fopen("enc_debug.pcm", "wb");*/

	for (n = 0; n < len; n++)
	{
		out[n] = 0;
		/*for (m = 0; m < LEN_POLY_FILT - 1; m++)
			cvsd_enc_vars->delay_line[m] = cvsd_enc_vars->delay_line[m + 1];
		cvsd_enc_vars->delay_line[LEN_POLY_FILT - 1] = in[n];*/

		cvsd_enc_vars->delay_line[next] = in[n];

		for (k = 0; k < OVSP; k++)
		{
			// upsample
			x = 0;
			l = k;
			for (m = next; m < LEN_POLY_FILT; m++, l += OVSP)
			{
				/*if (x > (1 << 15) - 1 - (filt[OVSP * m + k] * delay_line[LEN_POLY_FILT - 1 - m]) / (FILT_SCALE / OVSP))
					printf("*\n");
				else if (x < -(1 << 15) - (filt[OVSP * m + k] * delay_line[LEN_POLY_FILT - 1 - m]) / (FILT_SCALE / OVSP))
					printf("*\n");*/
				x = x + (filt[l] * cvsd_enc_vars->delay_line[m]);
			}
			for (m = 0; m < next; m++, l += OVSP)
			{
				x = x + (filt[l] * cvsd_enc_vars->delay_line[m]);
			}
			x = x / (FILT_SCALE / OVSP);

			// encode
			if (x > cvsd_enc_vars->x_hat)
			{
				out[n] = (out[n] >> 1) | 0x80; // LSB earliest
				cvsd_enc_vars->b = ((cvsd_enc_vars->b >> 1) | 0x80000000) & 0xF0000000;
			}
			else
			{
				out[n] = (out[n] >> 1) & 0x7f;
				cvsd_enc_vars->b = ((cvsd_enc_vars->b >> 1) & 0x70000000) & 0xF0000000;
			}

			if (cvsd_enc_vars->b == 0xF0000000 || cvsd_enc_vars->b == 0x00000000)
			{
				cvsd_enc_vars->delta = cvsd_enc_vars->delta + DELTA_MIN;
				if (cvsd_enc_vars->delta > DELTA_MAX)
					cvsd_enc_vars->delta = DELTA_MAX;
			}
			else
			{
				cvsd_enc_vars->delta = MULT_BETA(cvsd_enc_vars->delta);
				if (cvsd_enc_vars->delta < DELTA_MIN)
					cvsd_enc_vars->delta = DELTA_MIN;
			}

			y = cvsd_enc_vars->x_hat + cvsd_enc_vars->delta * ((int)((cvsd_enc_vars->b & 0x80000000) >> 30) - 1);
			if (y > Y_MAX)
				y = Y_MAX;
			else if (y < Y_MIN)
				y = Y_MIN;
			cvsd_enc_vars->x_hat = MULT_H(y);

			// fwrite(&x_hat, sizeof(x), 1, fp_debug);
		}

		next = (next == 0 ? LEN_POLY_FILT - 1 : next - 1);
	}
}

void cvsd_dec(uint8_t *in, int16_t *out, int len, cvsd_dec_t *cvsd_dec_vars)
{
	//static int16_t delay_line[OVSP * LEN_POLY_FILT] = { 0 }; // delay_line[0] is the earliest
	//static int16_t x_hat = 0;
	//static uint8_t b = 0; // use MSB to store the last 4 bit, LSB earliest
	//static int16_t delta = 0;
	// static FILE* fp_debug = NULL;

	int n, k, m, l;
	double sum;
	double y;
	int next = 0;
	int preNext = 0;

	/*if (fp_debug == NULL)
		fp_debug = fopen("dec_debug.pcm", "wb");*/

	for (n = 0; n < len; n++)
	{
		// shift delay line
		/*for (m = 0; m < OVSP * LEN_POLY_FILT - OVSP; m++)
			cvsd_dec_vars->delay_line[m] = cvsd_dec_vars->delay_line[m + OVSP];*/

		// decode
		for (k = 0; k < OVSP; k++)
		{
			if (((0x01 << k) & in[n]) > 0)
				cvsd_dec_vars->b = ((cvsd_dec_vars->b >> 1) | 0x80000000) & 0xF0000000;
			else
				cvsd_dec_vars->b = ((cvsd_dec_vars->b >> 1) & 0x70000000) & 0xF0000000;

			if (cvsd_dec_vars->b == 0xF0000000 || cvsd_dec_vars->b == 0x00000000)
			{
				cvsd_dec_vars->delta = cvsd_dec_vars->delta + DELTA_MIN;
				if (cvsd_dec_vars->delta > DELTA_MAX)
					cvsd_dec_vars->delta = DELTA_MAX;
			}
			else
			{
				cvsd_dec_vars->delta = MULT_BETA(cvsd_dec_vars->delta);
				if (cvsd_dec_vars->delta < DELTA_MIN)
					cvsd_dec_vars->delta = DELTA_MIN;
			}

			y = cvsd_dec_vars->x_hat + cvsd_dec_vars->delta * ((int)((cvsd_dec_vars->b & 0x80000000) >> 30) - 1);
			if (y > Y_MAX)
				y = Y_MAX;
			else if (y < Y_MIN)
				y = Y_MIN;
			cvsd_dec_vars->x_hat = MULT_H(y);

			// fwrite(&x_hat, sizeof(x_hat), 1, fp_debug);

			// input new decoded sample to delay line
			// cvsd_dec_vars->delay_line[k + OVSP * LEN_POLY_FILT - OVSP] = cvsd_dec_vars->x_hat;
			cvsd_dec_vars->delay_line[next] = cvsd_dec_vars->x_hat;
			preNext = next;
			next = (next == 0 ? OVSP * LEN_POLY_FILT - 1 : next - 1);

			// for performence measurement
			// x_hat_return[OVSP * n + k] = cvsd_dec_vars->x_hat;
		}

		// downsample
		sum = 0;
		l = 0;
		for (m = preNext; m < OVSP * LEN_POLY_FILT; m++, l++)
		{
			sum = sum + (filt[l] * cvsd_dec_vars->delay_line[m]);
		}
		for (m = 0; m < preNext; m++, l++)
		{
			sum = sum + (filt[l] * cvsd_dec_vars->delay_line[m]);
		}
		out[n] = round(sum / FILT_SCALE);
	}
}

void cvsd_enc_init(cvsd_enc_t *cvsd_enc_vars)
{
	int n = 0;

	for (n = 0; n < LEN_POLY_FILT; n++)
		cvsd_enc_vars->delay_line[n] = 0;

	cvsd_enc_vars->b = 0;
	cvsd_enc_vars->delta = 0;
	cvsd_enc_vars->x_hat = 0;
}

void cvsd_dec_init(cvsd_dec_t *cvsd_dec_vars)
{
	int n = 0;

	for (n = 0; n < OVSP * LEN_POLY_FILT; n++)
		cvsd_dec_vars->delay_line[n] = 0;

	cvsd_dec_vars->b = 0;
	cvsd_dec_vars->delta = 0;
	cvsd_dec_vars->x_hat = 0;
}

typedef struct CVSDEncContext {
	const AVClass *class;
	cvsd_enc_t enc;
} CVSDEncContext;

typedef struct CVSDDecContext {
	const AVClass *class;
	cvsd_dec_t dec;
} CVSDDecContext;

static av_cold int cvsd_decode_init(AVCodecContext *avctx)
{
	CVSDDecContext *s = avctx->priv_data;

	if (avctx->ch_layout.nb_channels == 0)
		av_channel_layout_default(&avctx->ch_layout, 1);

	if (avctx->ch_layout.nb_channels != 1) {
		av_log(avctx, AV_LOG_ERROR, "CVSD: only mono is supported\n");
		return AVERROR(EINVAL);
	}

	if (avctx->sample_rate <= 0)
		avctx->sample_rate = 8000;

	avctx->sample_fmt = AV_SAMPLE_FMT_S16;
	avctx->bits_per_coded_sample = 8;
	cvsd_dec_init(&s->dec);

	return 0;
}

static void cvsd_decode_flush(AVCodecContext *avctx)
{
	CVSDDecContext *s = avctx->priv_data;
	cvsd_dec_init(&s->dec);
}

static int cvsd_decode_frame(AVCodecContext *avctx, AVFrame *frame,
						int *got_frame_ptr, AVPacket *avpkt)
{
	CVSDDecContext *s = avctx->priv_data;
	int ret;
	int16_t *dst;

	if (!avpkt->size) {
		*got_frame_ptr = 0;
		return 0;
	}

	frame->nb_samples = avpkt->size;
	ret = ff_get_buffer(avctx, frame, 0);
	if (ret < 0)
		return ret;

	dst = (int16_t *)frame->data[0];
	cvsd_dec(avpkt->data, dst, avpkt->size, &s->dec);

	*got_frame_ptr = 1;
	return avpkt->size;
}

static av_cold int cvsd_encode_init(AVCodecContext *avctx)
{
	CVSDEncContext *s = avctx->priv_data;

	if (avctx->ch_layout.nb_channels == 0)
		av_channel_layout_default(&avctx->ch_layout, 1);

	if (avctx->ch_layout.nb_channels != 1) {
		av_log(avctx, AV_LOG_ERROR, "CVSD: only mono is supported\n");
		return AVERROR(EINVAL);
	}

	if (avctx->sample_rate <= 0)
		avctx->sample_rate = 8000;

	avctx->sample_fmt = AV_SAMPLE_FMT_S16;
	avctx->bits_per_coded_sample = 8;
	cvsd_enc_init(&s->enc);

	return 0;
}

static void cvsd_encode_flush(AVCodecContext *avctx)
{
	CVSDEncContext *s = avctx->priv_data;
	cvsd_enc_init(&s->enc);
}

static int cvsd_encode_frame(AVCodecContext *avctx, AVPacket *pkt,
						const AVFrame *frame, int *got_packet_ptr)
{
	CVSDEncContext *s = avctx->priv_data;
	const int16_t *src;
	int out_size;
	int ret;

	if (!frame) {
		*got_packet_ptr = 0;
		return 0;
	}

	if (frame->ch_layout.nb_channels != 1) {
		av_log(avctx, AV_LOG_ERROR, "CVSD: only mono is supported\n");
		return AVERROR(EINVAL);
	}

	src = (const int16_t *)frame->data[0];
	out_size = frame->nb_samples;

	ret = ff_get_encode_buffer(avctx, pkt, out_size, 0);
	if (ret < 0) {
		av_log(avctx, AV_LOG_ERROR, "Error getting output packet\n");
		return ret;
	}

	cvsd_enc((int16_t *)src, pkt->data, frame->nb_samples, &s->enc);
	*got_packet_ptr = 1;
	return 0;
}

const FFCodec ff_cvsd_decoder = {
	.p.name         = "cvsd",
	CODEC_LONG_NAME("Continuously Variable Slope Delta modulation"),
	.p.type         = AVMEDIA_TYPE_AUDIO,
	.p.id           = AV_CODEC_ID_CVSD,
	.p.priv_class   = &cvsd_decoder_class,
	.priv_data_size = sizeof(CVSDDecContext),
	.init           = cvsd_decode_init,
	FF_CODEC_DECODE_CB(cvsd_decode_frame),
	.flush          = cvsd_decode_flush,
	.p.capabilities = AV_CODEC_CAP_CHANNEL_CONF |
					  AV_CODEC_CAP_DR1,
	.p.sample_fmts  = (const enum AVSampleFormat[]){ AV_SAMPLE_FMT_S16,
											 AV_SAMPLE_FMT_NONE },
	.p.ch_layouts   = (const AVChannelLayout[]){ AV_CHANNEL_LAYOUT_MONO, { 0 } },
};

const FFCodec ff_cvsd_encoder = {
	.p.name         = "cvsd",
	CODEC_LONG_NAME("Continuously Variable Slope Delta modulation"),
	.p.type         = AVMEDIA_TYPE_AUDIO,
	.p.id           = AV_CODEC_ID_CVSD,
	.p.priv_class   = &cvsd_encoder_class,
	.priv_data_size = sizeof(CVSDEncContext),
	.init           = cvsd_encode_init,
	FF_CODEC_ENCODE_CB(cvsd_encode_frame),
	.flush          = cvsd_encode_flush,
	.p.capabilities = AV_CODEC_CAP_DR1 |
					  AV_CODEC_CAP_VARIABLE_FRAME_SIZE |
					  AV_CODEC_CAP_ENCODER_REORDERED_OPAQUE,
	.p.sample_fmts  = (const enum AVSampleFormat[]){ AV_SAMPLE_FMT_S16,
											 AV_SAMPLE_FMT_NONE },
	.p.ch_layouts   = (const AVChannelLayout[]){ AV_CHANNEL_LAYOUT_MONO, { 0 } },
	.caps_internal  = FF_CODEC_CAP_INIT_CLEANUP,
};