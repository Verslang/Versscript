§ ============================================================
§ Versscript Chat Room — Real-time chat using the socket module
§ Run: verss run chatroom.vs
§ Open: http://localhost:3000
§ ============================================================

<settings: commentMode=javascript>
Permissions: file.read server

import server
import html
import css

var socket = require("socket")

// ============================================================
// Chat State
// ============================================================

var chatHistory = []
var onlineUsers = {}
var MAX_HISTORY = 200

func addMessage(username, text, type) {
    var msg = {
        id: len(chatHistory) + 1,
        username: username,
        text: text,
        type: type,
        time: time.format(time.now(), "HH:mm:ss")
    }
    chatHistory.push(msg)
    if (len(chatHistory) > MAX_HISTORY) {
        var trimmed = []
        var ti = len(chatHistory) - MAX_HISTORY
        while (ti < len(chatHistory)) {
            trimmed.push(chatHistory[ti])
            ti = ti + 1
        }
        chatHistory = trimmed
    }
    return msg
}

// ============================================================
// CSS
// ============================================================

var styles = css.build([
    css.rule("*", {
        margin: "0", padding: "0", boxSizing: "border-box"
    }),
    css.rule("body", {
        fontFamily: "'Inter', 'Segoe UI', system-ui, sans-serif",
        backgroundColor: "#0a0a1a",
        color: "#e8e8f0",
        height: "100vh",
        display: "flex",
        flexDirection: "column",
        overflow: "hidden"
    }),
    css.rule(".header", {
        backgroundColor: "#12122a",
        borderBottom: "1px solid #2a2a4a",
        padding: "12px 24px",
        display: "flex",
        alignItems: "center",
        justifyContent: "space-between"
    }),
    css.rule(".header h1", {
        fontSize: "1.2rem",
        fontWeight: "700",
        color: "#fff"
    }),
    css.rule(".header h1 span", {
        color: "#6C5CE7"
    }),
    css.rule(".header .badge", {
        backgroundColor: "#6C5CE7",
        color: "#fff",
        padding: "4px 12px",
        borderRadius: "12px",
        fontSize: "0.75rem",
        fontWeight: "600"
    }),
    css.rule(".main", {
        display: "flex",
        flex: "1",
        overflow: "hidden"
    }),
    css.rule(".sidebar", {
        width: "220px",
        backgroundColor: "#0f0f25",
        borderRight: "1px solid #2a2a4a",
        display: "flex",
        flexDirection: "column",
        padding: "16px"
    }),
    css.rule(".sidebar h3", {
        fontSize: "0.7rem",
        textTransform: "uppercase",
        letterSpacing: "0.1em",
        color: "#6a6a8a",
        marginBottom: "12px"
    }),
    css.rule(".user-list", {
        listStyle: "none",
        flex: "1",
        overflowY: "auto"
    }),
    css.rule(".user-list li", {
        padding: "6px 0",
        fontSize: "0.85rem",
        color: "#c0c0d0",
        display: "flex",
        alignItems: "center",
        gap: "8px"
    }),
    css.rule(".user-dot", {
        width: "8px",
        height: "8px",
        borderRadius: "50%",
        backgroundColor: "#00D2FF",
        flexShrink: "0"
    }),
    css.rule(".chat-area", {
        flex: "1",
        display: "flex",
        flexDirection: "column",
        overflow: "hidden"
    }),
    css.rule(".messages", {
        flex: "1",
        overflowY: "auto",
        padding: "16px 24px",
        display: "flex",
        flexDirection: "column",
        gap: "4px"
    }),
    css.rule(".msg", {
        padding: "6px 0",
        fontSize: "0.9rem",
        lineHeight: "1.5",
        animation: "fadeIn 0.2s ease"
    }),
    css.rule("@keyframes fadeIn", {
        from: "opacity: 0; transform: translateY(4px)",
        to: "opacity: 1; transform: translateY(0)"
    }),
    css.rule(".msg .time", {
        color: "#4a4a6a",
        fontSize: "0.75rem",
        marginRight: "8px"
    }),
    css.rule(".msg .name", {
        fontWeight: "600",
        marginRight: "8px"
    }),
    css.rule(".msg .text", {
        color: "#d0d0e0"
    }),
    css.rule(".msg.system", {
        color: "#6a6a8a",
        fontStyle: "italic",
        fontSize: "0.8rem"
    }),
    css.rule(".msg.system .name", {
        color: "#6C5CE7"
    }),
    css.rule(".input-area", {
        padding: "16px 24px",
        backgroundColor: "#12122a",
        borderTop: "1px solid #2a2a4a",
        display: "flex",
        gap: "12px"
    }),
    css.rule(".input-area input", {
        flex: "1",
        padding: "12px 16px",
        backgroundColor: "#1a1a35",
        border: "1px solid #2a2a4a",
        borderRadius: "8px",
        color: "#fff",
        fontSize: "0.9rem",
        outline: "none",
        transition: "border-color 0.2s"
    }),
    css.rule(".input-area input:focus", {
        borderColor: "#6C5CE7"
    }),
    css.rule(".input-area button", {
        padding: "12px 24px",
        backgroundColor: "#6C5CE7",
        border: "none",
        borderRadius: "8px",
        color: "#fff",
        fontSize: "0.9rem",
        fontWeight: "600",
        cursor: "pointer",
        transition: "background-color 0.2s"
    }),
    css.rule(".input-area button:hover", {
        backgroundColor: "#5A4BD1"
    }),
    // Login overlay
    css.rule(".login-overlay", {
        position: "fixed",
        top: "0", left: "0", right: "0", bottom: "0",
        backgroundColor: "rgba(0,0,0,0.85)",
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
        zIndex: "9999"
    }),
    css.rule(".login-box", {
        backgroundColor: "#12122a",
        border: "1px solid #2a2a4a",
        borderRadius: "16px",
        padding: "48px",
        textAlign: "center",
        maxWidth: "400px",
        width: "90%"
    }),
    css.rule(".login-box h2", {
        fontSize: "1.5rem",
        marginBottom: "8px",
        color: "#fff"
    }),
    css.rule(".login-box p", {
        color: "#6a6a8a",
        marginBottom: "24px",
        fontSize: "0.85rem"
    }),
    css.rule(".login-box input", {
        width: "100%",
        padding: "12px 16px",
        backgroundColor: "#1a1a35",
        border: "1px solid #2a2a4a",
        borderRadius: "8px",
        color: "#fff",
        fontSize: "1rem",
        outline: "none",
        marginBottom: "16px",
        textAlign: "center"
    }),
    css.rule(".login-box button", {
        width: "100%",
        padding: "12px",
        backgroundColor: "#6C5CE7",
        border: "none",
        borderRadius: "8px",
        color: "#fff",
        fontSize: "1rem",
        fontWeight: "600",
        cursor: "pointer"
    }),
    css.rule("::-webkit-scrollbar", { width: "6px" }),
    css.rule("::-webkit-scrollbar-track", { backgroundColor: "transparent" }),
    css.rule("::-webkit-scrollbar-thumb", {
        backgroundColor: "#2a2a4a",
        borderRadius: "3px"
    })
])

// ============================================================
// Client-side JavaScript (Socket.IO polling client)
// ============================================================

var clientJS = "
(function() {
  'use strict';

  // Minimal Socket.IO polling client
  var SIO = {
    sid: null,
    handlers: {},
    pollTimer: null,
    connected: false,

    on: function(ev, fn) {
      if (!this.handlers[ev]) this.handlers[ev] = [];
      this.handlers[ev].push(fn);
    },

    fire: function(ev, data) {
      var fns = this.handlers[ev] || [];
      for (var i = 0; i < fns.length; i++) fns[i](data);
    },

    connect: function() {
      var self = this;
      fetch('/socket.io/?EIO=4&transport=polling')
        .then(function(r) { return r.text(); })
        .then(function(body) {
          if (body.charAt(0) !== '0') return;
          var json = JSON.parse(body.substring(1));
          self.sid = json.sid;
          self.connected = true;
          self.fire('connect', null);
          self.poll();
        })
        .catch(function(e) {
          self.fire('connect_error', e);
          setTimeout(function() { self.connect(); }, 2000);
        });
    },

    poll: function() {
      var self = this;
      if (!this.connected) return;
      fetch('/socket.io/?EIO=4&transport=polling&sid=' + this.sid)
        .then(function(r) { return r.text(); })
        .then(function(body) {
          if (!body) { self.schedulePoll(); return; }
          var parts = body.split(String.fromCharCode(30));
          for (var p = 0; p < parts.length; p++) {
            var raw = parts[p];
            if (raw.length < 2) continue;
            if (raw.charAt(0) === '4' && raw.charAt(1) === '2') {
              var jsonStr = raw.substring(2);
              try {
                var arr = JSON.parse(jsonStr);
                if (Array.isArray(arr) && arr.length >= 1) {
                  self.fire(arr[0], arr.length > 1 ? arr[1] : null);
                }
              } catch(e) {}
            }
          }
          self.schedulePoll();
        })
        .catch(function() {
          self.connected = false;
          self.fire('disconnect', null);
          setTimeout(function() { self.connect(); }, 2000);
        });
    },

    schedulePoll: function() {
      var self = this;
      this.pollTimer = setTimeout(function() { self.poll(); }, 300);
    },

    emit: function(ev, data) {
      if (!this.connected || !this.sid) return;
      var packet = '42' + JSON.stringify([ev, data]);
      fetch('/socket.io/?EIO=4&transport=polling&sid=' + this.sid, {
        method: 'POST',
        headers: { 'Content-Type': 'text/plain' },
        body: packet
      }).catch(function() {});
    }
  };

  // DOM elements
  var loginOverlay, usernameInput, joinBtn;
  var messagesDiv, messageInput, sendBtn;
  var onlineCountBadge, userList;
  var username = '';

  window.addEventListener('DOMContentLoaded', function() {
    loginOverlay = document.getElementById('login-overlay');
    usernameInput = document.getElementById('username-input');
    joinBtn = document.getElementById('join-btn');
    messagesDiv = document.getElementById('messages');
    messageInput = document.getElementById('message-input');
    sendBtn = document.getElementById('send-btn');
    onlineCountBadge = document.getElementById('online-count');
    userList = document.getElementById('user-list');

    joinBtn.addEventListener('click', join);
    usernameInput.addEventListener('keydown', function(e) {
      if (e.key === 'Enter') join();
    });
    sendBtn.addEventListener('click', sendMessage);
    messageInput.addEventListener('keydown', function(e) {
      if (e.key === 'Enter') sendMessage();
    });

    // Socket events
    SIO.on('connect', function() {
      console.log('Connected to chat server');
    });

    SIO.on('chat message', function(data) {
      appendMessage(data.username, data.text, data.time, 'chat');
    });

    SIO.on('user joined', function(data) {
      appendMessage('System', data.username + ' joined the chat', data.time, 'system');
    });

    SIO.on('user left', function(data) {
      appendMessage('System', data.username + ' left the chat', data.time, 'system');
    });

    SIO.on('user list', function(data) {
      updateUserList(data.users);
    });

    SIO.on('history', function(data) {
      if (data && data.messages) {
        for (var i = 0; i < data.messages.length; i++) {
          var m = data.messages[i];
          appendMessage(m.username, m.text, m.time, m.type);
        }
      }
    });

    SIO.on('disconnect', function() {
      appendMessage('System', 'Disconnected. Reconnecting...', '', 'system');
    });

    SIO.connect();
  });

  function join() {
    username = (usernameInput.value || '').trim();
    if (!username) return;
    // Sanitize
    username = username.replace(/[<>&\"']/g, '').substring(0, 20);
    if (!username) return;
    loginOverlay.style.display = 'none';
    messageInput.focus();
    SIO.emit('join', { username: username });
  }

  function sendMessage() {
    var text = (messageInput.value || '').trim();
    if (!text || !username) return;
    SIO.emit('chat message', { text: text });
    messageInput.value = '';
  }

  function appendMessage(name, text, time, type) {
    var div = document.createElement('div');
    div.className = 'msg ' + (type || 'chat');

    // Escape HTML to prevent XSS
    function esc(s) { var d = document.createElement('div'); d.textContent = s; return d.innerHTML; }

    if (type === 'system') {
      div.innerHTML = '<span class=\"time\">' + esc(time) + '</span><span class=\"name\">*</span> ' + esc(text);
    } else {
      var color = nameColor(name);
      div.innerHTML = '<span class=\"time\">' + esc(time) + '</span><span class=\"name\" style=\"color:' + color + '\">' + esc(name) + '</span><span class=\"text\">' + esc(text) + '</span>';
    }
    messagesDiv.appendChild(div);
    messagesDiv.scrollTop = messagesDiv.scrollHeight;
  }

  function nameColor(name) {
    var colors = ['#FF6B6B','#6BCB77','#4D96FF','#FFD93D','#FF6B9D','#C084FC','#22D3EE','#FB923C','#34D399','#F472B6'];
    var h = 0;
    for (var i = 0; i < name.length; i++) h = (h + name.charCodeAt(i) * 31) % colors.length;
    return colors[Math.abs(h)];
  }

  function updateUserList(users) {
    if (!userList) return;
    userList.innerHTML = '';
    onlineCountBadge.textContent = users.length + ' online';
    for (var i = 0; i < users.length; i++) {
      var li = document.createElement('li');
      li.innerHTML = '<span class=\"user-dot\"></span>' + users[i];
      userList.appendChild(li);
    }
  }
})();
"

// ============================================================
// Build Chat Page HTML
// ============================================================

func buildChatPage() {
    var head = html.element("meta", {charset: "UTF-8"}, "") +
               html.element("meta", {name: "viewport", content: "width=device-width, initial-scale=1.0"}, "") +
               html.style(styles)

    var headerBar = html.element("div", {class: "header"},
        html.element("h1", {}, "Vers" + html.element("span", {}, "Chat")) +
        html.element("span", {class: "badge", id: "online-count"}, "0 online")
    )

    var sidebar = html.element("div", {class: "sidebar"},
        html.element("h3", {}, "Online Users") +
        html.element("ul", {class: "user-list", id: "user-list"}, "")
    )

    var chatArea = html.element("div", {class: "chat-area"},
        html.element("div", {class: "messages", id: "messages"}, "") +
        html.element("div", {class: "input-area"},
            html.element("input", {
                type: "text",
                id: "message-input",
                placeholder: "Type a message...",
                autocomplete: "off",
                maxlength: "500"
            }, "") +
            html.element("button", {id: "send-btn"}, "Send")
        )
    )

    var mainArea = html.element("div", {class: "main"}, sidebar + chatArea)

    var loginOverlay = html.element("div", {class: "login-overlay", id: "login-overlay"},
        html.element("div", {class: "login-box"},
            html.element("h2", {}, "Join VersChat") +
            html.element("p", {}, "Enter a username to start chatting") +
            html.element("input", {
                type: "text",
                id: "username-input",
                placeholder: "Username",
                autocomplete: "off",
                maxlength: "20"
            }, "") +
            html.element("button", {id: "join-btn"}, "Join Chat")
        )
    )

    var body = headerBar + mainArea + loginOverlay +
               html.element("script", {}, clientJS)

    return html.document("VersChat — Real-time Chat", head, body)
}

// ============================================================
// Server + Socket.IO Setup
// ============================================================

var app = server.create(3000)

// Attach Socket.IO server
var io = socket.Server(app, {
    pingInterval: 25000,
    pingTimeout: 20000
})

// Serve the chat page
server.route(app, "GET", "/", func(req) {
    return {
        status: 200,
        body: buildChatPage(),
        headers: {
            "Content-Type": "text/html; charset=utf-8",
            "X-Content-Type-Options": "nosniff",
            "X-Frame-Options": "DENY"
        }
    }
})

// ============================================================
// Socket.IO Event Handling
// ============================================================

io.on("connection", func(socket) {
    println("[chat] New connection: " + socket.id)

    socket.on("join", func(data) {
        if (data == null || !hasKey(data, "username")) { return null }

        var username = data.username
        // Sanitize username
        username = string.replace(username, "<", "")
        username = string.replace(username, ">", "")
        username = string.replace(username, "&", "")
        username = string.replace(username, "\"", "")
        if (len(username) > 20) { username = string.substring(username, 0, 20) }
        if (len(username) == 0) { return null }

        // Store user
        socket.data.username = username
        onlineUsers[socket.id] = username

        println("[chat] " + username + " joined")

        // Send chat history to the new user
        socket.emit("history", { messages: chatHistory })

        // Broadcast join
        var joinMsg = addMessage("System", username + " joined the chat", "system")
        io.emit("user joined", { username: username, time: joinMsg.time })

        // Broadcast updated user list
        var usernames = []
        var allSids = keys(onlineUsers)
        var ui = 0
        while (ui < len(allSids)) {
            usernames.push(onlineUsers[allSids[ui]])
            ui = ui + 1
        }
        io.emit("user list", { users: usernames })
    })

    socket.on("chat message", func(data) {
        if (data == null || !hasKey(data, "text")) { return null }
        if (!hasKey(socket.data, "username")) { return null }

        var text = data.text
        // Sanitize message text
        text = string.replace(text, "<", "&lt;")
        text = string.replace(text, ">", "&gt;")
        if (len(text) > 500) { text = string.substring(text, 0, 500) }
        if (len(text) == 0) { return null }

        var username = socket.data.username
        var msg = addMessage(username, text, "chat")

        println("[chat] " + username + ": " + text)

        // Broadcast to all clients
        io.emit("chat message", {
            username: username,
            text: text,
            time: msg.time
        })
    })

    socket.on("disconnect", func(reason) {
        if (hasKey(socket.data, "username")) {
            var username = socket.data.username
            println("[chat] " + username + " left")

            // Remove from online users
            var newUsers = {}
            var allSids = keys(onlineUsers)
            var ri = 0
            while (ri < len(allSids)) {
                if (allSids[ri] != socket.id) {
                    newUsers[allSids[ri]] = onlineUsers[allSids[ri]]
                }
                ri = ri + 1
            }
            onlineUsers = newUsers

            // Broadcast leave
            var leaveMsg = addMessage("System", username + " left the chat", "system")
            io.emit("user left", { username: username, time: leaveMsg.time })

            // Broadcast updated user list
            var usernames = []
            var sids = keys(onlineUsers)
            var ui = 0
            while (ui < len(sids)) {
                usernames.push(onlineUsers[sids[ui]])
                ui = ui + 1
            }
            io.emit("user list", { users: usernames })
        }
    })
})

// ============================================================
// Start Server
// ============================================================

println("===========================================")
println("  VersChat — Real-time Chat Room")
println("  http://localhost:3000")
println("===========================================")
println("")
println("  Built with Versscript + socket module")
println("  Open in your browser to start chatting!")
println("")

server.listen(app)
