/*
 * raw CVSD demuxer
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

#include "libavutil/channel_layout.h"
#include "libavutil/opt.h"

#include "avformat.h"
#include "demux.h"
#include "internal.h"
#include "rawdec.h"

typedef struct CVSDAudioDemuxerContext {
    AVClass *class;
    int sample_rate;
} CVSDAudioDemuxerContext;

static int cvsd_read_header(AVFormatContext *s)
{
    CVSDAudioDemuxerContext *c = s->priv_data;
    AVStream *st;

    st = avformat_new_stream(s, NULL);
    if (!st)
        return AVERROR(ENOMEM);

    st->codecpar->codec_type  = AVMEDIA_TYPE_AUDIO;
    st->codecpar->codec_id    = AV_CODEC_ID_CVSD;
    st->codecpar->sample_rate = c->sample_rate;
    st->codecpar->ch_layout   = (AVChannelLayout)AV_CHANNEL_LAYOUT_MONO;

    st->codecpar->bits_per_coded_sample = 8;
    st->codecpar->block_align = 1;

    avpriv_set_pts_info(st, 64, 1, st->codecpar->sample_rate);
    return 0;
}

static const AVOption cvsd_options[] = {
    { "sample_rate", "", offsetof(CVSDAudioDemuxerContext, sample_rate), AV_OPT_TYPE_INT, { .i64 = 8000 }, 1, INT_MAX, AV_OPT_FLAG_DECODING_PARAM },
    { NULL },
};

static const AVClass cvsd_demuxer_class = {
    .class_name = "cvsd demuxer",
    .item_name  = av_default_item_name,
    .option     = cvsd_options,
    .version    = LIBAVUTIL_VERSION_INT,
};

const FFInputFormat ff_cvsd_demuxer = {
    .p.name         = "cvsd",
    .p.long_name    = NULL_IF_CONFIG_SMALL("raw CVSD"),
    .p.flags        = AVFMT_GENERIC_INDEX,
    .p.extensions   = "cvsd",
    .p.priv_class   = &cvsd_demuxer_class,
    .priv_data_size = sizeof(CVSDAudioDemuxerContext),
    .read_header    = cvsd_read_header,
    .read_packet    = ff_raw_read_partial_packet,
    .raw_codec_id   = AV_CODEC_ID_CVSD,
};
