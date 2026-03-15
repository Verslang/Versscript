<settings: commentMode=javascript>
// Project 48: Crypto Wallet Simulator
import crypto
import json
import module:file
import module:string -as str
import math
import time

var walletFile = "wallet.json"
var wallet = null

func generateWallet(name) {
    var privateKey = crypto.randomHex(32)
    var publicKey = crypto.sha256(privateKey)
    var address = "0x" + str.substring(crypto.sha256(publicKey), 0, 40)

    return {
        name: name,
        address: address,
        publicKey: publicKey,
        privateKeyHash: crypto.sha256(privateKey + "salt"),
        balance: 100.0,  // Start with 100 coins
        transactions: [],
        created: time.format(time.now(), "YYYY-MM-DD HH:mm:ss"),
        nonce: 0
    }
}

func saveWallet() {
    var safeWallet = {
        name: wallet.name,
        address: wallet.address,
        publicKey: wallet.publicKey,
        balance: wallet.balance,
        transactions: wallet.transactions,
        created: wallet.created,
        nonce: wallet.nonce
    }
    file.write(walletFile, json.stringify(safeWallet, 2))
}

func loadWallet() {
    if (file.exists(walletFile)) {
        wallet = json.parse(file.read(walletFile))
        return true
    }
    return false
}

func createTransaction(to, amount, fee) {
    var tx = {
        hash: crypto.sha256(wallet.address + to + toString(amount) + toString(wallet.nonce)),
        from: wallet.address,
        to: to,
        amount: amount,
        fee: fee,
        nonce: wallet.nonce,
        timestamp: time.format(time.now(), "YYYY-MM-DD HH:mm:ss"),
        status: "confirmed"
    }
    wallet.nonce = wallet.nonce + 1
    return tx
}

func send(toAddress, amount) {
    var fee = math.round(amount * 0.01 * 100) / 100  // 1% fee
    var total = amount + fee

    if (total > wallet.balance) {
        println("  Insufficient balance! Need " + toString(total) + ", have " + toString(wallet.balance))
        return false
    }

    var tx = createTransaction(toAddress, amount, fee)
    wallet.balance = math.round((wallet.balance - total) * 100) / 100
    wallet.transactions = wallet.transactions.concat([tx])
    saveWallet()

    println("  ✔ Transaction confirmed!")
    println("  Hash:    " + tx.hash)
    println("  Amount:  " + toString(amount) + " VRS")
    println("  Fee:     " + toString(fee) + " VRS")
    println("  Balance: " + toString(wallet.balance) + " VRS")
    return true
}

func receive(fromAddress, amount) {
    var tx = {
        hash: crypto.sha256(fromAddress + wallet.address + toString(amount) + toString(time.now())),
        from: fromAddress,
        to: wallet.address,
        amount: amount,
        fee: 0,
        nonce: 0,
        timestamp: time.format(time.now(), "YYYY-MM-DD HH:mm:ss"),
        status: "confirmed"
    }
    wallet.balance = math.round((wallet.balance + amount) * 100) / 100
    wallet.transactions = wallet.transactions.concat([tx])
    saveWallet()

    println("  ✔ Received " + toString(amount) + " VRS from " + str.substring(fromAddress, 0, 10) + "...")
}

func signMessage(message) {
    return crypto.sha256(message + wallet.publicKey)
}

func verifySignature(message, signature, publicKey) {
    return crypto.sha256(message + publicKey) == signature
}

println("╔═══════════════════════════════╗")
println("║     Crypto Wallet (VRS)       ║")
println("╚═══════════════════════════════╝")
println("")

if (!loadWallet()) {
    var name = prompt("Create wallet - Enter name: ")
    wallet = generateWallet(name)
    saveWallet()
    println("Wallet created! Address: " + wallet.address)
    println("Starting balance: 100.0 VRS")
} else {
    println("Wallet loaded: " + wallet.name)
    println("Address: " + wallet.address)
    println("Balance: " + toString(wallet.balance) + " VRS")
}

println("")

forever {
    var input = prompt("wallet> ")
    if (input == "exit") { break }

    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "balance") {
        println("  Balance: " + toString(wallet.balance) + " VRS")
        println("  Address: " + wallet.address)
    }
    else if (cmd == "send") {
        var to = prompt("Recipient address: ")
        var amount = toNumber(prompt("Amount (VRS): "))
        send(to, amount)
    }
    else if (cmd == "receive") {
        // Simulate receiving
        var from = "0x" + str.substring(crypto.randomHex(20), 0, 40)
        var amount = toNumber(prompt("Amount to receive: "))
        receive(from, amount)
    }
    else if (cmd == "history") {
        if (length(wallet.transactions) == 0) {
            println("  No transactions yet.")
            continue
        }
        println("\n  Transaction History:")
        println("  " + string.padEnd("Time", 22) + string.padEnd("Type", 8) + string.padEnd("Amount", 12) + "Hash")
        println("  " + str.repeat("─", 70))
        foreach (tx in wallet.transactions) {
            var type = tx.from == wallet.address ? "SENT" : "RECV"
            var hash = str.substring(tx.hash, 0, 16) + "..."
            println("  " + string.padEnd(tx.timestamp, 22) + string.padEnd(type, 8) + string.padEnd(toString(tx.amount) + " VRS", 12) + hash)
        }
    }
    else if (cmd == "sign") {
        var message = prompt("Message to sign: ")
        var sig = signMessage(message)
        println("  Signature: " + sig)
    }
    else if (cmd == "verify") {
        var message = prompt("Message: ")
        var sig = prompt("Signature: ")
        var pubKey = prompt("Public key (or 'mine'): ")
        if (pubKey == "mine") { pubKey = wallet.publicKey }
        var valid = verifySignature(message, sig, pubKey)
        println("  Verification: " + (valid ? "✔ Valid" : "✖ Invalid"))
    }
    else if (cmd == "address") {
        println("  Your address: " + wallet.address)
        println("  (share this to receive VRS)")
    }
    else if (cmd == "export") {
        println(json.stringify({
            address: wallet.address,
            publicKey: wallet.publicKey,
            balance: wallet.balance,
            transactions: length(wallet.transactions)
        }, 2))
    }
    else if (cmd == "help") {
        println("  balance    Show wallet balance")
        println("  send       Send VRS to an address")
        println("  receive    Simulate receiving VRS")
        println("  history    Transaction history")
        println("  sign       Sign a message")
        println("  verify     Verify a signature")
        println("  address    Show your address")
        println("  export     Export wallet info")
    }
}
