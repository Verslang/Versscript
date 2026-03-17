// ================================================================
// Convert Module — Video Conversions
// HEVC/H.265 → H.264, format conversions, transcoding, trimming
// ================================================================

<settings: commentMode=javascript>

var _utils = require("./utils")

// ============================================================
// Core FFmpeg video conversion engine
// ============================================================

/// Build and run an ffmpeg command
/// @param input string — Input file path
/// @param output string — Output file path
/// @param args string — Extra ffmpeg arguments
/// @param overwrite boolean — Overwrite output (default true)
/// @returns object — {success: boolean, exitCode: number, output: string}
var _ffmpegConvert = func(input, output, args, overwrite) {
    var ffmpeg = _utils.findTool("ffmpeg")
    if (ffmpeg == null) { throw "convert.video: FFmpeg not found. Install FFmpeg and add to PATH." }
    _utils.validateInput(input)
    if (overwrite == null) { overwrite = true }

    var cmd = _utils.quote(ffmpeg)
    if (overwrite) { cmd = cmd + " -y" }
    cmd = cmd + " -i " + _utils.quote(input)
    if (args != null && length(args) > 0) { cmd = cmd + " " + args }
    cmd = cmd + " " + _utils.quote(output)

    var result = _utils.run(cmd + " 2>&1")
    return {
        success: result.exitCode == 0,
        exitCode: result.exitCode,
        output: result.stdout,
        inputFile: input,
        outputFile: output
    }
}

// ============================================================
// HEVC (H.265) Conversions — the star feature
// ============================================================

/// Convert HEVC (H.265) to H.264 MOV
/// @param input string — Input file (any container with HEVC)
/// @param output string|null — Output file (default: input with .mov extension)
/// @param opts object|null — {quality: "high"|"medium"|"low", preset: string, crf: number, audio: string}
/// @returns object — Conversion result
exports.hevcToMov = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "mov") }
    if (opts == null) { opts = {} }

    var crf = 18
    var preset = "medium"
    var audio = "aac"

    if (opts.quality == "low") { crf = 28; preset = "fast" }
    if (opts.quality == "medium") { crf = 23; preset = "medium" }
    if (opts.quality == "high") { crf = 18; preset = "slow" }
    if (opts.crf != null) { crf = opts.crf }
    if (opts.preset != null) { preset = opts.preset }
    if (opts.audio != null) { audio = opts.audio }

    var args = "-c:v libx264 -preset " + preset + " -crf " + toString(crf)
    args = args + " -c:a " + audio + " -movflags +faststart"
    if (opts.resolution != null) { args = args + " -vf scale=" + opts.resolution }

    return _ffmpegConvert(input, output, args, true)
}

/// Convert HEVC (H.265) to H.264 MP4
/// @param input string — Input file
/// @param output string|null — Output MP4 path
/// @param opts object|null — {quality, preset, crf, audio}
/// @returns object
exports.hevcToMp4 = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "mp4") }
    if (opts == null) { opts = {} }

    var crf = 20
    var preset = "medium"
    var audio = "aac"

    if (opts.quality == "low") { crf = 28; preset = "fast" }
    if (opts.quality == "medium") { crf = 23; preset = "medium" }
    if (opts.quality == "high") { crf = 18; preset = "slow" }
    if (opts.crf != null) { crf = opts.crf }
    if (opts.preset != null) { preset = opts.preset }
    if (opts.audio != null) { audio = opts.audio }

    var args = "-c:v libx264 -preset " + preset + " -crf " + toString(crf)
    args = args + " -c:a " + audio + " -movflags +faststart"

    return _ffmpegConvert(input, output, args, true)
}

// ============================================================
// General Video Format Conversions
// ============================================================

/// Convert any video to MP4 (H.264/AAC)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {crf, preset, audio, resolution, fps, bitrate}
/// @returns object
exports.toMp4 = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "mp4") }
    if (opts == null) { opts = {} }

    var args = "-c:v libx264 -preset " + (opts.preset || "medium") + " -crf " + toString(opts.crf || 23)
    args = args + " -c:a aac -movflags +faststart"
    if (opts.resolution != null) { args = args + " -vf scale=" + opts.resolution }
    if (opts.fps != null) { args = args + " -r " + toString(opts.fps) }
    if (opts.bitrate != null) { args = args + " -b:v " + opts.bitrate }

    return _ffmpegConvert(input, output, args, true)
}

/// Convert any video to MOV (ProRes or H.264)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {codec: "prores"|"h264", profile: number, quality}
/// @returns object
exports.toMov = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "mov") }
    if (opts == null) { opts = {} }

    var codec = opts.codec || "h264"
    var args = ""

    if (codec == "prores") {
        var profile = opts.profile || 2
        args = "-c:v prores_ks -profile:v " + toString(profile) + " -c:a pcm_s16le"
    } else {
        args = "-c:v libx264 -preset " + (opts.preset || "medium") + " -crf " + toString(opts.crf || 18)
        args = args + " -c:a aac -movflags +faststart"
    }

    return _ffmpegConvert(input, output, args, true)
}

/// Convert any video to WebM (VP9/Opus)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {crf, bitrate, quality}
/// @returns object
exports.toWebm = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "webm") }
    if (opts == null) { opts = {} }

    var crf = opts.crf || 30
    var args = "-c:v libvpx-vp9 -crf " + toString(crf) + " -b:v 0 -c:a libopus"
    if (opts.bitrate != null) { args = "-c:v libvpx-vp9 -b:v " + opts.bitrate + " -c:a libopus" }

    return _ffmpegConvert(input, output, args, true)
}

/// Convert any video to AVI (MPEG-4/MP3)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {quality, bitrate}
/// @returns object
exports.toAvi = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "avi") }
    if (opts == null) { opts = {} }

    var args = "-c:v mpeg4 -q:v " + toString(opts.quality || 4) + " -c:a libmp3lame -q:a 2"

    return _ffmpegConvert(input, output, args, true)
}

/// Convert any video to MKV (H.264/AAC)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {crf, preset, codec}
/// @returns object
exports.toMkv = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "mkv") }
    if (opts == null) { opts = {} }

    var codec = opts.codec || "h264"
    var args = ""
    if (codec == "hevc" || codec == "h265") {
        args = "-c:v libx265 -crf " + toString(opts.crf || 28) + " -c:a aac"
    } else {
        args = "-c:v libx264 -preset " + (opts.preset || "medium") + " -crf " + toString(opts.crf || 23) + " -c:a aac"
    }

    return _ffmpegConvert(input, output, args, true)
}

/// Convert any video to GIF (animated)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {fps, width, start, duration}
/// @returns object
exports.toGif = func(input, output, opts) {
    if (output == null) { output = _utils.replaceExt(input, "gif") }
    if (opts == null) { opts = {} }

    var fps = opts.fps || 15
    var width = opts.width || 480

    var filters = "fps=" + toString(fps) + ",scale=" + toString(width) + ":-1:flags=lanczos"
    var args = "-vf \"" + filters + "\" -loop 0"
    if (opts.start != null) { args = "-ss " + toString(opts.start) + " " + args }
    if (opts.duration != null) { args = "-t " + toString(opts.duration) + " " + args }

    return _ffmpegConvert(input, output, args, true)
}

/// Convert to H.265/HEVC (efficient compression)
/// @param input string — Input video file
/// @param output string|null — Output path
/// @param opts object|null — {crf, preset, container}
/// @returns object
exports.toHevc = func(input, output, opts) {
    if (opts == null) { opts = {} }
    var container = opts.container || "mp4"
    if (output == null) { output = _utils.replaceExt(input, container) }

    var args = "-c:v libx265 -crf " + toString(opts.crf || 28) + " -preset " + (opts.preset || "medium")
    args = args + " -c:a aac -tag:v hvc1"

    return _ffmpegConvert(input, output, args, true)
}

// ============================================================
// Video Operations (trim, resize, extract, merge)
// ============================================================

/// Trim a video
/// @param input string — Input file
/// @param output string — Output file
/// @param start number — Start time in seconds
/// @param duration number — Duration in seconds
/// @returns object
exports.trim = func(input, output, start, duration) {
    var args = "-ss " + toString(start) + " -t " + toString(duration) + " -c copy"
    return _ffmpegConvert(input, output, args, true)
}

/// Extract audio from video
/// @param input string — Input video
/// @param output string|null — Output audio path
/// @param format string|null — Audio format: "mp3", "aac", "wav", "flac" (default "mp3")
/// @returns object
exports.extractAudio = func(input, output, format) {
    if (format == null) { format = "mp3" }
    if (output == null) { output = _utils.replaceExt(input, format) }

    var args = "-vn"
    if (format == "mp3") { args = args + " -c:a libmp3lame -q:a 2" }
    if (format == "aac") { args = args + " -c:a aac -b:a 192k" }
    if (format == "wav") { args = args + " -c:a pcm_s16le" }
    if (format == "flac") { args = args + " -c:a flac" }
    if (format == "ogg") { args = args + " -c:a libvorbis -q:a 5" }

    return _ffmpegConvert(input, output, args, true)
}

/// Resize video
/// @param input string — Input video
/// @param output string — Output video
/// @param width number — Target width
/// @param height number — Target height (-1 for auto aspect)
/// @returns object
exports.resize = func(input, output, width, height) {
    if (height == null) { height = -2 }
    var args = "-vf scale=" + toString(width) + ":" + toString(height) + " -c:a copy"
    return _ffmpegConvert(input, output, args, true)
}

/// Change video frame rate
/// @param input string — Input video
/// @param output string — Output video
/// @param fps number — Target FPS
/// @returns object
exports.changeFps = func(input, output, fps) {
    var args = "-r " + toString(fps) + " -c:a copy"
    return _ffmpegConvert(input, output, args, true)
}

/// Extract a single frame as image
/// @param input string — Input video
/// @param output string — Output image (e.g. "frame.png")
/// @param timestamp number — Time in seconds
/// @returns object
exports.extractFrame = func(input, output, timestamp) {
    if (timestamp == null) { timestamp = 0 }
    var args = "-ss " + toString(timestamp) + " -vframes 1"
    return _ffmpegConvert(input, output, args, true)
}

/// Remove audio from video
/// @param input string — Input video
/// @param output string — Output video
/// @returns object
exports.removeAudio = func(input, output) {
    var args = "-an -c:v copy"
    return _ffmpegConvert(input, output, args, true)
}

/// Add audio to video
/// @param video string — Input video
/// @param audio string — Input audio
/// @param output string — Output video
/// @returns object
exports.addAudio = func(video, audio, output) {
    var ffmpeg = _utils.findTool("ffmpeg")
    if (ffmpeg == null) { throw "convert.video: FFmpeg not found." }
    var cmd = _utils.quote(ffmpeg) + " -y -i " + _utils.quote(video) + " -i " + _utils.quote(audio)
    cmd = cmd + " -c:v copy -c:a aac -shortest " + _utils.quote(output) + " 2>&1"
    var result = _utils.run(cmd)
    return { success: result.exitCode == 0, exitCode: result.exitCode, output: result.stdout }
}

/// Concatenate multiple videos
/// @param files array — Array of input file paths
/// @param output string — Output file path
/// @returns object
exports.concat = func(files, output) {
    var ffmpeg = _utils.findTool("ffmpeg")
    if (ffmpeg == null) { throw "convert.video: FFmpeg not found." }

    // Write concat list to temp file
    var listContent = ""
    foreach (f in files) {
        listContent = listContent + "file '" + f + "'\n"
    }
    var listFile = output + ".concat.txt"
    file.write(listFile, listContent)

    var cmd = _utils.quote(ffmpeg) + " -y -f concat -safe 0 -i " + _utils.quote(listFile)
    cmd = cmd + " -c copy " + _utils.quote(output) + " 2>&1"
    var result = _utils.run(cmd)

    // Clean up temp file
    try { file.remove(listFile) } catch (e) {}

    return { success: result.exitCode == 0, exitCode: result.exitCode, output: result.stdout }
}

/// Compress video (reduce file size)
/// @param input string — Input video
/// @param output string — Output video
/// @param opts object|null — {targetSize: "50%", crf, maxBitrate}
/// @returns object
exports.compress = func(input, output, opts) {
    if (opts == null) { opts = {} }
    var crf = opts.crf || 28
    var args = "-c:v libx264 -crf " + toString(crf) + " -preset slow -c:a aac -b:a 128k"
    if (opts.maxBitrate != null) {
        args = args + " -maxrate " + opts.maxBitrate + " -bufsize " + opts.maxBitrate
    }
    return _ffmpegConvert(input, output, args, true)
}

/// Get video info
/// @param input string — Video file
/// @returns object — {codec, resolution, duration, fps, bitrate, audioCodec}
exports.info = func(input) {
    _utils.validateInput(input)
    var probeData = _utils.probe(input)
    if (probeData == null) { return null }

    var info = {
        file: input,
        duration: null,
        bitrate: null,
        codec: null,
        audioCodec: null,
        width: null,
        height: null,
        fps: null
    }

    if (probeData.format != null) {
        info.duration = toNumber(probeData.format.duration || "0")
        info.bitrate = toNumber(probeData.format.bit_rate || "0")
    }

    if (probeData.streams != null) {
        foreach (s in probeData.streams) {
            if (s.codec_type == "video" && info.codec == null) {
                info.codec = s.codec_name
                info.width = s.width
                info.height = s.height
                if (s.r_frame_rate != null) {
                    var parts = string.split(s.r_frame_rate, "/")
                    if (length(parts) == 2) {
                        info.fps = toNumber(parts[0]) / toNumber(parts[1])
                    }
                }
            }
            if (s.codec_type == "audio" && info.audioCodec == null) {
                info.audioCodec = s.codec_name
            }
        }
    }

    return info
}
