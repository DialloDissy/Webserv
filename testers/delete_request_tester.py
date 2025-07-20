# http_request_gen.py
import socket
import sys

def get_http_request(id):
    """
    Generates an HTTP request string based on the provided request ID.
    
    Args:
        id (int): The request ID to generate the HTTP request for.
    Returns:
        str: The formatted HTTP request string.
    """
    # Post html file as request target
    if id == 1:
        # HTML content
        body = (
            "<!DOCTYPE html>\n"
            "<html>\n"
            "<head>\n"
            "<title>My File</title>\n"
            "</head>\n"
            "<body>\n"
            "<h1>Hello, World!</h1>\n"
            "</body>\n"
            "</html>\n"
        )
        content_length = len(body)
        return (
            "POST /uploads/mypage.html HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Content-Type: text/html\r\n"
            f"Content-Length: {content_length}\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post css without content-type [invalid request]
    elif id == 2:
        # CSS content
        body = "body { background-color: red; }\n"
        content_length = len(body)
        return (
            "POST /uploads/style.css HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            f"Content-Length: {content_length}\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post a file via upload location
    elif id == 3:
        # File content
        body = "This is a test file.\n"
        content_length = len(body)
        return (
            "POST /uploads/ HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Content-Type: text/plain\r\n"
            f"Content-Length: {content_length}\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post a file via upload location without content-type [invalid request]
    elif id == 4:
        # File content
        body = "This is another test file.\n"
        content_length = len(body)
        return (
            "POST /uploads/ HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            f"Content-Length: {content_length}\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post one file with form-data
    elif id == 5:
        # Form-data content
        body = (
            "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            "Content-Disposition: form-data; name=\"file\"; filename=\"test.txt\"\r\n"
            "Content-Type: text/plain\r\n"
            "\r\n"
            "This is a test file from a form-data POST request.\r\n"
            "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n"
        )
        content_length = len(body)
        return (
            "POST /uploads/ HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            f"Content-Length: {content_length}\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post several files of different types with form-data
    elif id == 6:
        # Form-data content with multiple files
        body = (
            "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            "Content-Disposition: form-data; name=\"file1\"; filename=\"test2.txt\"\r\n"
            "Content-Type: text/plain\r\n"
            "\r\n"
            "This is a test file from a multiple form-data POST request.\r\n"
            "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            "Content-Disposition: form-data; name=\"file2\"; filename=\"style2.css\"\r\n"
            "Content-Type: text/css\r\n"
            "\r\n"
            "/* CSS file from multiple form-data POST request */\n"
            "body { background-color: red; }\r\n"
            "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n"
        )
        content_length = len(body)
        return (
            "POST /uploads/ HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            f"Content-Length: {content_length}\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post a file with chunked transfer encoding
    elif id == 7:
        # File content for chunked transfer encoding
        body = (
            "4\r\n"
            "test\r\n"
            "6\r\n"
            " file.txt\r\n"
            "11\r\n"
            "\nchunked content.\r\n"
            "0\r\n"
            "\r\n"
        )
        return (
            "POST /uploads/ HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Transfer-Encoding: chunked\r\n"
            "Content-Type: text/plain\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # Post several files with chunked transfer encoding and form-data
    elif id == 8:
        # Form-data content with multiple files and chunked transfer encoding
        unchunked_body = (
            "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            "Content-Disposition: form-data; name=\"file1\"; filename=\"test3.txt\"\r\n"
            "Content-Type: text/plain\r\n"
            "\r\n"
            "This is test file #1 from chunked x multipart upload.\r\n"
            "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            "Content-Disposition: form-data; name=\"file2\"; filename=\"style3.css\"\r\n"
            "Content-Type: text/css\r\n"
            "\r\n"
            "/* File #2: CSS via chunked x multipart */\nbody { background: red; }\r\n"
            "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n"
        )
        # Chunk each line of unchunked_body with its length in hex (including \r\n)
        body = ""
        for line in unchunked_body.splitlines(keepends=True):
            chunk_len = f"{len(line):X}\r\n"
            body += chunk_len + line + "\r\n"
        body += "0\r\n\r\n"
        return (
            "POST /uploads/ HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
            "Transfer-Encoding: chunked\r\n"
            "Connection: close\r\n"
            "\r\n"
            f"{body}"
        )
    # By default, return a simple GET request
    else:
        return (
            "GET / HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Connection: close\r\n"
            "\r\n"
        ) 
    

def main():
    if len(sys.argv) < 2:
        print("Usage: python http_request_gen.py <request_id>")
        sys.exit(1)
    try:
        request_id = int(sys.argv[1])
    except ValueError:
        print("Request ID must be an integer.")
        sys.exit(1)

    # Step 3: Send it via socket
    s = socket.create_connection(("localhost", 3000))
    s.sendall(get_http_request(request_id).encode('utf-8'))  # Use the request ID from command line
    s.shutdown(socket.SHUT_WR)  # Shutdown the write side of the socket to signal end
    # Step 4: Receive the response
    response = b""
    while True:
        chunk = s.recv(4096)
        if not chunk:
            break
        response += chunk
    # Step 5: Print the response
    print("HTTP Response:")
    print("========================================")
    print(response.decode(errors="replace"))  # Replace undecodable bytes
    print("========================================")
    print("Response Headers:")
    headers, _, body = response.partition(b"\r\n\r\n")
    print(headers.decode(errors="replace"))  # Replace undecodable bytes
    print("========================================")
    print("Response Body:")
    if body:
        print(body.decode(errors="replace"))  # Replace undecodable bytes
    else:
        print("No body in response.")
    print("========================================")
    # Close the socket
    # Only shutdown if socket is still open
    try:
        s.shutdown(socket.SHUT_RDWR)  # Shutdown both read and write sides of the socket
    except OSError:
        pass  # Socket already closed or shutdown
    s.close()

if __name__ == "__main__":
    main()
