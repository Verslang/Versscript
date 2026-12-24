# '#' comments work without configuration (auto comment mode) but warn.
# expect-error: '#' comments used without a commentMode
# expect-output: 8
let x = 3   # trailing comment
println(x + 5)
