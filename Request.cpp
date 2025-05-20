/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/15 18:29:39 by sidiallo         ###   ########.fr       */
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
}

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

// static bool findCRLine(std::string &token)
// {
//         char last = token[token.length() - 1];
//         // std::cout<<last<<std::endl;
//         if(last == '^')
//         {
//             std::cout<< last << std::endl;
//             return(true);
//         }
//         return(false);
// }

bool Request::parseHeaderFields_()
{
    std::istringstream iss (line_);
    std::string subchunk;
    std::string token;
    int count_word = 0;
    int i = 0;
    std::string token_key;
    // bool same_token_key = false;
    
    
    if(line_.empty())
    {
        if(header_fields_.empty())
                return(false);
        else
        {
            parse_status_ = BODY_;
            return (true);
        }
    } 
    while(std::getline(iss, token,':'))
    {
        i ++;
        // std::cout<<"le token numero :"<<i<<"  string numero : "<<token<<std::endl;
        std::istringstream chunk(token);
        while(chunk>>subchunk)
            count_word++;
        if(count_word != 1)
            return (false);
        if(i > 2)
            return(false);
        if(i == 1)
        {
            if(header_fields_.count(token) > 0)
                // same_token_key = true;
                return(false);
            else 
                header_fields_[token];
            token_key = token;
        }
        else if(i == 2)
        {
            // if(same_token_key)
            // {
            //     header_fields_[token_key]+=",";
            //     header_fields_[token_key]+= token;
            // }    
            // else 
                header_fields_[token_key] = token;
        }
        // same_token_key = false;
        // std::cout<<"count word  dans le token ["<<i<<"] :"<<count_word<<std::endl;
        count_word = 0;
        
        // if(count_word != 1)
        //     return(false);

    }
    // std::cout<<"-----------------------------------"<<std::endl;
    return(true);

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
    int socket_fd = ::open(av,O_NONBLOCK , O_RDONLY );
    if(socket_fd < 0)
    return(false);
    
    read_fd = ::read(socket_fd,buff, BUFFER_SIZE);
    if(read_fd < 0)
      return(false);
    buffer_ = std::string(buff, read_fd);

    
    // int j = 0;
    while (parse_status_ != BODY_ && getLineCRLF_()) 
    {
        
        switch (parse_status_)
        {
            case REQUEST_LINE_:
                if(!parseRequestLine_())
                    return(false);

                break;
            case HEADER_FIELDS_:
                if(!parseHeaderFields_())
                    return(false);
            default:
                break;
            
        }
        // std::cout<< "line " << j++ << ":" << line_ <<std::endl; 
        line_.clear();

    }
    std::map<std::string,std::string>::iterator it;
    int a = 0;
    for (it = header_fields_.begin(); it != header_fields_.end(); ++it) 
    {
        std::cout << "num : "<<a<<" "<< it->first << ": " << it->second << std::endl;
        a++;
    }
    
    
    if (parse_status_ == BODY_)
        std::cout<< "body"<<std::endl;  
    ;  // if(!parseBody_())
    //     return(false);
    std::cout << "Yo!" << std::endl;
    std::string line2;
    while (getline(iss_, line2))  {
        std::cout << line2 << std::endl;
    }
    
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
