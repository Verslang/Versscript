<settings: commentMode=javascript>
var line = "    public int add(int a, int b) {"
var trimmed = "public int add(int a, int b) {"
var pattern = "^(public|private|protected)\\s+(static\\s+)?\\w+\\s+\\w+\\s*\\("
print("Test: " + toString(regex.test(trimmed, pattern)))

var rep = regex.replace(trimmed, "^(public|private|protected)\\s+(static\\s+)?\\w+\\s+(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$3($4) {")
print("Replace: " + rep)
