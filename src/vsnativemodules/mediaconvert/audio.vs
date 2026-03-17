// ================================================================
// Convert Module — Audio Conversions
// MP3, WAV, FLAC, OGG, AAC, WMA, M4A, OPUS conversions
// ================================================================

<settings: commentMode=javascript>

var _utils = require("./utils")

// ============================================================
// Core audio conversion
// ============================================================

var _convertAudio = func(input, output, args) {
    var ffmpeg = _utils.findTool("ffmpeg")
    if (ffmpeg == null) { throw "convert.audio: FFmpeg not found. Install FFmpeg." }
    _utils.validateInput(input)
    if (args == null) { args = "" }

    var cmd = _utils.quote(ffmpeg) + " -y -i " + _utils.quote(input)
    if (length(args) > 0) { cmd = cmd + " " + args }
    cmd = cmd + " " + _utils.quote(output) + " 2>&1"

    var result = _utils.run(cmd)
    return {
        success: result.exitCode == 0,
        exitCode: result.exitCode,
        output: result.stdout,
        inputFile: input,
        outputFile: output
    }
}

// ============================================================
// Format Conversions
// ============================================================

/// Convert audio to MP3
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {bitrate: "192k"|"320k", quality: 0-9}
/// @returns object
exports.toMp3 = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "mp3") }
    if (opts == null) { opts = {} }

    var args = "-c:a libmp3lame"
    if (opts.bitrate != null) {
        args = args + " -b:a " + opts.bitrate
    } else {
        args = args + " -q:a " + toString(opts.quality || 2)
    }

    return _convertAudio(input, output, args)
}

/// Convert audio to WAV (uncompressed PCM)
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {sampleRate: 44100, bits: 16|24|32}
/// @returns object
exports.toWav = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "wav") }
    if (opts == null) { opts = {} }

    var bits = opts.bits || 16
    var codec = "pcm_s16le"
    if (bits == 24) { codec = "pcm_s24le" }
    if (bits == 32) { codec = "pcm_s32le" }

    var args = "-c:a " + codec
    if (opts.sampleRate != null) { args = args + " -ar " + toString(opts.sampleRate) }

    return _convertAudio(input, output, args)
}

/// Convert audio to FLAC (lossless)
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {compressionLevel: 0-12}
/// @returns object
exports.toFlac = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "flac") }
    if (opts == null) { opts = {} }

    var args = "-c:a flac"
    if (opts.compressionLevel != null) {
        args = args + " -compression_level " + toString(opts.compressionLevel)
    }

    return _convertAudio(input, output, args)
}

/// Convert audio to OGG (Vorbis)
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {quality: 0-10}
/// @returns object
exports.toOgg = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "ogg") }
    if (opts == null) { opts = {} }

    var args = "-c:a libvorbis -q:a " + toString(opts.quality || 5)

    return _convertAudio(input, output, args)
}

/// Convert audio to AAC
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {bitrate: "192k"}
/// @returns object
exports.toAac = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "aac") }
    if (opts == null) { opts = {} }

    var args = "-c:a aac -b:a " + (opts.bitrate || "192k")

    return _convertAudio(input, output, args)
}

/// Convert audio to M4A (AAC in MP4 container)
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {bitrate: "192k"}
/// @returns object
exports.toM4a = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "m4a") }
    if (opts == null) { opts = {} }

    var args = "-c:a aac -b:a " + (opts.bitrate || "192k")

    return _convertAudio(input, output, args)
}

/// Convert audio to Opus
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {bitrate: "128k"}
/// @returns object
exports.toOpus = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "opus") }
    if (opts == null) { opts = {} }

    var args = "-c:a libopus -b:a " + (opts.bitrate || "128k")

    return _convertAudio(input, output, args)
}

/// Convert audio to WMA
/// @param input string — Input audio file
/// @param output string|null — Output path
/// @param opts object|null — {bitrate: "192k"}
/// @returns object
exports.toWma = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "wma") }
    if (opts == null) { opts = {} }

    var args = "-c:a wmav2 -b:a " + (opts.bitrate || "192k")

    return _convertAudio(input, output, args)
}

// ============================================================
// Audio Operations
// ============================================================

/// Trim audio
/// @param input string — Input audio
/// @param output string — Output audio
/// @param start number — Start time in seconds
/// @param duration number — Duration in seconds
/// @returns object
exports.trim = func(input, output, start, duration) {
    var args = "-ss " + toString(start) + " -t " + toString(duration) + " -c copy"
    return _convertAudio(input, output, args)
}

/// Change volume
/// @param input string — Input audio
/// @param output string — Output audio
/// @param factor number — Volume factor (0.5 = half, 2.0 = double)
/// @returns object
exports.volume = func(input, output, factor) {
    var args = "-af volume=" + toString(factor)
    return _convertAudio(input, output, args)
}

/// Change sample rate
/// @param input string — Input audio
/// @param output string — Output audio
/// @param rate number — Sample rate (e.g. 44100, 48000, 96000)
/// @returns object
exports.resample = func(input, output, rate) {
    var args = "-ar " + toString(rate)
    return _convertAudio(input, output, args)
}

/// Normalize audio (loudnorm)
/// @param input string — Input audio
/// @param output string — Output audio
/// @returns object
exports.normalize = func(input, output) {
    var args = "-af loudnorm=I=-16:TP=-1.5:LRA=11"
    return _convertAudio(input, output, args)
}

/// Merge multiple audio files
/// @param files array — Array of input file paths
/// @param output string — Output file path
/// @returns object
exports.concat = func(files, output) {
    var ffmpeg = _utils.findTool("ffmpeg")
    if (ffmpeg == null) { throw "convert.audio: FFmpeg not found." }

    var listContent = ""
    foreach (f in files) {
        listContent = listContent + "file '" + f + "'\n"
    }
    var listFile = output + ".concat.txt"
    file.write(listFile, listContent)

    var cmd = _utils.quote(ffmpeg) + " -y -f concat -safe 0 -i " + _utils.quote(listFile)
    cmd = cmd + " -c copy " + _utils.quote(output) + " 2>&1"
    var result = _utils.run(cmd)

    try { file.remove(listFile) } catch (e) {}

    return { success: result.exitCode == 0, exitCode: result.exitCode, output: result.stdout }
}

/// Get audio info
/// @param input string — Audio file
/// @returns object — {codec, duration, bitrate, sampleRate, channels}
exports.info = func(input) {
    _utils.validateInput(input)
    var probeData = _utils.probe(input)
    if (probeData == null) { return null }

    var info = {
        file: input,
        duration: null,
        bitrate: null,
        codec: null,
        sampleRate: null,
        channels: null
    }

    if (probeData.format != null) {
        info.duration = toNumber(probeData.format.duration || "0")
        info.bitrate = toNumber(probeData.format.bit_rate || "0")
    }

    if (probeData.streams != null) {
        foreach (s in probeData.streams) {
            if (s.codec_type == "audio") {
                info.codec = s.codec_name
                info.sampleRate = toNumber(s.sample_rate || "0")
                info.channels = s.channels
                break
            }
        }
    }

    return info
}
