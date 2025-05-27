/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 14:45:57 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/21 16:04:41 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef REQUEST_HPP
# define REQUEST_HPP
# include <iostream>
# include <map>
# include <vector>
# include <stdlib.h>
# include <string>
# include <sstream>
# include <fstream>
# include <exception>
# include <sstream>
# include <string>
# include <cstdlib>
# include <cctype>
# include <sstream>
# include <stdlib.h>
# include <limits.h>
# include <sys/stat.h>
# include <fcntl.h>
# include <unistd.h>
# include "utils.hpp"
# include <cstring>

class Request
{
    public:
        Request();
        ~Request();
        Request(const Request &other);
        Request& operator=(const Request & rhs);
        
        std::string getHeaderField(const std::string& field_name) {return (header_fields_.count(field_name) ? header_fields_[field_name] : ""); }
        const std::string &getMessageBody() const { return message_body_; }
        const std::string &getMethod() const { return method_;}
        const std::string &getHttpVersion() const { return http_version_; }
        const std::string &getRequestUri() const { return request_uri_; }
        bool testRequest(char const *av);
        
        
        
        
        
        private:
        std::map<std::string,std::string> header_fields_;
        std::string message_body_;
        std::string method_;
        std::string http_version_;
        std::string request_uri_;
        bool parseRequestLine_();
        bool parseHeaderFields_();
        int parseBody_();
        
        enum ParseStatus {
            REQUEST_LINE_,
            HEADER_FIELDS_,
            BODY_,
            DONE_,
        };

        enum ParseBodyStatus {
            ERROR_,
            NEED_MORE_DATA_
        };
        
        int parse_status_;
        std::string line_, buffer_;
        
        int getLineCRLF_();

        int decodeChunked();
        bool    parseTransferEncoding_();
        int getBodyByTransferEncoding_();
        int getBodyByContentLength_();
        
        static const std::string array_header_fields_[];
        
        static const char SP_;
        static const char CR_;
        static const char LF_;

        static const char*  TRANSFER_ENCODING_;
};
    
    #endif
    