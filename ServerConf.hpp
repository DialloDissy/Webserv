/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConf.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/04/16 16:54:06 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/03 12:03:59 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONF_HPP
# define SERVERCONF_HPP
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
# include <set>
# include "defs.hpp"


class ServerConf
{
    public:
        ServerConf();
        ~ServerConf();
        ServerConf(const ServerConf &other);
        ServerConf& operator=(const ServerConf & rhs);
        ServerConf(std::ifstream& ifs);
    

        class ParsingConfException: public std::exception {
            public:
                virtual const char*	what() const throw();
        };
        
        static const unsigned int  MAX_REQUEST_LINE_SIZE;
        static const unsigned int  MAX_HEADER_SIZE;
        static const unsigned int  MAX_BODY_SIZE;
        
        
        // Keywords

        static const char* KEY_INDEX;
        static const char* KEY_LISTEN;
        static const char* KEY_SERVER_NAME;
        static const char* KEY_CLIENT_MAX_BODY_SIZE;
        static const char* KEY_ALLOWED_METHODS;
        static const char* KEY_ROOT;
        static const char* KEY_ERROR_PAGE;
        static const char* KEY_AUTOINDEX;
        static const char* KEY_RETURN;
        static const char* KEY_LOCATION;
        static const char* KEY_CGI;
        static const char* KEY_UPLOAD;

        
        // Access to keyword dictionary
        // static const std::map<std::string, bool>& getValidKeys();
        
        typedef std::vector<ServerConf> List;
        struct Location
        {
            std::string                         root;
            std::string                         index;
            std::string                         autoindex;
            std::string                         allowed_methods;
            std::string                         redir;
            std::string                         upload;
            std::map<std::string, std::string>  cgi;
            
            bool                hasDirective(const std::string& key) const;
            void                setDirective(const std::string& key, const std::string& value);
            // const std::string&  getDirective(const std::string& key) const;
        };
        
        typedef std::map<std::string, Location> LocationMap;
        typedef std::map<HttpStatusCode, std::string> ErrorPagesMap;
        typedef std::multimap<std::string, unsigned int> ListenMap;
        
        static std::string  getStatusReason(int status);
        static bool         listenPairExists(const ListenMap& listen_map, const std::string& ip_addr, unsigned int port);
        
        
        std::vector<unsigned int>   getPortByIPAdress(const std::string& ip_addr) const;
        const std::string&          getServerNames() const { return server_name_; }
        const std::string&          getAllowedMethode() const { return allowed_methods_; }
        const ListenMap&            getListenMap() const { return listen_; }

        
        const ErrorPagesMap&    getErrorPagesMap() const { return error_pages_; }
        
        const LocationMap&  getLocations() const { return location_; }; 
        const std::string&  getRoot() const { return root_; };
        bool                isWithinUploadLocations(const std::string& path) const;
        
        private:
            ListenMap listen_; // TODO: attention overflow int
            // TODO: peut-etre gerer la limite port TCP dans le parsing
            std::string autoindex_;
            bool    parse_status_;
            std::string server_name_;
            int         client_max_body_size_;
            std::string allowed_methods_;
            std::string root_;
            std::string index_;
            ErrorPagesMap error_pages_;
            std::set<std::string> upload_locations_;
            LocationMap location_;
                int     parse_state_;
            
            enum ParseState {
                PARSE_ERROR_ = -1,
                PARSE_NORMAL_STATE_,
                PARSE_LOCATION_ONGOING_
            };
            
            // Checks if a string is a valid keyword
            static bool isValidKeyword_(const std::string& keyword);

            bool        parseConf_(std::ifstream& ifs);
        void handleServerName_(std::string line);
        void handleListen_(std::string line);
        bool  intType(const std::string &port);
        void clientBodySize(std::string line);
        // std::string handleIndex_(std::string line);        
        // std::string handleRoot(std::string line);        
        // std::string handleMethods_(std::string line);
        void handleErrorPage_(std::string line);            void        parseLocationEntry_(const std::string& line);
            std::string startNewLocation_(std::stringstream& ss);
            bool        isValidLocationDirective_(const std::string& keyword);
            std::string addLocationDirective_ (const std::string& key, const std::string& line);
            void        generateDefaultLocation_();

            std::string handleRoot_(const std::string& value);
            std::string handleIndex_(const std::string& line);
            std::string handleAutoindex_(const std::string& value);
            std::string handleMethods_(const std::string& value);
            std::string handleReturn_(const std::string& value);
            std::string handleUpload_(const std::string& value);
            std::string handleCGI_(const std::string& value);

        typedef struct {
            int status;
            const std::string reason;
       } HttpStatus;
       static const  HttpStatus    HTTP_STATUS_CODES_[];
       
    
};


#endif