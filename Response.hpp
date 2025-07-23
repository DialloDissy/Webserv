/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Response.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/03 14:16:42 by sidiallo          #+#    #+#             */
/*   Updated: 2025/06/03 15:14:21 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef RESPONSE_HPP
# define RESPONSE_HPP

# include <iostream>
# include <ctime>
# include <queue>
# include "Request.hpp"
# include "ServerConf.hpp"
# include "defs.hpp"
# include "HandlerCgi.hpp"
# include "ClientState.hpp"

class Client;

class Response
{
    public:
        Response(ClientState& client_state, const Request& request, const ServerConf::List& confs);
        ~Response();

        struct MimeType {
            const char* extension;
            const char* mime;
        };

        bool respond(uint32_t event_mask, int epoll_fd);

        // Getters
        std::string getMessageBody(){return message_body_;}

        // Setters

        bool    addHeaderField(std::string field_name, const std::string& value);
        void    setMessageBody(std::string &message);
        void    setCgiMsgStatus(std::string &message_status){cgi_msg_status = message_status;}
        void    addCookie(const std::string& cookie) { cookies_.push_back(cookie); }

    private:
        Response(const Response &other);
        Response& operator=(const Response & rhs);
        
        typedef std::map<std::string, std::string>  HeaderValueMap;

        typedef enum {
            PARSE_STRICT_ = 1,
            PARSE_LENIENT_ = 0,
            PARSE_DEFAULT_ = PARSE_STRICT_
        } ParseStrictness;

        // Internal constants

        static const char*                  GET_;
        static const char*                  POST_;
        static const char*                  DELETE_;
        static const char*                  OWS_;
        static const char*                  CRLF_;
        static const MimeType               MIMES_TYPES_[];
        static const time_t                 TIMEOUT_SECONDS_;

        static const size_t                 BUFFER_SIZE_;


       // Client Data
       ClientState&   client_state_;
        HttpStatusCode& status_code_;
        
        
        // Request Data
        
        const Request&              request_;
        std::string                 method_;
        std::string                 host_;
        std::string                 path_;
        std::string                 query_;
        int                         port_;
        std::string                 ip_address_;
        
        // Server Conf Data
        int                                 server_index_;
        const ServerConf::List&             confs_;
        const ServerConf::Location*         location_;
        std::string                         location_route_;
        std::string                         target_path_;

        // Response Dataext
        std::map<std::string, std::string>  header_fields_;
        std::string                         message_body_;
        ResourceType                        request_resource_type_intent_;
        std::string                         location_header_;

        std::string                         response_;
        std::queue<std::string>             responses_;

        bool                                is_cgi;
        std::string                         cgi_msg_status;
        bool                                rerouting_;
        bool                                currently_registered_for_epollout_;
        std::vector<std::string>            cookies_;
        
        std::string                         location_field_;
        

        void    routing_();
        void    parseAbsoluteFormURI_(const std::string& request_target);
        void    parseOriginFormURI_(const std::string& request_target);
        void    applyMethod_();
        bool    hasCgiExtension_(std::string &extra_path,std::string &script_path,std::string &root, std::string& cgi_bin);
        void    initDataCgi_(HandlerCgi::CgiData &cgi_data, std::string& script_path, std::string& extra_path, std::string &root, std::string& cgi_bin);

        void    handleGet();
        void    resourceRetrieval_();
        void    getDirectoryListing_();

        void    handlePost();
        bool    parseContentType_(HeaderValueMap& content_type, const std::string& raw_value);
        bool    parseContentDisposition_(HeaderValueMap& content_disposition, const std::string& raw_value);
        bool    parseHeaderValueParameters_(HeaderValueMap&  header_value, std::istringstream& raw_value_iss, ParseStrictness parse_strictness = PARSE_DEFAULT_);
        void    singleFilePostRoutine_(const std::string& message_body, HeaderValueMap& content_type);
        bool    saveFile_(const std::string& filepath, const std::string& content);
        bool    parseHeaderFieldsMultipartFormData(const std::string& line, HeaderValueMap& content_disposition, HeaderValueMap& content_type);
        void    cancelFilesPost_(const std::vector<std::string>& saved_files);
        void    multipartFormDataRoutine_(const std::string& message_body, HeaderValueMap& content_type);

        void    handleDelete();
        bool    deleteFile_(const std::string& filepath);
        
        bool    isKnownExtension_(const std::string& ext);
        bool    isKnownMimeType_(const std::string& mime_type);
        bool    isAllowedPostExtension_(const std::string& ext);
        const char* getMimeType2_(const std::string& ext);
        const char* getMimeExtension_(const std::string& mime_type);

        void    redirection();

        void    fillHeaderField_();
        void    reset_();


        void    responseGeneration_();
        std::string getMimeType_(std::string &path);
        std::string getAllowedMethod_();
        std::string generateStatusLine(int code);
        std::string getReasonPhrase(int response_status_);
        std::string generateErrorPage_();
        void    updateResponseQueue_();
        void    sendResponse_(uint32_t event_mask, int epoll_fd);

    };

#endif