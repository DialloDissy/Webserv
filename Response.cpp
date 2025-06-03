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
