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

        bool respond(struct epoll_event ev, int epoll_fd);

        bool    addHeaderField(std::string field_name, const std::string& value);
        void    setMessageBody(std::string &message);
        std::string getMessageBody(){return message_body_;}
        void setCgiMsgStatus(std::string &message_status){cgi_msg_status = message_status;}
    struct MimeType {
        const char* extension;
        const char* mime;
    };

    private:
        Response(const Response &other);
        Response& operator=(const Response & rhs);
        
        typedef std::map<std::string, std::string>  HeaderValueMap;
        // typedef enum {
        //     OTHER_TYPE_,
        //     REGULAR_FILE_TYPE_,
        //     DIR_TYPE_,
        //     NB_RESSOURCE_TYPE_
        // }   ResourceType;
        typedef enum {
            PARSE_STRICT_ = 1,
            PARSE_LENIENT_ = 0,
            PARSE_DEFAULT_ = PARSE_STRICT_
        } ParseStrictness;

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

        void    reset_();
        // ResourceType    getResourceType_(const std::string& path) const;


       // Client Data
       ClientState&   client_state_;
        HttpStatusCode& status_code_;
        
        void    redirection();
        
        // Request Data
        void    fillHeaderField_();
        
        const Request&              request_;
        std::string                 method_;
        std::string                 host_;
        std::string                 path_;
        std::string                 query_;
        int                         port_; // TODO - should be set only once
        std::string                 ip_address_; // TODO - should be set only once
        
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
        
        std::string                         location_field_;
        
        void    responseGeneration_();
        std::string getMimeType_(std::string &path);
        std::string getAllowedMethod_();
        std::string generateStatusLine(int code);
        std::string getReasonPhrase(int response_status_);
        std::string generateErrorPage_();
        void    updateResponseQueue_();
        void    sendResponse_(struct epoll_event ev, int epoll_fd);

        
        
        static const char*                  GET_;
        static const char*                  POST_;
        static const char*                  DELETE_;
        static const char*                  OWS_;
        static const char*                  CRLF_;
        static const MimeType               MIMES_TYPES_[];
        static const time_t                 TIMEOUT_SECONDS_;

    };

#endif