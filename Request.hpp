/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sbandaog <sbandaog@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 14:45:57 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/19 04:12:54 by sbandaog         ###   ########.fr       */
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
# include "defs.hpp"
# include <cstring>
# include <algorithm>
# include <ctime>
# include <sys/epoll.h>
# include "ClientState.hpp"

class Client;

class Request
{
    public:
        Request(ClientState& client_state);
        ~Request();
        
        enum ParseStatus {
            REQUEST_LINE_,
            HEADER_FIELDS_,
            BODY_,
            DONE_,
        };
        
        bool parse(uint32_t event_mask);

        // Getters

        bool    getHeaderField(const std::string& field_name, std::string& field_value) const {return (header_fields_.count(field_name) ? field_value = header_fields_.at(field_name), true : false); }
        const std::map<std::string,std::string>&   getHeaderFieldMap() const { return header_fields_; };
        const std::string& getMessageBody() const { return message_body_; }
        const std::string& getMethod() const { return method_;}
        const std::string& getHttpVersion() const { return http_version_; }
        const std::string& getPath() const { return path_; }
        const std::string& getHost() const { return host_; }
        const std::string& getQuery() const { return query_; }
        int    getParseStatus() const { return parse_status_; }
        
        // Public constants
        
        static const char*  TRANSFER_ENCODING_FIELDNAME;
        static const char*  HOST_FIELDNAME;
        static const char*  CONTENT_LENGTH_FIELDNAME;
        static const char*  CONTENT_TYPE_FIELDNAME;
        static const char*  TRAILER_FIELDNAME;
        
        
    private:
        Request(const Request &other);
        Request& operator=(const Request & rhs);

        // Client Data
        ClientState&  client_state_;
        HttpStatusCode& status_code_;
        
        std::map<std::string,std::string> header_fields_;
        std::string message_body_;


        // Request Line data
        std::string method_;
        std::string path_;
        std::string host_;
        std::string query_;
        std::string http_version_;

        bool parseRequestLine_();
        bool parseHeaderFields_();
        int parseBody_();

        enum ParseBodyStatus {
            ERROR_,
            NEED_MORE_DATA_,
        };

        enum ParseBodyChunkStatus {
            READ_ENCODING_,
            READ_SIZE_,
            READ_DATA_,
            READ_TRAILER_,
            READ_DONE_,
            NB_DECODE_STATE_
        };
        
        size_t  header_block_size_;
        int parse_status_;
        int decode_state_;
        unsigned int chunk_size_;
        long byte_needed_;
        std::string line_, buffer_;
        
        int getLineCRLF_();

        bool    parseTransferEncoding_(int& status);
        bool    parseBodyChunkReadSize_(int& status);
        bool    isAllowedTrailerHeader_(const std::string& line);
        bool    parseBodyChunkTrailer_(int& status);
        bool    parseBodyChunkData_(int& status);
        bool    parseBodyChunkFinalRoutine_(int& status);
        int getBodyByTransferEncoding_();

        int getBodyByContentLength_();

        void    reset_();
       
        static const size_t BUFFER_SIZE_;

        static const std::string array_header_fields_[];
        
        static const char SP_;
        static const char CR_;
        static const char LF_;
        
        static const char* OWS_;
        static const char* CRLF_;
        static const char*  CHUNKED_;
};
    
#endif