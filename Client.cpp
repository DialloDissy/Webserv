#include "Client.hpp"
#include "Logger.hpp"

Client::Client(int socket_fd, const ServerConf::List& confs):
    state_(),
    request_(state_),
    response_(state_, request_, confs)
{
    state_.connection_alive = true;
    state_.socket_fd = socket_fd;
    state_.status_code = 0;
    state_.last_activity = std::time(0);
}

Client::~Client() {
}

void    Client::parseRequest(struct epoll_event ev)
{
    Logger::log(LOG_DEBUG) << "Client::parseRequest() called";
    request_.parse(ev);
    std::cout << "nEW message" << std::endl;
    if (state_.status_code) {
        Logger::log(LOG_WARN) << "HTTP request parsing: error " << state_.status_code;
    }
}

bool    isValidStatusCode(unsigned int code)
{
    return (code >= 100 && code <= 599);
}

void    Client::respondRequest( struct epoll_event ev, int epoll_fd)
{
    if (state_.status_code && !isValidStatusCode(state_.status_code))
       state_.status_code = 500;
    
    // responsee...
    response_.respond(ev, epoll_fd);
}

void    Client::handleRequest( struct epoll_event ev, int epoll_fd ) {
    request_.parse(ev);
    response_.respond(ev, epoll_fd);
}

bool Client::connectionAlive() const
{
    return (state_.connection_alive);
}