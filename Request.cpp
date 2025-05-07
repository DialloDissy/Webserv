/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/07 16:44:40 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#define BUFFER_SIZE 1024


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


bool Request::testRequest(const char *fd)
{
    char buff[BUFFER_SIZE];
    ssize_t read_fd;
    int socket = open(fd,O_NONBLOCK , O_RDONLY );
    if(fd < 0)
        return(false);

    read_fd = read(socket,buff, BUFFER_SIZE);
    if(read_fd < 0)
        return(false);
    std::string buffer = buff;
    
    
    return(true);
    
}
