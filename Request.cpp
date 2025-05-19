/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/15 14:23:55 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#define BUFFER_SIZE 1024


const char  Request::SP_ = ' ';
// const char  Request::CR_ = '\r';
const char  Request::CR_ = '^';
const char  Request::LF_ = '\n';

Request::Request(): parse_status_(REQUEST_LINE_)
{   
}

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


bool Request::parseRequestLine_()
{

    // Skipping CRLF
    if (line_.empty())
        return true;

    std::string token, request_line;
    std::istringstream iss(line_);

    getline(iss, method_, SP_);
    getline(iss, request_uri_, SP_);
    if (!isValidURI(request_uri_)) {
        return false;
    }
    getline(iss, http_version_);
    if (!iss.eof()){ // there is something again after http_version
        return false;
    }
    std::istringstream iss_http_ver(http_version_);
    getline(iss_http_ver, token, '/');
    if (token != "HTTP") {
        return false;
    }
    getline(iss_http_ver, token);
    if (token != "1.1") {
        return false;
    }
    std::cout << "Parsing result:" << std::endl;
    std::cout << "  - method: '" << method_ << "'" << std::endl;
    std::cout << "  - request_uri: '" << request_uri_ << "'" << std::endl;
    std::cout << "  - http_version: '" << http_version_ << "'" << std::endl;

    parse_status_ = HEADER_FIELDS_;
    return true;
}

bool Request::testRequest( char const *av)
{
    char buff[BUFFER_SIZE];
    ssize_t read_fd;
    int socket_fd = open(av,O_NONBLOCK , O_RDONLY );
    if(socket_fd < 0)
        return(false);

    read_fd = read(socket_fd,buff, BUFFER_SIZE);
    if(read_fd < 0)
        return(false);
    buffer_ = buff;

    int j = 0;
    while (getLineCRLF_()) {

        switch (parse_status_)
        {
            case REQUEST_LINE_:
                if(!parseRequestLine_())
                    return(false);
                break;
            case HEADER_FIELDS_:
                // if(!parseHeaderFields_())
                    // return(false);
                break;
            default:
                break;
        
        }
    std::cout<< "line " << j++ << ":" << line_ <<std::endl;  
    line_.clear();
        
    }
    if (parse_status_ == BODY_)
      ;  // if(!parseBody_())
        //     return(false);
    // std::cout<< buffer_ <<std::endl;  
    
    return(true);
    
}

int Request::getLineCRLF_()
{
    if (iss_.str().empty()) {
        iss_.str(buffer_);
    }

    std::string chunk;
    while (getline(iss_, chunk, '\n')) {
        line_ += chunk;
        char last = chunk[chunk.length() - 1];
        if(last == '^' && !iss_.eof()) { // CRLF reached
            line_.erase(line_.length()-1);
            return 1;
        }
        if(!iss_.eof())
            line_ += '\n';
    }
    iss_.clear();
    return 0;
}
