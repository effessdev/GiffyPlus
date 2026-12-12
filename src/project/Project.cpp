#include "project/Project.h"

namespace ve {

const char* toExtension(ExportFormat f) {
    switch (f) {
        case ExportFormat::WebP: return "webp";
        case ExportFormat::Gif:  return "gif";
        case ExportFormat::Mp4:  return "mp4";
        case ExportFormat::Mov:  return "mov";
        case ExportFormat::Mkv:  return "mkv";
        case ExportFormat::WebM: return "webm";
    }
    return "bin";
}

const char* toDisplayName(ExportFormat f) {
    switch (f) {
        case ExportFormat::WebP: return "WebP (animated)";
        case ExportFormat::Gif:  return "GIF";
        case ExportFormat::Mp4:  return "MP4 (H.264)";
        case ExportFormat::Mov:  return "MOV (H.264)";
        case ExportFormat::Mkv:  return "MKV (H.264)";
        case ExportFormat::WebM: return "WebM (VP9)";
    }
    return "?";
}

} // namespace ve
