<settings: commentMode=javascript>
// Project 22: Contact Book
import file
import json
import string as str

var dbPath = "contacts.json"

func load() {
    if (file.exists(dbPath)) { return json.parse(file.read(dbPath)) }
    return []
}

func save(contacts) {
    file.write(dbPath, json.stringify(contacts, 2))
}

func addContact(contacts) {
    var contact = {
        name: prompt("Name: "),
        phone: prompt("Phone: "),
        email: prompt("Email: "),
        category: prompt("Category (friend/family/work): ")
    }
    contacts = contacts.concat([contact])
    save(contacts)
    println("Contact added!")
    return contacts
}

func listContacts(contacts) {
    if (length(contacts) == 0) { println("No contacts."); return null }
    println("")
    println(string.padEnd("Name", 20) + string.padEnd("Phone", 16) + string.padEnd("Email", 25) + "Category")
    println(str.repeat("-", 75))
    foreach (c in contacts) {
        println(string.padEnd(c.name, 20) + string.padEnd(c.phone, 16) + string.padEnd(c.email, 25) + c.category)
    }
    println("")
}

func searchContacts(contacts) {
    var query = str.lower(prompt("Search: "))
    var results = []
    foreach (c in contacts) {
        if (str.contains(str.lower(c.name), query) || str.contains(str.lower(c.email), query) || str.contains(c.phone, query)) {
            results = results.concat([c])
        }
    }
    println("Found " + toString(length(results)) + " result(s):")
    listContacts(results)
}

func deleteContact(contacts) {
    var name = str.lower(prompt("Name to delete: "))
    var newList = []
    var found = false
    foreach (c in contacts) {
        if (str.lower(c.name) == name) { found = true; println("Deleted " + c.name) }
        else { newList = newList.concat([c]) }
    }
    if (!found) { println("Contact not found.") }
    save(newList)
    return newList
}

func editContact(contacts) {
    var name = str.lower(prompt("Name to edit: "))
    for (var i = 0; i < length(contacts); i++) {
        if (str.lower(contacts[i].name) == name) {
            println("Current: " + json.stringify(contacts[i]))
            var newPhone = prompt("New phone (enter to keep): ")
            var newEmail = prompt("New email (enter to keep): ")
            if (newPhone != "") { contacts[i].phone = newPhone }
            if (newEmail != "") { contacts[i].email = newEmail }
            save(contacts)
            println("Updated!")
            return contacts
        }
    }
    println("Contact not found.")
    return contacts
}

func exportVCF(contacts) {
    var vcf = ""
    foreach (c in contacts) {
        vcf = vcf + "BEGIN:VCARD\nVERSION:3.0\n"
        vcf = vcf + "FN:" + c.name + "\n"
        vcf = vcf + "TEL:" + c.phone + "\n"
        vcf = vcf + "EMAIL:" + c.email + "\n"
        vcf = vcf + "END:VCARD\n\n"
    }
    file.write("contacts.vcf", vcf)
    println("Exported to contacts.vcf")
}

println("=== Contact Book ===")
var contacts = load()
println("Loaded " + toString(length(contacts)) + " contacts.")

forever {
    println("Commands: add, list, search, edit, delete, export, exit")
    var cmd = prompt("contacts> ")

    if (cmd == "exit") { break }
    else if (cmd == "add") { contacts = addContact(contacts) }
    else if (cmd == "list") { listContacts(contacts) }
    else if (cmd == "search") { searchContacts(contacts) }
    else if (cmd == "edit") { contacts = editContact(contacts) }
    else if (cmd == "delete") { contacts = deleteContact(contacts) }
    else if (cmd == "export") { exportVCF(contacts) }
}
