# import socket

# Step 1: Write raw request content with non-printable chars and ^ as \r
with open("http_request2", "wb") as f:
    # ^ = \r and we'll inject real control chars
    content = (
        b"GE\x05T / HTTP/1.1^\n"
        b"Content-Type: application/x-www-form-urlencodedMORE-STUFF^\n"
        b"Content-Length:\x01^\n"
        b"Host: localhost^\n"
        b"Connection: easy , money^\n"
        b"\n"
    )
    # Replace ^ with actual \r
    # content = content.replace(b"^", b"\r")
    f.write(content)

# Step 2: Read the file and send it
# with open("http_request.txt", "rb") as f:
#     request = f.read()

# # Step 3: Send it via socket
# s = socket.create_connection(("localhost", 8090))
# s.sendall(request)
# response = s.recv(1024)
# print("Response:\n", response.decode(errors="replace"))  # Replace undecodable bytes
# s.close()
