// ================================================================
// Convert Module — Utilities
// Shared helpers for all conversion sub-modules
// ================================================================

<settings: commentMode=javascript>

import module:process
import module:os
import module:file
import module:json

// ============================================================
// FFmpeg / tool discovery
// ============================================================

var _toolPaths = {}

/// Find an executable on PATH or common install locations
/// @param name string — Tool name (e.g. "ffmpeg", "magick")
/// @returns string|null — Full path or null
exports.findTool = func(name) {
    if (_toolPaths[name] != null) { return _toolPaths[name] }

    var platform = os.platform()
    var cmd = ""

    if (platform == "windows") {
        cmd = "where " + name + " 2>nul"
    } else {
        cmd = "which " + name + " 2>/dev/null"
    }

    var result = process.execCapture(cmd)
    if (result != null && result.exitCode == 0) {
        var path = string.trim(result.stdout)
        // Take first line if multiple results
        var lines = string.split(path, "\n")
        path = string.trim(lines[0])
        if (length(path) > 0) {
            _toolPaths[name] = path
            return path
        }
    }

    // Check common locations on Windows
    if (platform == "windows") {
        var commonPaths = [
            "C:\\ffmpeg\\bin\\" + name + ".exe",
            "C:\\Program Files\\ffmpeg\\bin\\" + name + ".exe",
            os.home() + "\\ffmpeg\\bin\\" + name + ".exe",
            os.home() + "\\scoop\\shims\\" + name + ".exe"
        ]
        foreach (p in commonPaths) {
            if (file.exists(p)) {
                _toolPaths[name] = p
                return p
            }
        }
    }

    return null
}

/// Check if a required tool is available
/// @param name string — Tool name
/// @returns boolean
exports.hasTool = func(name) {
    return exports.findTool(name) != null
}

/// Run a command, returning {stdout, exitCode}
/// @param cmd string — Command to execute
/// @returns object — {stdout: string, exitCode: number}
exports.run = func(cmd) {
    var result = process.execCapture(cmd)
    if (result == null) {
        return { stdout: "", exitCode: -1 }
    }
    return result
}

/// Run a command silently, return only exit code
/// @param cmd string — Command to execute
/// @returns number — Exit code (0 = success)
exports.runSilent = func(cmd) {
    return process.run(cmd)
}

/// Quote a file path for shell usage
/// @param path string — File path
/// @returns string — Quoted path
exports.quote = func(path) {
    return "\"" + path + "\""
}

/// Get file extension (lowercase, without dot)
/// @param path string — File path
/// @returns string
exports.getExt = func(path) {
    var ext = file.ext(path)
    if (length(ext) > 0 && string.charAt(ext, 0) == ".") {
        ext = string.substring(ext, 1)
    }
    return string.lower(ext)
}

/// Build output path: replace extension
/// @param inputPath string — Input file path
/// @param newExt string — New extension (without dot)
/// @returns string
exports.replaceExt = func(inputPath, newExt) {
    var dir = ""
    var base = inputPath
    var lastSlash = string.lastIndexOf(inputPath, "/")
    var lastBack = string.lastIndexOf(inputPath, "\\")
    var sep = lastSlash
    if (lastBack > sep) { sep = lastBack }
    if (sep >= 0) {
        dir = string.substring(inputPath, 0, sep + 1)
        base = string.substring(inputPath, sep + 1)
    }
    var dotPos = string.lastIndexOf(base, ".")
    if (dotPos >= 0) {
        base = string.substring(base, 0, dotPos)
    }
    return dir + base + "." + newExt
}

/// Validate that an input file exists
/// @param path string — File path
/// @throws Error if file doesn't exist
exports.validateInput = func(path) {
    if (!file.exists(path)) {
        throw "convert: Input file not found: " + path
    }
}

/// Parse ffprobe JSON output for media info
/// @param path string — Media file path
/// @returns object|null — Parsed probe data
exports.probe = func(path) {
    var ffprobe = exports.findTool("ffprobe")
    if (ffprobe == null) { throw "convert: ffprobe not found. Install FFmpeg." }
    var cmd = exports.quote(ffprobe) + " -v quiet -print_format json -show_format -show_streams " + exports.quote(path)
    var result = exports.run(cmd)
    if (result.exitCode != 0) { return null }
    try {
        return json.parse(result.stdout)
    } catch (e) {
        return null
    }
}

/// Get video codec from a file
/// @param path string — Media file path
/// @returns string|null — Codec name (e.g. "h264", "hevc")
exports.getVideoCodec = func(path) {
    var info = exports.probe(path)
    if (info == null) { return null }
    var streams = info.streams
    if (streams == null) { return null }
    foreach (s in streams) {
        if (s.codec_type == "video") {
            return s.codec_name
        }
    }
    return null
}

/// Get audio codec from a file
/// @param path string — Media file path
/// @returns string|null
exports.getAudioCodec = func(path) {
    var info = exports.probe(path)
    if (info == null) { return null }
    var streams = info.streams
    if (streams == null) { return null }
    foreach (s in streams) {
        if (s.codec_type == "audio") {
            return s.codec_name
        }
    }
    return null
}

/// Get media duration in seconds
/// @param path string — Media file path
/// @returns number|null
exports.getDuration = func(path) {
    var info = exports.probe(path)
    if (info == null) { return null }
    if (info.format != null && info.format.duration != null) {
        return toNumber(info.format.duration)
    }
    return null
}

/// Get resolution as {width, height}
/// @param path string — Media file path  
/// @returns object|null — {width: number, height: number}
exports.getResolution = func(path) {
    var info = exports.probe(path)
    if (info == null) { return null }
    var streams = info.streams
    if (streams == null) { return null }
    foreach (s in streams) {
        if (s.codec_type == "video") {
            return { width: s.width, height: s.height }
        }
    }
    return null
}
