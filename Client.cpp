#include "Client.hpp"
#include "Logger.hpp"

Client::Client(int socket_fd, const ServerConf::List& confs):
    state_(),
    start_time_(std::time(0)),
    request_(state_),
    response_(state_, request_, confs)
{
    state_.connection_alive = true;
    state_.socket_fd = socket_fd;
    state_.status_code = 0;
}

Client::~Client() {
}

void    Client::handleRequest(uint32_t event_mask, int epoll_fd ) {
    request_.parse(event_mask);
    response_.respond(event_mask, epoll_fd);
}

bool Client::connectionAlive() const
{
    return (state_.connection_alive);
}