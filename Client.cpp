#include "Client.hpp"
#include "Logger.hpp"

const Client::HttpStatus Client::HTTP_STATUS_CODES_[] = {
    {200, "OK"},
    {400, "Bad Request"},
    {404, "Not Found"},
    {405, "Not implemented"},
};

Client::Client(const ServerConf::List& confs):
    status_code_(0),
    is_parsing_request_(true),
    socket_fd_(-1),
    connection_alive_(true),
    client_request_(status_code_),
    client_response_(client_request_, status_code_, confs)
{   
}

Client::Client(int socket_fd, const ServerConf::List& confs):
    status_code_(0),
    is_parsing_request_(true),
    socket_fd_(socket_fd),
    connection_alive_(true),
    client_request_(status_code_),
    client_response_(client_request_, status_code_, confs)
{   
}

Client::~Client(){};
// Client::Client(const Client &other)
// {
//     *this = other;
// }

// Client &Client::operator=(const Client &rhs)
// {
//     if(this != &rhs)
//     {
//         is_parsing_request_ = rhs.is_parsing_request_;
//         error_code_ = rhs.error_code_;
//         client_request_ = rhs.client_request_;
//     }
//     return(*this);
// }

void    Client::parseRequest()
{
    if (!is_parsing_request_)
        return ;
    is_parsing_request_ =  client_request_.testRequest(socket_fd_);
    if (status_code_) {
        Logger::log(LOG_WARN) << "HTTP request parsing: error " << status_code_;
    }
}

bool    isValidStatusCode(unsigned int code)
{
    return (code >= 100 && code <= 599);
}

std::string    Client::getStatusReason_(int status) const
{
    static const int    size = sizeof(HTTP_STATUS_CODES_) / sizeof(HTTP_STATUS_CODES_[0]);
    
    for (int i = 0; i <size; i++)
    {
        if (HTTP_STATUS_CODES_[i].status == status) {
            return HTTP_STATUS_CODES_[i].reason;
        }
    }
    return "Unknown Reason";
}

void    Client::respondRequest()
{
    if (is_parsing_request_)
        return ;
    if (status_code_ && !isValidStatusCode(status_code_))
        status_code_ = 500;
    
    // responsee...
    is_parsing_request_ = client_response_.respond(socket_fd_, connection_alive_);
}

bool Client::connectionAlive() const
{
    return (connection_alive_);
}