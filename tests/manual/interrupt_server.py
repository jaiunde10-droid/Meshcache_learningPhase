
import socket
import struct

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)

server.bind(("127.0.0.1", 5001))
server.listen(1)

print("Interrupt test server listening on port 5001...")

client, address = server.accept()
print("Client connected.")

# Receive the requested 64-byte hash.
requested_hash = b""

while len(requested_hash) < 64:
    data = client.recv(64 - len(requested_hash))

    if not data:
        break

    requested_hash += data

print("Requested hash:", requested_hash.decode())

# Tell the client that the file exists.
client.sendall(b"\x01")

# Announce that the file is 1000 bytes.
client.sendall(struct.pack("!Q", 1000))

# Send only a small portion of the file.
client.sendall(b"Hello MeshCache")

print("Sent incomplete file. Closing connection.")

# Simulate Peer A disconnecting unexpectedly.
client.close()
server.close()
