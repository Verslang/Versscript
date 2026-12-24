<settings: commentMode=javascript, maxIterations=1000>
// expect-exit: 1
// expect-error: Infinite loop detected (exceeded 1000
let i = 0
while (true) { i++ }
