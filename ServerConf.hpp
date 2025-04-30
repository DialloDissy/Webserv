/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConf.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/04/16 16:54:06 by sidiallo          #+#    #+#             */
/*   Updated: 2025/04/16 19:42:28 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONF_HPP
# define SERVERCONF_HPP
# include <iostream>
# include <map>
# include <vector>
# include <fstream>
# include <exception>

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

        // Access to keyword dictionary
        static const std::map<std::string, bool>& getValidKeys();

        
        private:
            std::map<std::string,unsigned int> listen_; // TODO: attention overflow int
            // TODO: peut-etre gerer la limite port TCP dans le parsing
            std::string server_name_;
            int         client_max_body_size_;
            std::string allowed_methods_;
            std::string root_;
            std::string autoindex_;
            std::map<unsigned int, std::string> error_pages_;
            std::map<std::string, std::map<std::string,std::string> > location_;
            bool    parse_status_;
            int     parse_state_;
            
            enum ParseState {
                PARSE_ERROR_ = -1,
                PARSE_NORMAL_STATE,
                PARSE_LOCATION_ONGOING_
            };
            
            // Checks if a string is a valid keyword
            static bool isValidKeyword_(const std::string& keyword);

            bool        parseConf_(std::ifstream& ifs);
            void        parseLocationEntry_(const std::string& line);
            std::string startNewLocation_(std::stringstream& ss);
            bool        isValidLocationDirective_(const std::string& keyword);
            std::string addLocationDirective_ (const std::string& key, const std::string& line);

            std::string handleRoot(const std::string& line);
            std::string handleIndex(const std::string& line);
            std::string handleAutoindex(const std::string& line);
            std::string handleAllowedMethods(const std::string& line);
            std::string handleReturn(const std::string& value);

            bool        isValidURL(const std::string& url);
    
};


#endif