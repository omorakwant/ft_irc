*This project has been created as part of the 42 curriculum by odahriz.*

# ft_irc - Internet Relay Chat Server

## Description
`ft_irc` is an Internet Relay Chat (IRC) server written in C++98 following standard IRC specifications (RFC 1459 / RFC 2812).
The project's primary goal is to master network socket programming, I/O multiplexing using non-blocking file descriptors with `poll()`, and client-server protocol design without external libraries or multi-threading/forking.

### Key Features
- **Strict I/O Multiplexing**: Driven by a single `poll()` event loop handling all client reading, writing, accepting, and error events in a non-blocking manner.
- **Buffer & Packet Aggregation**: Implements stream accumulation to safely process complete IRC commands delimited by `\r\n` regardless of TCP fragmentation.
- **Client Authentication & Registration**: Complete handshake support for `PASS`, `NICK`, `USER`, and `PING`/`PONG` keep-alives.
- **Channel Management & Messaging**: Full support for `JOIN`, `PART`, `PRIVMSG`, and `NOTICE` to broadcast messages across channels or direct private user messages.
- **Channel Operator Privileges & Modes**:
  - `KICK`: Eject a client from a channel.
  - `INVITE`: Invite a client to an invite-only channel.
  - `TOPIC`: Change or view channel topics.
  - `MODE`: Manage channel modes (`+i`/`-i` invite-only, `+t`/`-t` operator-only topic, `+k`/`-k` channel key/password, `+o`/`-o` grant/revoke operator, `+l`/`-l` user limit).

---

## Instructions

### Compilation
Compile the executable using the provided `Makefile`:
```bash
make
```
This builds the `ircserv` binary with `c++ -Wall -Wextra -Werror -std=c++98`.

Additional Makefile rules:
- `make clean`: Removes object files (`obj/`).
- `make fclean`: Removes object files and `ircserv` executable.
- `make re`: Rebuilds the binary from scratch.

### Execution
Run the IRC server with a listening port and authentication password:
```bash
./ircserv <port> <password>
```

Example:
```bash
./ircserv 6667 mysecretpassword
```

### Testing Connections
#### 1. Connecting via Netcat (`nc`)
```bash
nc -C 127.0.0.1 6667
PASS mysecretpassword
NICK alice
USER alice 0 * :Alice Smith
JOIN #general
PRIVMSG #general :Hello everyone!
```

#### 2. Connecting via Irssi Client
```bash
irssi -c 127.0.0.1 -p 6667 -w mysecretpassword -n alice
```

---

## Resources

### References & Documentation
- [RFC 1459 - Internet Relay Chat Protocol](https://tools.ietf.org/html/rfc1459)
- [RFC 2812 - Internet Relay Chat: Architecture & Client Protocol](https://tools.ietf.org/html/rfc2812)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- Linux manual pages: `poll(2)`, `fcntl(2)`, `socket(2)`, `bind(2)`, `listen(2)`, `accept(2)`.

### AI Usage Disclosure
As required by 42 AI guidelines:
- **Tasks Assisted**: AI was used to plan architecture, generate standard IRC numeric error code macros (`NumericReplies.hpp`), design class interfaces (`Server`, `Client`, `Channel`, `Parser`), and draft test scenarios.
- **Validation**: All generated logic, C++98 compliance, socket handling, non-blocking flow, and IRC command edge cases were manually reviewed, compiled, and verified against subject specifications.
