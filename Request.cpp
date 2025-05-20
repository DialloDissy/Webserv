/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/20 19:23:29 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#define BUFFER_SIZE 1024

const std::string Request::array_header_fields_[] = 
{
    "Accept"
    "Accept-Charset"
    "Accept-Encoding"
    "Accept-Language"
    "Accept-Ranges"
    "Allow"
    "Cache-Control"
    "Connection"
    "Content-Encoding"
    "Content-Language"
    "If-Match"
    "If-None-Match"
    "Proxy-Authenticate"
    "Trailer"
    "Transfer-Encoding"
    "Upgrade"
    "Vary"
    "Via"
    "Warning"
    "WWW-Authenticate"
    "Expect"
};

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
        // if(count_word != 1)
        //     return (false);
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
            std::string second_word;
            std::istringstream chunkvalue(token);
            std::string third_word;
            
            chunkvalue >> subchunk>>second_word>>third_word;
            
            std::cout << "-------------:" << subchunk << std::endl;
            
            std::cout << "------------:" << second_word << std::endl;
            std::cout << "------------:" << third_word << std::endl;
            
            
            // while(chunkvalue>>subchunk)
            // {
            //     std::cout << "subchunk:" << subchunk << std::endl;
            //     if(subchunk == "," )
            //     {
            //         std::streampos pos = iss.tellg();
            //         std::string next_word;
                    
            //         std::cout << "Mot suivant : " << next_word << std::endl;
            //         iss.seekg(pos);
            //     }
            // }
                // return(false);
            if(array_header_fields_->find(token_key) && count_word > 1 )
                header_fields_[token_key]+= token;
            else 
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
    
    // int j = 0;
    while (getLineCRLF_()) 
    {
        
        switch (parse_status_)
        {
            case REQUEST_LINE_:
                break;
            // if(!parseRequestLine_())
            // return(false);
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
