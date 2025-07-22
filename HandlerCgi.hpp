/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sbandaog <sbandaog@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 14:54:18 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/19 02:48:07 by sbandaog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HANDLERCGI_HPP
# define HANDLERCGI_HPP

# include <iostream>
# include <map>
# include "Request.hpp"
# include "defs.hpp"
# include <unistd.h>
# include <sys/wait.h>
# include <ctime>

class Response;

class HandlerCgi
{
    public:
        struct CgiData
        {
            std::string method;           // Méthode HTTP (GET, POST, etc.)
            std::string host;             // Hôte (ex: www.example.com)
            std::string ip_address;       // Adresse IP du client
            int port;                     // Port (ex: 80, 443)
            std::string path;             // Chemin de la requête (ex: /index.html)
            std::string query;            // Paramètres de requête (ex: ?id=10)
            std::string script_path;      // Chemin du script si applicable
            std::string extra_path;       // Chemin supplémentaire
            std::string root;             // Répertoire racine (root directory)
            std::string cgi_bin;
        };
        
        HandlerCgi(const Request &request, Response &response, CgiData &data, HttpStatusCode& status_code);
        ~HandlerCgi();
        void handleCgi();
        bool    isLocalRedir() const { return local_redir_response_; }
        
        
    private:
        HandlerCgi(const HandlerCgi& copy);
        HandlerCgi&  operator=(const HandlerCgi& rhs);
        
        const Request &request_;
        Response &response_;
        CgiData &cgi_data_;
        HttpStatusCode& status_code_;
    
        std::map <std::string,std::string> env_cgi_;
        std::string stdout_cgi_;
        std::string script_filename_;

        bool parseTypeCgi_(std::string &line);
        bool parseLocationCgi_(std::string &line);
        bool parseStatusCgi_(std::string &line,bool &is_status);
        bool parseHeaderCgi(std::string &line);
        void checkTypeResponse(bool &status);

        int reading_pipe_[2];
        int writing_pipe[2];
        bool    post_request_;
        bool    read_done_;
        bool    write_done_;
        bool    cgi_exited_;
        pid_t   pid_;
        bool    document_response_;
        bool    local_redir_response_;
        bool    client_redir_response_;
        bool    client_redir_response_with_doc_;

        static const time_t TIMEOUT_SECONDS_;
        static const size_t BUFFER_SIZE_ = 4096;

        void parseStdoutCgi_();

        void initEnvCgi_();

        void executeCgi_();
        void childProcess_();
        void parentProcess_();
        void writeToCgiInput_(size_t& start, std::string& buffer);
        void readCgiOutput_();
        void checkCgiExecution_();
        void cgiExecutionCleanup_();
        bool cgiExecutionSetup_();
};

#endif