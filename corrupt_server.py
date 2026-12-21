
import socket
import struct

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)

server.bind(("127.0.0.1", 5001))
server.listen(1)

print("Corrupt test server listening...")

client, address = server.accept()

requested_hash = client.recv(64)
print("Requested hash:", requested_hash.decode())

# Tell the client that the file exists
client.sendall(b'\x01')

# Send file size
content = b"This is corrupted content!"

client.sendall(struct.pack("!Q", len(content)))

# Send content that doesn't match the requested hash
client.sendall(content)

print("Corrupted content sent.")

client.close()
server.close()
