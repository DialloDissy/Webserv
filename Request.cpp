/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/14 15:15:14 by sidiallo         ###   ########.fr       */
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


static bool headerFieldLine(std::string  header_field)
{
    std::cout<<header_field<< std::endl;
    std::string line;
    int i = 0;
    std::istringstream iss(header_field);
    while(getline(iss,line,':'))
    {
        // while(iss>>line)
        //     std::cout<<i++<<std::endl;
        i++;
    }
    return(true);
}

static std::string addString(std::string add_token,std::string token)
{
    if(!add_token.empty())
        return(add_token+'\n'+token);
    else 
        return(token);
}


// static bool doubleReturnLine(std::string token)
// {
//     if (!token.empty()) {
//         char last = token.back();
//         std::cout << last << std::endl;
//         return (last == '\r');
//     }
//     return false;
// }

// split pk pas 

static bool findCRLine(std::string &token)
{
        char last = token[token.length() - 1];
        // std::cout<<last<<std::endl;
        if(last == '^')
        {
            std::cout<< last << std::endl;
            return(true);
        }
        return(false);
}

bool Request::parseHeaderFields_(std::istringstream &iss)
{
    std::string token;
    // int count_crlf = 0;
    // int i = 0;
    std::string add_token ;
    while(std::getline(iss, token,'\n'))
    {
        if (!token.empty())
        {
            if(token == "^")
                break;
            else if(findCRLine(token))
            {
                if(!headerFieldLine(token))
                    return(false);
                // add_token = token;
            }
            else
            { 
                add_token = addString(add_token, token); 
                std::cout<<add_token<<std::endl;
            }
        }
    }
    return(true);
}















// bool Request::parseHeaderFields_(std::istringstream &iss)
// {
//     std::string token;
//     int count_crlf = 0;
//     int i = 0;
//     while(std::getline(iss, token,'^')) // a changer en \r
//     {
//         std::string line;
//         int flag = 0;
//         line += token;
//         if(token.empty())
//             flag = 1;
//         i++;
//         std::getline(iss,token,'\n');
//         if(token.empty())
//         {
//             count_crlf++;
//             if (count_crlf == 2 && flag)
//                 return false;
//             else if (count_crlf == 2)
//                 count_crlf = 0;
//             if(count_crlf < 2 && !flag)
//                 if(!headerFieldLine(line))
//                     return(false);
//             // count_crlf += 1;
//             // if(count_crlf == 2)
            
//         }
//         else if (token[token.size() - 1] == '^'){
//             line += 
//         }
            
//     }
//     return(true);
// }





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
    std::string buffer (buff,read_fd);
    
    // std::cout<< buffer <<std::endl;

    std::istringstream iss(buffer);
    
    // if(!parseRequestLine_(iss))
    //     return(false);
    if(!parseHeaderFields_(iss))
        return(false);
    // if(!parseBody_(iss))
    //     return(false);
    
    return(true);
    
}
