// ================================================================
// Convert Module — Main Entry Point
// File format conversion: video, image, audio, document
// Uses native Windows Media Foundation for media transcoding (no FFmpeg needed)
// Falls back to FFmpeg for operations MF doesn't support
// ================================================================

<settings: commentMode=javascript>

import module:media

/// @module mediaconvert
/// File format conversion module for Versscript.
/// Primary: Native Windows Media Foundation for video/audio transcoding.
/// Fallback: FFmpeg/FFprobe for advanced operations.
/// Pure Versscript for document conversions.

// ============================================================
// Module Metadata (for VS Code extension autocomplete)
// ============================================================

var __meta__ = {
    name: "mediaconvert",
    description: "File format conversion — video, image, audio, document",
    version: "1.0.0",
    exports: {
        video: {
            type: "object",
            desc: "Video format conversions and operations (requires FFmpeg)",
            properties: {
                hevcToMov: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert HEVC H.265 to MOV H.264" },
                hevcToMp4: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert HEVC H.265 to MP4 H.264" },
                toMp4: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to MP4 (H.264)" },
                toMov: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to MOV" },
                toWebm: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to WebM (VP9)" },
                toAvi: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to AVI" },
                toMkv: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to MKV" },
                toGif: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to animated GIF" },
                toHevc: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert video to HEVC H.265" },
                trim: { type: "function", params: "(input, output, start, duration)", returns: "object", desc: "Trim video segment" },
                extractAudio: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Extract audio from video" },
                resize: { type: "function", params: "(input, output, width, height)", returns: "object", desc: "Resize video" },
                changeFps: { type: "function", params: "(input, output, fps)", returns: "object", desc: "Change video frame rate" },
                extractFrame: { type: "function", params: "(input, output, time)", returns: "object", desc: "Extract single frame as image" },
                removeAudio: { type: "function", params: "(input, output)", returns: "object", desc: "Strip audio from video" },
                addAudio: { type: "function", params: "(videoInput, audioInput, output)", returns: "object", desc: "Add audio track to video" },
                concat: { type: "function", params: "(files, output)", returns: "object", desc: "Concatenate video files" },
                compress: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Compress video (lower bitrate/CRF)" },
                info: { type: "function", params: "(input)", returns: "object", desc: "Get video file info" }
            }
        },
        image: {
            type: "object",
            desc: "Image format conversions and operations (requires FFmpeg)",
            properties: {
                toPng: { type: "function", params: "(input, output)", returns: "object", desc: "Convert image to PNG" },
                toJpg: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert image to JPEG" },
                toWebp: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert image to WebP" },
                toBmp: { type: "function", params: "(input, output)", returns: "object", desc: "Convert image to BMP" },
                toTiff: { type: "function", params: "(input, output)", returns: "object", desc: "Convert image to TIFF" },
                toIco: { type: "function", params: "(input, output)", returns: "object", desc: "Convert image to ICO" },
                toGif: { type: "function", params: "(input, output)", returns: "object", desc: "Convert image to GIF" },
                toAvif: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert image to AVIF" },
                resize: { type: "function", params: "(input, output, width, height)", returns: "object", desc: "Resize image" },
                crop: { type: "function", params: "(input, output, width, height, x, y)", returns: "object", desc: "Crop image region" },
                rotate: { type: "function", params: "(input, output, degrees)", returns: "object", desc: "Rotate image (90/180/270)" },
                flip: { type: "function", params: "(input, output, direction)", returns: "object", desc: "Flip image (horizontal/vertical)" },
                info: { type: "function", params: "(input)", returns: "object", desc: "Get image file info" }
            }
        },
        audio: {
            type: "object",
            desc: "Audio format conversions and operations (requires FFmpeg)",
            properties: {
                toMp3: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to MP3" },
                toWav: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to WAV" },
                toFlac: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to FLAC" },
                toOgg: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to OGG Vorbis" },
                toAac: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to AAC" },
                toM4a: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to M4A" },
                toOpus: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to Opus" },
                toWma: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert audio to WMA" },
                trim: { type: "function", params: "(input, output, start, duration)", returns: "object", desc: "Trim audio segment" },
                volume: { type: "function", params: "(input, output, factor)", returns: "object", desc: "Change audio volume" },
                resample: { type: "function", params: "(input, output, rate)", returns: "object", desc: "Change sample rate" },
                normalize: { type: "function", params: "(input, output)", returns: "object", desc: "Normalize audio loudness" },
                concat: { type: "function", params: "(files, output)", returns: "object", desc: "Concatenate audio files" },
                info: { type: "function", params: "(input)", returns: "object", desc: "Get audio file info" }
            }
        },
        document: {
            type: "object",
            desc: "Document and data format conversions (pure Versscript)",
            properties: {
                csvToJson: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert CSV to JSON array" },
                jsonToCsv: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert JSON array to CSV" },
                markdownToHtml: { type: "function", params: "(input, output, opts)", returns: "object", desc: "Convert Markdown to HTML" },
                textCopy: { type: "function", params: "(input, output)", returns: "object", desc: "Copy text file" },
                textToUpper: { type: "function", params: "(input, output)", returns: "object", desc: "Convert text to uppercase" },
                textToLower: { type: "function", params: "(input, output)", returns: "object", desc: "Convert text to lowercase" }
            }
        },
        hasFfmpeg: { type: "function", params: "()", returns: "boolean", desc: "Check if FFmpeg is available" },
        hasFfprobe: { type: "function", params: "()", returns: "boolean", desc: "Check if FFprobe is available" }
    }
}

// ============================================================
// Sub-module imports
// ============================================================

var _utils = require("./utils")
var _video = require("./video")
var _image = require("./image")
var _audio = require("./audio")
var _document = require("./document")

// ============================================================
// Re-export sub-modules
// ============================================================

exports.video = _video
exports.image = _image
exports.audio = _audio
exports.document = _document

// ============================================================
// Top-level convenience functions
// ============================================================

/// Check if FFmpeg is available on this system
exports.hasFfmpeg = func() {
    return _utils.hasTool("ffmpeg")
}

/// Check if FFprobe is available on this system
exports.hasFfprobe = func() {
    return _utils.hasTool("ffprobe")
}

// ============================================================
// Native media functions (Windows Media Foundation)
// ============================================================

/// Probe media file info natively (no FFprobe needed)
/// @param path string — Path to media file
/// @returns object — {width, height, fps, duration, videoCodec, audioCodec, ...}
exports.probe = func(path) {
    return media.probe(path)
}

/// Transcode video/audio natively using Windows Media Foundation
/// Supports HEVC→H.264, any MF-supported codec
/// @param input string — Input file path
/// @param output string — Output file path (.mp4)
/// @param opts object? — {bitrate, width, height, audioBitrate}
/// @returns object — {success, framesProcessed, outputSize, error}
exports.transcode = func(input, output, opts) {
    if (opts == null) { opts = {} }
    return media.transcode(input, output, opts)
}

/// Container remux (MOV↔MP4) without re-encoding — instant, no quality loss
/// @param input string — Input file path
/// @param output string — Output file path
/// @returns object — {success, outputSize}
exports.remux = func(input, output) {
    return media.remux(input, output)
}

/// Native image format conversion (BMP, PPM, TGA)
/// @param input string — Input image path
/// @param output string — Output image path
/// @returns object — {success, width, height}
exports.imageConvert = func(input, output) {
    return media.imageConvert(input, output)
}

/// Native WAV audio conversion (sample rate, channels, bit depth)
/// @param input string — Input WAV path
/// @param output string — Output WAV path
/// @param opts object? — {sampleRate, channels, bits}
/// @returns object — {success, sampleRate, channels, bits}
exports.wavConvert = func(input, output, opts) {
    if (opts == null) { opts = {} }
    return media.wavConvert(input, output, opts)
}
