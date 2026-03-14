// Calculator - GUI version
// A graphical calculator using the window module

<settings:
  CommentMode: "double-slash"
  StrictMode: true
>

import window

var win = window.create({
    title: "Versscript Calculator",
    width: 380,
    height: 550,
    mode: "html"
})

var calcHtml = "<!DOCTYPE html>
<html>
<head>
<meta charset='utf-8'>
<title>Calculator</title>
<style>
* { margin: 0; padding: 0; box-sizing: border-box; }
body {
    font-family: 'Segoe UI', system-ui, sans-serif;
    background: #1a1a2e;
    display: flex;
    justify-content: center;
    align-items: center;
    min-height: 100vh;
}
.calculator {
    background: #16213e;
    border-radius: 16px;
    padding: 24px;
    box-shadow: 0 8px 32px rgba(0,0,0,0.4);
    width: 340px;
}
.display {
    background: #0f3460;
    border-radius: 12px;
    padding: 20px;
    margin-bottom: 20px;
    text-align: right;
    min-height: 80px;
    display: flex;
    flex-direction: column;
    justify-content: flex-end;
}
.display .expression {
    color: #7f8c8d;
    font-size: 14px;
    min-height: 20px;
}
.display .result {
    color: #e94560;
    font-size: 36px;
    font-weight: bold;
    word-break: break-all;
}
.buttons {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 10px;
}
button {
    padding: 18px;
    font-size: 20px;
    border: none;
    border-radius: 12px;
    cursor: pointer;
    transition: all 0.15s;
    font-weight: 500;
}
button:hover { transform: translateY(-2px); box-shadow: 0 4px 12px rgba(0,0,0,0.3); }
button:active { transform: translateY(0); }
.num { background: #1a1a2e; color: #ecf0f1; }
.num:hover { background: #2c3e50; }
.op { background: #e94560; color: white; }
.op:hover { background: #c0392b; }
.func { background: #533483; color: white; }
.func:hover { background: #6c3fa0; }
.equal { background: #e94560; color: white; grid-column: span 2; }
.equal:hover { background: #c0392b; }
.zero { grid-column: span 2; }
</style>
</head>
<body>
<div class='calculator'>
    <div class='display'>
        <div class='expression' id='expression'></div>
        <div class='result' id='display'>0</div>
    </div>
    <div class='buttons'>
        <button class='func' onclick='clearAll()'>C</button>
        <button class='func' onclick='toggleSign()'>+/-</button>
        <button class='func' onclick='percent()'>%</button>
        <button class='op' onclick='setOp(\"/\")'>/</button>
        <button class='num' onclick='appendNum(\"7\")'>7</button>
        <button class='num' onclick='appendNum(\"8\")'>8</button>
        <button class='num' onclick='appendNum(\"9\")'>9</button>
        <button class='op' onclick='setOp(\"*\")'>x</button>
        <button class='num' onclick='appendNum(\"4\")'>4</button>
        <button class='num' onclick='appendNum(\"5\")'>5</button>
        <button class='num' onclick='appendNum(\"6\")'>6</button>
        <button class='op' onclick='setOp(\"-\")'>-</button>
        <button class='num' onclick='appendNum(\"1\")'>1</button>
        <button class='num' onclick='appendNum(\"2\")'>2</button>
        <button class='num' onclick='appendNum(\"3\")'>3</button>
        <button class='op' onclick='setOp(\"+\")'>+</button>
        <button class='num zero' onclick='appendNum(\"0\")'>0</button>
        <button class='num' onclick='appendDot()'>.</button>
        <button class='equal' onclick='calculate()'>=</button>
    </div>
</div>
<script>
let current = '0';
let previous = '';
let operator = '';
let resetNext = false;

function updateDisplay() {
    document.getElementById('display').textContent = current;
    document.getElementById('expression').textContent = previous ? previous + ' ' + operator : '';
}

function appendNum(n) {
    if (resetNext) { current = ''; resetNext = false; }
    if (current === '0' && n !== '.') current = '';
    current += n;
    updateDisplay();
}

function appendDot() {
    if (resetNext) { current = '0'; resetNext = false; }
    if (!current.includes('.')) current += '.';
    updateDisplay();
}

function setOp(op) {
    if (previous && operator && !resetNext) calculate();
    previous = current;
    operator = op;
    resetNext = true;
    updateDisplay();
}

function calculate() {
    if (!previous || !operator) return;
    let a = parseFloat(previous);
    let b = parseFloat(current);
    let result;
    switch(operator) {
        case '+': result = a + b; break;
        case '-': result = a - b; break;
        case '*': result = a * b; break;
        case '/': result = b !== 0 ? a / b : 'Error'; break;
    }
    current = result.toString();
    previous = '';
    operator = '';
    resetNext = true;
    updateDisplay();
}

function clearAll() {
    current = '0'; previous = ''; operator = ''; resetNext = false;
    updateDisplay();
}

function toggleSign() {
    current = (parseFloat(current) * -1).toString();
    updateDisplay();
}

function percent() {
    current = (parseFloat(current) / 100).toString();
    updateDisplay();
}

document.addEventListener('keydown', function(e) {
    if (e.key >= '0' && e.key <= '9') appendNum(e.key);
    else if (e.key === '.') appendDot();
    else if (e.key === '+') setOp('+');
    else if (e.key === '-') setOp('-');
    else if (e.key === '*') setOp('*');
    else if (e.key === '/') { e.preventDefault(); setOp('/'); }
    else if (e.key === 'Enter' || e.key === '=') calculate();
    else if (e.key === 'Escape' || e.key === 'c') clearAll();
    else if (e.key === 'Backspace') {
        current = current.slice(0, -1) || '0';
        updateDisplay();
    }
});
</script>
</body>
</html>"

win.setHtml(calcHtml)
win.show()

println("Calculator window closed.")
