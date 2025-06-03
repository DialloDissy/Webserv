#include "Response.hpp"

Response::Response()
{   
}

Response::~Response(){};
Response::Response(const Response &other)
{
    *this = other;
}

Response &Response::operator=(const Response &rhs)
{
    if(this != &rhs)
    {

    }
    return(*this);
}

bool  Response::respond(int socket_fd,int &error_code,bool &connection_alive)
{
    (void)error_code;
    (void)socket_fd;
    connection_alive = false;
    return false;
}