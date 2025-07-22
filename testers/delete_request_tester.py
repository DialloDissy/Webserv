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
    # Delete targeted file
    if id == 1:
        return (
            "DELETE /uploads/mypage.html HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Connection: close\r\n"
            "\r\n"
        )
    # index.html file deletion attempt
    elif id == 2:
        return (
            "DELETE /index.html HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Connection: close\r\n"
            "\r\n"
        )
    # deletion on forbiden DELETE location
    elif id == 3:
        return (
            "DELETE /no%20delete/no_delete.html HTTP/1.1\r\n"
            "Host: localhost:3000\r\n"
            "Connection: close\r\n"
            "\r\n"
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
