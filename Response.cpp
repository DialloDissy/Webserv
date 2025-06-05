#include "Response.hpp"


Response::Response(std::vector<ServerConf>& conf): conf_(conf), routing_index_(-1)
{   
}

Response::~Response(){};

bool  Response::respond(int socket_fd,int &error_code,bool &connection_alive)
{
    (void)error_code;
    (void)socket_fd;
    connection_alive = false;
    routing_();

    return false;
}

void Response::routing_()
{
    for(int i = 0; i < conf_.size();i++)
    {
        if(conf_[i]. ==  "localhost")
    }
}