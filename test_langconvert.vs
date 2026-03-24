// Test: Language Converter Module
<settings: commentMode=javascript>

Permissions: file.read file.write

import module:langconvert

// ============================================================
// Test 1: Java → JavaScript
// ============================================================
print("=== Test 1: Java -> JavaScript ===")

var javaCode = "public class Calculator {\n    private int result;\n\n    public Calculator() {\n        this.result = 0;\n    }\n\n    public int add(int a, int b) {\n        return a + b;\n    }\n\n    public static void main(String[] args) {\n        Calculator calc = new Calculator();\n        int sum = calc.add(5, 3);\n        System.out.println(sum);\n    }\n}"

var jsResult = langconvert.convert(javaCode, "java", "javascript")
print(jsResult)
print("")

// ============================================================
// Test 2: Python → JavaScript
// ============================================================
print("=== Test 2: Python -> JavaScript ===")

var pyCode = "def greet(name):\n    if name == None:\n        return \"Hello, World!\"\n    else:\n        return \"Hello, \" + name\n\nfor i in range(5):\n    print(greet(\"User\" + str(i)))\n\nclass Animal:\n    def __init__(self, name):\n        self.name = name\n\n    def speak(self):\n        return self.name + \" makes a sound\""

var jsResult2 = langconvert.convert(pyCode, "python", "javascript")
print(jsResult2)
print("")

// ============================================================
// Test 3: JavaScript → Python
// ============================================================
print("=== Test 3: JavaScript -> Python ===")

var jsCode = "function fibonacci(n) {\n    if (n <= 1) {\n        return n;\n    }\n    return fibonacci(n - 1) + fibonacci(n - 2);\n}\n\nfor (let i = 0; i < 10; i++) {\n    console.log(fibonacci(i));\n}"

var pyResult = langconvert.convert(jsCode, "javascript", "python")
print(pyResult)
print("")

// ============================================================
// Test 4: C++ → JavaScript
// ============================================================
print("=== Test 4: C++ -> JavaScript ===")

var cppCode = "#include <iostream>\n#include <string>\n\nusing namespace std;\n\nint factorial(int n) {\n    if (n <= 1) return 1;\n    return n * factorial(n - 1);\n}\n\nint main() {\n    string name = \"World\";\n    cout << \"Hello, \" << name << endl;\n    int result = factorial(5);\n    cout << result << endl;\n    return 0;\n}"

var jsResult3 = langconvert.convert(cppCode, "cpp", "javascript")
print(jsResult3)
print("")

// ============================================================
// Test 5: Language Detection
// ============================================================
print("=== Test 5: Language Detection ===")
print("Java code detected as: " + langconvert.detectLang(javaCode))
print("Python code detected as: " + langconvert.detectLang(pyCode))
print("C++ code detected as: " + langconvert.detectLang(cppCode))
print("")

// ============================================================
// Test 6: Two-hop conversion (Java → Python via JS)
// ============================================================
print("=== Test 6: Java -> Python (two-hop) ===")
var javaToPy = langconvert.convert(javaCode, "java", "python")
print(javaToPy)
print("")

print("All language converter tests completed!")
