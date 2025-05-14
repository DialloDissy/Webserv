/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/12 16:39:37 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#define BUFFER_SIZE 1024


const char  Request::SP_ = ' ';
// const char  Request::CR_ = '\r';
const char  Request::CR_ = '+';
const char  Request::LF_ = '\n';

Request::Request(){};
Request::~Request(){};
Request::Request(const Request &other)
{
    *this = other;
};

Request &Request::operator=(const Request &rhs)
{
    if(this != &rhs)
    {
        header_fields_ = rhs.header_fields_;
        message_body_ = rhs.message_body_;
        method_ = rhs.method_;
        http_version_ = rhs.http_version_;
        request_uri_ = rhs.request_uri_;
    }
    return(*this);
}


bool Request::parseRequestLine_(std::istringstream &iss)
{
    std::string token, request_line;

    // Skipping CRLF
    while (getline(iss, token, CR_)) {
        // <- maybe check for getline fail
        if (!token.empty()) {
            return false;
        }
        getline(iss, token, LF_) ;
        if (!token.empty()) {
            return false;
        }
        // <- maybe check for getline fail again
        
    }

    getline(iss, token, SP_);
    method_ = token;
    getline(iss, token, SP_);
    request_uri_ = token;
    getline(iss, token, CR_);
    http_version_ = token;
    getline(iss, token, LF_);
    if (!token.empty()){
        return false;
    }
    std::cout << "Parsing result:" << std::endl;
    std::cout << "  - method: " << method_ << std::endl;
    std::cout << "  - request_uri: " << request_uri_ << std::endl;
    std::cout << "  - http_version: " << http_version_ << std::endl;

    return true;
}

bool Request::testRequest(const char *av)
{
    char buff[BUFFER_SIZE];
    ssize_t read_fd;
    int socket_fd = open(av,O_NONBLOCK , O_RDONLY );
    if(socket_fd < 0)
        return(false);

    read_fd = read(socket_fd,buff, BUFFER_SIZE);
    if(read_fd < 0)
        return(false);
    std::string buffer (buff, read_fd);
    
    std::cout<< buffer <<std::endl;

    std::istringstream iss(buffer);
    
    if(!parseRequestLine_(iss))
        return(false);
    // if(!parseHeaderFields_(iss))
    //     return(false);
    // if(!parseBody_(iss))
    //     return(false);
    
    return(true);
    
}
