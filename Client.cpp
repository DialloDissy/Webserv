#include "Client.hpp"
#include "Logger.hpp"

// const Client::HttpStatus Client::HTTP_STATUS_CODES_[] = {
//     {100, "Continue"},
//     {101, "Switching Protocols"},
//     {200, "OK"},
//     {201, "Created"},
//     {202, "Accepted"},
//     {203, "Non-Authoritative Information"},
//     {204, "No Content"},
//     {205, "Reset Content"},
//     {206, "Partial Content"},
//     {300, "Multiple Choices"},
//     {301, "Moved Permanently"},
//     {302, "Found"},
//     {303, "See Other"},
//     {304, "Not Modified"},
//     {305, "Use Proxy"},
//     {307, "Temporary Redirect"},
//     {308, "Permanent Redirect"},
//     {400, "Bad Request"},
//     {401, "Unauthorized"},
//     {403, "Forbidden"},
//     {404, "Not Found"},
//     {405, "Method Not Allowed"},
//     {406, "Not Acceptable"},
//     {408, "Request Timeout"},
//     {409, "Conflict"},
//     {410, "Gone"},
//     {411, "Length Required"},
//     {413, "Payload Too Large"},
//     {414, "URI Too Long"},
//     {415, "Unsupported Media Type"},
//     {417, "Expectation Failed"},
//     {426, "Upgrade Required"},
//     {500, "Internal Server Error"},
//     {501, "Not Implemented"},
//     {502, "Bad Gateway"},
//     {503, "Service Unavailable"},
//     {504, "Gateway Timeout"},
//     {505, "HTTP Version Not Supported"}
// };


Client::Client(int socket_fd, const ServerConf::List& confs):
    status_code_(0),
    socket_fd_(socket_fd),
    connection_alive_(true),
    last_activity_(std::time(0)),
    client_request_(),
    client_response_(confs)

{
}

// Copy constructor
Client::Client(const Client& other)
    : status_code_(other.status_code_),
      socket_fd_(other.socket_fd_),
      connection_alive_(other.connection_alive_),
      last_activity_(other.last_activity_),
      client_request_(other.client_request_),
      client_response_(other.client_response_)
{
}

Client::~Client(){};
// Client::Client(const Client &other)
// {
//     *this = other;
// }

// Client &Client::operator=(const Client &rhs)
// {
//     if (this != &rhs)
//     {
//         status_code_ = rhs.status_code_;
//         socket_fd_ = rhs.socket_fd_;
//         connection_alive_ = rhs.connection_alive_;
//         client_request_ = rhs.client_request_;
//         client_response_ = rhs.client_response_;
//         last_activity_ = rhs.last_activity_;
//     }
//     return *this;
// }

void    Client::parseRequest(struct epoll_event ev)
{
    Logger::log(LOG_DEBUG) << "Client::parseRequest() called";
    client_request_.parse(socket_fd_, status_code_, last_activity_, ev);
    std::cout << "nEW message" << std::endl;
    connection_alive_ = !client_request_.connectionClosed();
    if (status_code_) {
        Logger::log(LOG_WARN) << "HTTP request parsing: error " << status_code_;
    }
}

bool    isValidStatusCode(unsigned int code)
{
    return (code >= 100 && code <= 599);
}

// std::string    Client::getStatusReason_(int status)
// {
//     static const int    size = sizeof(HTTP_STATUS_CODES_) / sizeof(HTTP_STATUS_CODES_[0]);
    
//     for (int i = 0; i <size; i++)
//     {
//         if (HTTP_STATUS_CODES_[i].status == status) {
//             return HTTP_STATUS_CODES_[i].reason;
//         }
//     }
//     return "Unknown Reason";
// }

void    Client::respondRequest( struct epoll_event ev, int epoll_fd)
{
    if (status_code_ && !isValidStatusCode(status_code_))
        status_code_ = 500;
    
    // responsee...
    Logger::log(LOG_TRACE) << (client_request_.getHeaderFieldMap().empty() ? "client_request eader field empty" : "client request header field non empty");
    client_response_.respond(client_request_, socket_fd_, status_code_, last_activity_, connection_alive_, ev, epoll_fd);
}

bool Client::connectionAlive() const
{
    return (connection_alive_);
}