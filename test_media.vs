// Test media module - probe and transcode a MOV file
<settings: commentMode=javascript>

var testFile = "D:\\01. Leonard\\Downloads\\Skibidi blip\\IMG_2825.mov"
print("Probing: " + testFile)
var info = media.probe(testFile)
print("Info: " + json.stringify(info))

print("")
print("Transcoding to H.264...")
var outFile = "D:\\01. Leonard\\Downloads\\Skibidi blip\\IMG_2825-h264.mp4"
var result = media.transcode(testFile, outFile)
print("Result: " + json.stringify(result))
