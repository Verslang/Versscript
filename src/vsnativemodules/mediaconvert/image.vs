// ================================================================
// Convert Module — Image Conversions
// PNG, JPG, WebP, BMP, TIFF, SVG, ICO, GIF conversions
// Uses FFmpeg for raster conversions (widely available)
// ================================================================

<settings: commentMode=javascript>

var _utils = require("./utils")

// ============================================================
// Core image conversion via FFmpeg
// ============================================================

var _convertImage = func(input, output, args) {
    var ffmpeg = _utils.findTool("ffmpeg")
    if (ffmpeg == null) { throw "convert.image: FFmpeg not found. Install FFmpeg." }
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

/// Convert image to PNG
/// @param input string — Input image file
/// @param output string|null — Output path
/// @returns object
exports.toPng = func(input, output) {
    if (output == null) { output = _utils.replaceExt(input, "png") }
    return _convertImage(input, output, null)
}

/// Convert image to JPEG
/// @param input string — Input image file
/// @param output string|null — Output path
/// @param quality number|null — JPEG quality 1-31 (lower = better, default 2)
/// @returns object
exports.toJpg = func(input, output, quality) {
    if (output == null) { output = _utils.replaceExt(input, "jpg") }
    if (quality == null) { quality = 2 }
    return _convertImage(input, output, "-q:v " + toString(quality))
}

/// Convert image to WebP
/// @param input string — Input image file
/// @param output string|null — Output path
/// @param quality number|null — WebP quality 0-100 (default 80)
/// @returns object
exports.toWebp = func(input, output, quality) {
    if (output == null) { output = _utils.replaceExt(input, "webp") }
    if (quality == null) { quality = 80 }
    return _convertImage(input, output, "-quality " + toString(quality))
}

/// Convert image to BMP
/// @param input string — Input image file
/// @param output string|null — Output path
/// @returns object
exports.toBmp = func(input, output) {
    if (output == null) { output = _utils.replaceExt(input, "bmp") }
    return _convertImage(input, output, null)
}

/// Convert image to TIFF
/// @param input string — Input image file
/// @param output string|null — Output path
/// @returns object
exports.toTiff = func(input, output) {
    if (output == null) { output = _utils.replaceExt(input, "tiff") }
    return _convertImage(input, output, null)
}

/// Convert image to ICO (favicon)
/// @param input string — Input image (should be square)
/// @param output string|null — Output path
/// @param size number|null — Icon size (default 64)
/// @returns object
exports.toIco = func(input, output, size) {
    if (output == null) { output = _utils.replaceExt(input, "ico") }
    if (size == null) { size = 64 }
    return _convertImage(input, output, "-vf scale=" + toString(size) + ":" + toString(size))
}

/// Convert image to GIF (single frame)
/// @param input string — Input image file
/// @param output string|null — Output path
/// @returns object
exports.toGif = func(input, output) {
    if (output == null) { output = _utils.replaceExt(input, "gif") }
    return _convertImage(input, output, null)
}

/// Convert image to AVIF
/// @param input string — Input image file
/// @param output string|null — Output path
/// @param quality number|null — Quality (default 30, lower = better)
/// @returns object
exports.toAvif = func(input, output, quality) {
    if (output == null) { output = _utils.replaceExt(input, "avif") }
    if (quality == null) { quality = 30 }
    return _convertImage(input, output, "-c:v libaom-av1 -crf " + toString(quality) + " -still-picture 1")
}

// ============================================================
// Image Operations
// ============================================================

/// Resize image
/// @param input string — Input image
/// @param output string — Output image
/// @param width number — Target width
/// @param height number|null — Target height (-1 for auto)
/// @returns object
exports.resize = func(input, output, width, height) {
    if (height == null) { height = -1 }
    return _convertImage(input, output, "-vf scale=" + toString(width) + ":" + toString(height))
}

/// Crop image
/// @param input string — Input image
/// @param output string — Output image
/// @param width number — Crop width
/// @param height number — Crop height
/// @param x number|null — X offset (default center)
/// @param y number|null — Y offset (default center)
/// @returns object
exports.crop = func(input, output, width, height, x, y) {
    var filter = "crop=" + toString(width) + ":" + toString(height)
    if (x != null && y != null) {
        filter = filter + ":" + toString(x) + ":" + toString(y)
    }
    return _convertImage(input, output, "-vf " + filter)
}

/// Rotate image
/// @param input string — Input image
/// @param output string — Output image
/// @param degrees number — 90, 180, 270
/// @returns object
exports.rotate = func(input, output, degrees) {
    var filter = ""
    if (degrees == 90) { filter = "transpose=1" }
    if (degrees == 180) { filter = "transpose=1,transpose=1" }
    if (degrees == 270) { filter = "transpose=2" }
    if (length(filter) == 0) { throw "convert.image: Rotation must be 90, 180, or 270 degrees" }
    return _convertImage(input, output, "-vf " + filter)
}

/// Flip image
/// @param input string — Input image
/// @param output string — Output image
/// @param direction string — "horizontal" or "vertical"
/// @returns object
exports.flip = func(input, output, direction) {
    var filter = "vflip"
    if (direction == "horizontal") { filter = "hflip" }
    return _convertImage(input, output, "-vf " + filter)
}

/// Get image info
/// @param input string — Image file
/// @returns object — {width, height, format}
exports.info = func(input) {
    _utils.validateInput(input)
    var res = _utils.getResolution(input)
    return {
        file: input,
        width: res != null ? res.width : null,
        height: res != null ? res.height : null,
        format: _utils.getExt(input)
    }
}
