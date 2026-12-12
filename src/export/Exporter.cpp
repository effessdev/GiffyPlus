#include "export/Exporter.h"
#include "media/FrameCompositor.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/opt.h>
#include <libavutil/imgutils.h>
}

#include <cmath>
#include <algorithm>

namespace ve {

namespace {

struct EncoderCtx {
    AVFormatContext* fmt = nullptr;
    AVCodecContext* enc = nullptr;
    AVStream* stream = nullptr;
    SwsContext* sws = nullptr;
    AVFrame* frame = nullptr;
    AVPacket* packet = nullptr;
};

void closeEncoder(EncoderCtx& c) {
    if (c.sws) sws_freeContext(c.sws);
    if (c.frame) av_frame_free(&c.frame);
    if (c.packet) av_packet_free(&c.packet);
    if (c.enc) avcodec_free_context(&c.enc);
    if (c.fmt) {
        if (!(c.fmt->oformat->flags & AVFMT_NOFILE) && c.fmt->pb) avio_closep(&c.fmt->pb);
        avformat_free_context(c.fmt);
    }
    c = EncoderCtx{};
}

const char* muxerShortNameFor(ExportFormat f) {
    switch (f) {
        case ExportFormat::WebP: return "webp";
        case ExportFormat::Gif:  return "gif";
        case ExportFormat::Mp4:  return "mp4";
        case ExportFormat::Mov:  return "mov";
        case ExportFormat::Mkv:  return "matroska";
        case ExportFormat::WebM: return "webm";
    }
    return "mp4";
}

const AVCodec* pickEncoder(ExportFormat f) {
    switch (f) {
        case ExportFormat::WebP: return avcodec_find_encoder(AV_CODEC_ID_WEBP);
        case ExportFormat::Gif:  return avcodec_find_encoder(AV_CODEC_ID_GIF);
        case ExportFormat::Mp4:
        case ExportFormat::Mov:
        case ExportFormat::Mkv: {
            if (const AVCodec* c = avcodec_find_encoder_by_name("libx264")) return c;
            return avcodec_find_encoder(AV_CODEC_ID_H264);
        }
        case ExportFormat::WebM: {
            if (const AVCodec* c = avcodec_find_encoder_by_name("libvpx-vp9")) return c;
            return avcodec_find_encoder(AV_CODEC_ID_VP9);
        }
    }
    return nullptr;
}

// Maps the 0..100 "quality" slider onto codec-appropriate options. Lower
// CRF = higher quality for x264/vp9, so we invert; webp's own `quality`
// option is already 0..100 with the same direction as our slider.
void applyQualityOptions(AVDictionary** opts, ExportFormat f, int quality) {
    quality = std::clamp(quality, 0, 100);
    switch (f) {
        case ExportFormat::Mp4:
        case ExportFormat::Mov:
        case ExportFormat::Mkv: {
            int crf = static_cast<int>(std::round(28.0 - (quality / 100.0) * 20.0)); // ~8..28
            av_dict_set(opts, "crf", std::to_string(std::max(0, crf)).c_str(), 0);
            av_dict_set(opts, "preset", "medium", 0);
            break;
        }
        case ExportFormat::WebM: {
            int crf = static_cast<int>(std::round(45.0 - (quality / 100.0) * 35.0)); // ~10..45
            av_dict_set(opts, "crf", std::to_string(std::max(0, crf)).c_str(), 0);
            av_dict_set(opts, "b", "0", 0);
            break;
        }
        case ExportFormat::WebP:
            av_dict_set(opts, "quality", std::to_string(quality).c_str(), 0);
            break;
        case ExportFormat::Gif:
            // The native gif encoder has no direct quality knob; left as a
            // known rough edge (see README) - a palettegen/paletteuse
            // pre-pass would be the real fix.
            break;
    }
}

// FFmpeg removed the public AVCodec::pix_fmts field in favor of this
// query function (introduced as its replacement a release or two earlier,
// so any FFmpeg new enough to have dropped the field also has this). If a
// codec genuinely reports nothing (shouldn't normally happen), we fall
// back to `fallback`.
AVPixelFormat pickPixFmt(const AVCodec* codec, AVPixelFormat fallback) {
    const void* configs = nullptr;
    int numConfigs = 0;
    if (avcodec_get_supported_config(nullptr, codec, AV_CODEC_CONFIG_PIX_FORMAT, 0,
                                      &configs, &numConfigs) == 0 && configs && numConfigs > 0) {
        return static_cast<const AVPixelFormat*>(configs)[0];
    }
    return fallback;
}

} // namespace

ExportResult Exporter::run(Project& project, const std::string& outputPath,
                            std::function<void(float)> onProgress,
                            std::atomic<bool>* cancelRequested) {
    ExportResult result;

    ExportSettings settings = project.exportSettings();
    int width = std::max(2, settings.width - (settings.width % 2));
    int height = std::max(2, settings.height - (settings.height % 2));
    double fps = settings.fps > 0 ? settings.fps : 30.0;
    double totalDur = project.timeline().totalDurationSec();
    if (totalDur <= 0.0) {
        result.errorMessage = "Timeline is empty - nothing to export.";
        return result;
    }

    EncoderCtx ctx;
    const char* muxerName = muxerShortNameFor(settings.format);

    if (avformat_alloc_output_context2(&ctx.fmt, nullptr, muxerName, outputPath.c_str()) < 0 || !ctx.fmt) {
        result.errorMessage = "Could not allocate output context for format " + std::string(muxerName);
        return result;
    }

    const AVCodec* codec = pickEncoder(settings.format);
    if (!codec) {
        result.errorMessage = "No encoder available for the selected format (check your ffmpeg build).";
        closeEncoder(ctx);
        return result;
    }

    ctx.stream = avformat_new_stream(ctx.fmt, nullptr);
    ctx.enc = avcodec_alloc_context3(codec);
    ctx.enc->width = width;
    ctx.enc->height = height;
    // time_base must be exactly 1/fps so that frame->pts == frame index
    // (set in the encode loop below) lines up with real time; we keep a
    // x1000 numerator/denominator so fractional fps (e.g. 29.97) survives
    // as a rational instead of getting truncated to an int fps.
    int fpsNum = static_cast<int>(std::lround(fps * 1000));
    ctx.enc->time_base = AVRational{1000, fpsNum};
    ctx.enc->framerate = AVRational{fpsNum, 1000};
    ctx.enc->pix_fmt = pickPixFmt(codec, AV_PIX_FMT_YUV420P);
    ctx.enc->gop_size = static_cast<int>(std::lround(fps * 2));

    if (settings.format == ExportFormat::Gif || settings.format == ExportFormat::WebP) {
        ctx.enc->gop_size = 1; // these are effectively all-keyframe formats
    }
    if (ctx.fmt->oformat->flags & AVFMT_GLOBALHEADER) {
        ctx.enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    AVDictionary* encOpts = nullptr;
    applyQualityOptions(&encOpts, settings.format, settings.quality);
    // Loop forever for animated WebP/GIF previews of the export.
    if (settings.format == ExportFormat::WebP) av_opt_set_int(ctx.enc->priv_data, "loop", 0, 0);

    if (avcodec_open2(ctx.enc, codec, &encOpts) < 0) {
        av_dict_free(&encOpts);
        result.errorMessage = "Failed to open encoder.";
        closeEncoder(ctx);
        return result;
    }
    av_dict_free(&encOpts);

    avcodec_parameters_from_context(ctx.stream->codecpar, ctx.enc);
    ctx.stream->time_base = ctx.enc->time_base;

    if (!(ctx.fmt->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open(&ctx.fmt->pb, outputPath.c_str(), AVIO_FLAG_WRITE) < 0) {
            result.errorMessage = "Could not open output file: " + outputPath;
            closeEncoder(ctx);
            return result;
        }
    }
    if (avformat_write_header(ctx.fmt, nullptr) < 0) {
        result.errorMessage = "Failed to write container header.";
        closeEncoder(ctx);
        return result;
    }

    ctx.frame = av_frame_alloc();
    ctx.frame->format = ctx.enc->pix_fmt;
    ctx.frame->width = width;
    ctx.frame->height = height;
    av_frame_get_buffer(ctx.frame, 0);
    ctx.packet = av_packet_alloc();

    int64_t totalFrames = std::max<int64_t>(1, std::llround(totalDur * fps));

    auto encodeAndWrite = [&](AVFrame* f) -> bool {
        if (avcodec_send_frame(ctx.enc, f) < 0) return false;
        while (true) {
            int r = avcodec_receive_packet(ctx.enc, ctx.packet);
            if (r == AVERROR(EAGAIN) || r == AVERROR_EOF) break;
            if (r < 0) return false;
            av_packet_rescale_ts(ctx.packet, ctx.enc->time_base, ctx.stream->time_base);
            ctx.packet->stream_index = ctx.stream->index;
            av_interleaved_write_frame(ctx.fmt, ctx.packet);
            av_packet_unref(ctx.packet);
        }
        return true;
    };

    for (int64_t i = 0; i < totalFrames; ++i) {
        if (cancelRequested && cancelRequested->load()) {
            result.errorMessage = "Export cancelled.";
            closeEncoder(ctx);
            return result;
        }

        double t = static_cast<double>(i) / fps;
        DecodedFrame rgba = compositeFrame(project, t, width, height, /*native decode*/ 0);

        ctx.sws = sws_getCachedContext(ctx.sws, width, height, AV_PIX_FMT_RGBA,
                                        width, height, ctx.enc->pix_fmt,
                                        SWS_BILINEAR, nullptr, nullptr, nullptr);
        const uint8_t* srcData[4] = { rgba.rgba.data(), nullptr, nullptr, nullptr };
        int srcLinesize[4] = { width * 4, 0, 0, 0 };
        av_frame_make_writable(ctx.frame);
        sws_scale(ctx.sws, srcData, srcLinesize, 0, height, ctx.frame->data, ctx.frame->linesize);
        ctx.frame->pts = i;

        if (!encodeAndWrite(ctx.frame)) {
            result.errorMessage = "Encoding failed at frame " + std::to_string(i);
            closeEncoder(ctx);
            return result;
        }

        if (onProgress) onProgress(static_cast<float>(i + 1) / static_cast<float>(totalFrames));
    }

    encodeAndWrite(nullptr); // flush
    av_write_trailer(ctx.fmt);
    closeEncoder(ctx);

    result.success = true;
    return result;
}

} // namespace ve
