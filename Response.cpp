#include "Response.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <sstream>
#include <algorithm>:

Response::Response(Request& request, int& error_code, std::vector<ServerConf>& confs):
    request_(request),
    error_code_(error_code),
    confs_(confs)
{   
}

Response::~Response(){};
// Response::Response(const Response &other)
// {
//     *this = other;
// }

// Response &Response::operator=(const Response &rhs)
// {
//     if(this != &rhs)
//     {

//     }
//     return(*this);
// }

bool  Response::respond(int socket_fd,bool &connection_alive)
{
    (void)socket_fd;
    connection_alive = false;

    routing_(socket_fd);

    return false;
}

void    Response::routing_(int socket_fd)
{
    // TODO - Implemenent extraction of ip adress and port on socket
    //     - Extract IP address & port from socket
    // struct sockaddr_in addr;
    // socklen_t addr_len = sizeof(addr);
    // if (getsockname(socket_fd, (struct sockaddr*)&addr, &addr_len) == -1) {
    //     std::cerr << "getsockname failed" << std::endl;
    //     // handle error
    //     return;
    // }
    // char ip_str[INET_ADDRSTRLEN];
    // inet_ntop(AF_INET, &(addr.sin_addr), ip_str, INET_ADDRSTRLEN);
    // int port = ntohs(addr.sin_port);

    // std::cout << "IP: " << ip_str << ", Port: " << port << std::endl;
    int port = 42;
    char    ip_str[INET6_ADDRSTRLEN] = "111.455.775.452";
    (void)socket_fd;

    // TODO - Implement absolute form parsing
    // - If the `request-target` is in **absolute-form**, parse it & IGNORE the `Host` field *(the host field is necessarily non-empty after request parsing)*

    // - Parse `Host` field value up to an eventual `":"`, ignoring whatever is after *(the host field is necessarily non-empty after request parsing)*
    std::istringstream iss(request_.getHeaderField("Host"));
    iss >> std::ws;
    std::string host;
    getline(iss, host, ':');
    std::cout << "host parsed: " << host << std::endl;
    if (host.empty()) {
        std::cerr << "Error: empty Host" << std::endl;
        error_code_ = 400;
        return ;
    }

    // - Search within the `std::vector` of `ServerConf`  for the matching server bloc(s) (par rapport address ip & port extrait precedement)
    std::vector<int> sever_blocks_indexes;
    for (size_t i = 0; i < confs_.size(); ++i)
    {
        std::vector<unsigned int> list_ports = confs_[i].getPortByIPAdress(ip_str);
        if (std::find(list_ports.begin(), list_ports.end(), port) != list_ports.end()) {
            sever_blocks_indexes.push_back(i);
        }
    }

    std::cout << "Server blocs indexes: ";
    for (size_t i = 0; i < sever_blocks_indexes.size(); ++i) {
        std::cout << sever_blocks_indexes[i] << ", ";
    }
    std::cout << std::endl;

    //     - If there is a unique match: apply the **`server_name` resolution algorithm** to get the server block
    //     - if there is multiple matches: same as before
//     - if no match: respond with status `5xx` (Server internal error)
// - Load the selected server block
// - Search for the `location` pointed by the `request-target`
//     - If there is a match, proceed with the according processing (GET/ POST/DELETE, with CGI maybe) and location configuration
//     - Otherwise, return status `404` Not Found
}