#include <iostream>
#include <fstream>
#include <sys/types.h> /* See NOTES */
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string>
#include <sstream>
#include <sys/epoll.h>
#include <map>
#include <queue>
#include <ctime>

#define WEB_ROOT_DIR "www"
#define RESPONSE_LINE "HTTP/1.1 200 OK\r\n"
#define RESPONSE_404 "HTTP/1.1 404 Not Found\r\n"
#define SERVER_LINE "Server: mini_webserv/1.0\r\n"
#define CONNECTION_CLOSE "Connection: close\r\n"
#define CONNECTION_KEEP_ALIVE "Connection: keep-alive\r\n"

#define BLUE "\033[34m"
#define RED "\033[31m"
#define MAGENTA "\033[35m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define CYAN "\033[36m"
#define WHITE "\033[37m"
#define RESET "\033[0m"
#define END "\033[0m"

#define PORT 8070
#define MAX_EVENTS 10
#define TIMEOUT 20
#define CRLF "\r\n"
#define CRLF2 "\r\n\r\n"

typedef struct  conn_data {
    int                     sock;
    std::time_t             last_conn;
    std::string             request;
    std::queue<std::string> responses;
}               t_conn_data;


int assing_name_to_socket(struct sockaddr_in &server, int listen_sock)
{
    bzero(&server, sizeof(sockaddr)); // Clear structure
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(listen_sock, (struct sockaddr *)&server, sizeof(server)) == -1)
    {
        std::cout << "Error bind" << std::endl;
        perror("bind");
        return -1;
    }
    return 0;
}

int init_socket()
{
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (listen_sock == -1)
    {
        std::cout << "Error socket" << std::endl;
        return -1;
    }
    const int enable = 1;
    if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
    {
        std::cout << "setsockopt(SO_REUSEADDR) failed" << std::endl;
        return -1;
    }
    return (listen_sock);
}

int display_socket_port(const struct sockaddr_in &server, int listen_sock)
{
    socklen_t length;
    if (getsockname(listen_sock, (struct sockaddr *)&server, &length) == -1)
    {
        perror("getting socket name");
        return -1;
    }
    std::cout << "Socket port #" << ntohs(server.sin_port) << std::endl;
    return 0;
}

int listen_to_request(t_conn_data& conn)
{
    if (conn.request.empty()) {
        std::cout << "Start handling request" << std::endl;
    }
    char buffer[1025] = {0};
    if (read(conn.sock, buffer, 1024) < 0){
        std::cerr << END RED "Error reading stream message" END << std::endl;
        return 1;
    }
    conn.request += buffer;
    std::cout << BLUE << buffer << END;
    if (conn.request.find("\r\n\r\n") != std::string::npos) {
        return 0;
    }
    return 1;
}

void    generate_response(t_conn_data& conn, std::string& response)
{
    // -- RESPONSE LINE
    size_t  start, end;
    start = conn.request.find_first_of('/');
    end = conn.request.find_first_of(' ', start);
    std::cout << "start: " << start << ", end: " << end << std::endl;
    std::string uri = conn.request.substr(start, end - start);
    std::string uri_server_path = "www" + uri + (uri == "/" ? "index.html" : "");
    std::cout << "uri_server_path: " << uri_server_path << "$" << std::endl;
    std::ifstream resource(uri_server_path.c_str(), std::ios::binary | std::ios::ate);
    if (resource.fail()) {
        std::cout << "404: File doesn't exist" << std::endl;
        response += RESPONSE_404;
    }
    else {
        response += RESPONSE_LINE;
    }
    
    // -- HEADER BLOCK
    // ---- Server line
    response += SERVER_LINE;
    // ---- Connection line
    if (conn.request.find(CONNECTION_CLOSE) != std::string::npos) {
        response += CONNECTION_CLOSE;
    }
    else {
        response += CONNECTION_KEEP_ALIVE;
    }
    if (resource.fail()) {
        return ;
    }
    
    // ---- Content-length line
    size_t file_size = resource.tellg();
    std::stringstream ss;
    ss << file_size;
    std::string content_length = "Content-Length: " + ss.str() + "\r\n";
    response += content_length;
    // ---- Content-Type line
    start = uri_server_path.find_last_of(".");
    if (start != std::string::npos)
    {
        std::string type;
        std::string extension = uri_server_path.substr(start + 1);
        std::cout << "extension: " << extension << std::endl;
        if (extension == "html")
            type = "text/html";
        else if (extension == "css")
            type = "text/css";
        else if (extension == "jpg" || extension == "jpeg")
            type = "image/jpeg";
        else if (extension == "png")
            type = "image/png";
        else if (extension == "gif")
            type = "image/gif";
        else if (extension == "ico")
            type = "image/x-icon";
        else
            type = "application/octet-stream"; // Default for unknown types
        std::string content_type = "Content-Type: " + type + "\r\n";
        response += content_type;
    }

    // MESSAGE BODY BLOCK
    response += "\r\n";
    resource.seekg(0, std::ios::beg);
    std::vector<char> buffer(file_size);
    resource.read(&buffer[0], file_size);
    response.append(buffer.begin(), buffer.end());
}
    
bool    respond_to_request(t_conn_data& conn, int listen_status)
{
    bool            connection_close = false;
    static size_t   count = 0;
    static size_t   start = 0;

    // Process new request
    if (listen_status == 0) {
        std::string response;

        // Generate the response
        generate_response(conn, response);

        // Add the response to the queue
        conn.responses.push(response);

        // Clear the request after processing up to \r\n\r\n
        size_t start = conn.request.find(CRLF2) + strlen(CRLF2); 
        conn.request = conn.request.substr(start);

        // display response for debug
        std::cout << MAGENTA << response << END << std::endl;
    }    
    
    // Send the next response / response chunk in the queue
    if (conn.responses.empty())
        return false;
    if (count == 0) {
        count = conn.responses.front().length();
    }
    int bytessent = write(conn.sock, conn.responses.front().c_str() + start, count);
    if (bytessent < 0) {
        std::cerr << "Error while sending data to the client" << std::endl;
        return connection_close;
    }
    count -= bytessent;
    start += bytessent;
    if (count == 0) {
        start = 0;
        connection_close = conn.responses.front().find(CONNECTION_CLOSE) != std::string::npos;
        conn.responses.pop();
        std::cout << "Request treated" << std::endl;
    }
    return connection_close;
}

int handle_request(t_conn_data& conn)
{
    // Listen
    int listen_status = listen_to_request(conn);
    // Respond
    bool connection_close = respond_to_request(conn, listen_status);
    if (connection_close)
        return 0;
    return 1;
}

void    setnonblocking(int fd)
{
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
}

// TODO: increase server security by denying access to file outside the www/ folder
// TODO: add some debuging prints to monitor connection sockets, read with persistant connection
//       multiple request handling for different clients, even though a client take too much time
// TODO: test with some js in www/
int main()
{
    std::cout << "Mini webserv is running..." << std::endl;

    // Initialize socket
    int listen_sock = init_socket();
    if (listen_sock < 0)
        return 1;
    // Set the socket into non-blocking mode
    setnonblocking(listen_sock);
    // Assigning a name to a socket
    struct sockaddr_in server;
    if (assing_name_to_socket(server, listen_sock) != 0)
        return 2;
    // Start listening
    if (listen(listen_sock, 5) == -1) {
        std::cout << "Error listen" << std::endl;
        return 3;
    }
    if (display_socket_port(server, listen_sock) != 0)
        return 4;

    // epoll configuration
    int epollfd = epoll_create(1); // The argument must be greater than 0 for portability
    if (epollfd == -1) {
        perror("epoll_create");
        return 5;
    }
    struct epoll_event ev, events[MAX_EVENTS];
    ev.events = EPOLLIN;
    ev.data.fd = listen_sock;
    if (epoll_ctl(epollfd, EPOLL_CTL_ADD, listen_sock, &ev) == -1) {
        perror("epoll_ctl: listen_sock");
        return 6;
    }
    // Timeout list
    std::map<int, t_conn_data>  conn_list;

    // Accepting connections
    std::cout << "Accepting requests..." << std::endl;
    while (1)
    {
        // Polling events for 1 ms
        int nfds = epoll_wait(epollfd, events, MAX_EVENTS, 1);
        if (nfds == -1) {
            perror("epoll_wait");
            continue ;
        }
        // Closing timeout connection
        for (std::map<int, t_conn_data>::iterator it = conn_list.begin(); it != conn_list.end(); )
        {
            if (std::difftime(std::time(0), it->second.last_conn) > TIMEOUT)
            {
                close(it->first);
                std::cout << "mini_webserv: A connection timeout." << std::endl;
                conn_list.erase(it++); // Erase and advance
            }
            else
            {
                ++it; // Advance if not erased
            }
        }

        // Handle all new events
        for (int n = 0; n < nfds; ++n) {
            int event_fd = events[n].data.fd;
            if (event_fd == listen_sock) {
                // Accept a new connection
                int msgsock = accept(listen_sock, (struct sockaddr *)0, (socklen_t *)0);
                if (msgsock == -1) {
                    perror("accept");
                    continue;
                }
                setnonblocking(listen_sock);
                ev.events = EPOLLIN | EPOLLET;
                ev.data.fd = msgsock;
                if (epoll_ctl(epollfd, EPOLL_CTL_ADD, msgsock, &ev) == -1) {
                    perror("epoll_ctl: msgsock");
                    continue;
                }
                t_conn_data new_conn;
                new_conn.sock = msgsock;
                new_conn.last_conn = std::time(0);
                conn_list[msgsock] = new_conn;
            }
            else {
                // Handle the request (persistant connection)
                int status = handle_request(conn_list[event_fd]);
                if (status == 0) {
                    // Close the connection
                    close(event_fd);
                    conn_list.erase(event_fd);
                } else {
                    // Update last interaction time
                    conn_list[event_fd].last_conn = std::time(0);
                }
            }
        }
    }
    return (0);
}
