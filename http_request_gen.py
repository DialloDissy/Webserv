# import socket

# Step 1: Write raw request content with non-printable chars and ^ as \r
with open("http_request2", "wb") as f:
    # ^ = \r and we'll inject real control chars
    content = (
        b"GET / HTTP/1.1^\n"
        b"Content-Type: application/x-www-form-urlencodedMORE-STUFF^\n"
        b"Host: localhost^\n"
        # b"Transfer-Encoding: chunked^\n"
        b"Content-Length: 15^\n"
        b"Connection    : easy , money^\n"
        b"^\n"
        b"Hel\x05lo\x02\x20\x04\x0eworld^\n"
        # b"6^\n"
        # b"Hel\x05lo^\n"
        # b"6^\n"
        # b" world^\n"
        # b"1e^\n"
        # b"This is a chunk of exactly 30!^\n"
        # b"6^\n"
        # b" wor^\n^\n"
        # b"0^\n"
        # b"Accept: lol^\n"
        # b"Host: Salut^\n"
        # b"Accept: mdr^\n"
        # b"Bonjour: 5bonjour^\n"
        # b"^\n"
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
