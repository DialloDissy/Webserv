/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 20:29:02 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/16 17:08:33 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HandlerCgi.hpp"
#include "utils.hpp"
#include "Logger.hpp"
#include <sys/select.h>
#include "Response.hpp"

const time_t HandlerCgi::TIMEOUT_SECONDS_ = 10;


HandlerCgi::HandlerCgi(const Request &request, Response& response, CgiData &data, HttpStatusCode& status_code):
    request_(request),
    response_(response),
    cgi_data_(data),
    status_code_(status_code),
    post_request_(request.getMethod() == "POST"),
    read_done_(false),
    write_done_(!post_request_),
    cgi_exited_(false),
    pid_(-1),
    document_response_(false),
    local_redir_response_(false),
    client_redir_response_(false),
    client_redir_response_with_doc_(false)
{
}

HandlerCgi::~HandlerCgi()
{
}

void HandlerCgi::initEnvCgi_()
{
    static const std::string    excluded_header_field = \
        "transfer-encoding:content-length:content-type:host:trailer";
    // CONTENT_LENGTH: Only for POST
    if (request_.getMethod() == "POST") {
        std::string value;
        request_.getHeaderField(Request::CONTENT_TYPE_FIELDNAME, value);
        env_cgi_["CONTENT_TYPE"] = value;
        env_cgi_["CONTENT_LENGTH"] = intToString(request_.getMessageBody().size());
    }

    // GATEWAY_INTERFACE: Always
    env_cgi_["GATEWAY_INTERFACE"] = "CGI/1.1";

    // PATH_INFO: Always
    env_cgi_["PATH_INFO"] = cgi_data_.extra_path;

    // PATH_TRANSLATED: if PATH_INFO
    if (!cgi_data_.extra_path.empty()) {
        env_cgi_["PATH_TRANSLATED"] = concatenateURL(cgi_data_.root, cgi_data_.extra_path);
    }

    // QUERY_STRING: Always
    env_cgi_["QUERY_STRING"] = cgi_data_.query;

    // REMOTE_ADDR: Always
    env_cgi_["REMOTE_ADDR"] = cgi_data_.ip_address;

    // REMOTE_HOST: Always (same as REMOTE_ADDR)
    env_cgi_["REMOTE_HOST"] = cgi_data_.ip_address;

    // REQUEST_METHOD: Always
    env_cgi_["REQUEST_METHOD"] = cgi_data_.method;

    // SCRIPT_NAME: Always
    env_cgi_["SCRIPT_NAME"] = cgi_data_.script_path;

    // SCRIPT_NAME: Always
    env_cgi_["SCRIPT_FILENAME"] = concatenateURL(cgi_data_.root ,cgi_data_.script_path);
    
    // SERVER_NAME: Always
    env_cgi_["SERVER_NAME"] = cgi_data_.host;

    // SERVER_PORT: Always
    env_cgi_["SERVER_PORT"] = intToString(cgi_data_.port);

    // SERVER_PROTOCOL: Always
    env_cgi_["SERVER_PROTOCOL"] = "HTTP/1.1";

    // SERVER_SOFTWARE: Always
    env_cgi_["SERVER_SOFTWARE"] = "Webserv";

    // PHP cgi redirect status
    env_cgi_["REDIRECT_STATUS"] = "200";
    

    const std::map<std::string,std::string>& request_header_fields_ = request_.getHeaderFieldMap();
    for (std::map<std::string,std::string>::const_iterator it = request_header_fields_.begin(); it != request_header_fields_.end(); ++it) {
        std::string key = getLowerStr(it->first);
        std::string value = it->second;

        if (excluded_header_field.find(key) == std::string::npos) {
            key = "HTTP_" + getUpperStr(key);
            std::replace(key.begin(), key.end(), '-', '_');
            env_cgi_[key] = value;
        }
    }

}
static int	getExitStatus(int status)
{
	if (WIFEXITED(status))
		return WEXITSTATUS(status);
	if (WIFSIGNALED(status))
		return (128 + WTERMSIG(status));
    return -1;
}

void    HandlerCgi::cgiExecutionCleanup_()
{
    if (!cgi_exited_) {
        kill(pid_, SIGKILL);
        waitpid(pid_, NULL, 0);
    }
    if (!write_done_)
        close(writing_pipe[1]);
    if (!read_done_)
        close(reading_pipe_[0]);
}


bool HandlerCgi::parseStatusCgi_(std::string &line,bool &is_status)
{
    std::string status_value = line.substr(line.find(":") + 1);
    status_value.erase(0, status_value.find_first_not_of(" \t"));
    if(status_value.empty())
        return(false);
    std::istringstream iss(status_value);
    std::string chunk;
    int countword = 0;
    while(iss>>chunk)
    {
        countword++;
        if(countword == 1){
            int i = 0;
            while(chunk[i]){
                if(!isdigit(chunk[i])){
                    return(false);
                }
                i++;
            }
        status_code_ =  stringToInt(chunk);
        }   
    }
    if(countword > 1)
    {
        std::string msg_cgi;
        msg_cgi =  status_value.substr(status_value.find(" "));
        msg_cgi.erase(0, msg_cgi.find_first_not_of(" \t"));
        if(!msg_cgi.empty())
            response_.setCgiMsgStatus(msg_cgi);
    }
    is_status = true;
    return(true);
}




bool HandlerCgi::parseLocationCgi_(std::string &line)
{
    std::string location_value = line.substr(line.find(":") + 1);
     location_value.erase(0, location_value.find_first_not_of(" \t"));

            if (!location_value.empty()) 
            {
                if (location_value[0] == '/') {
                    local_redir_response_ = true;
                } 
                else {
                    client_redir_response_ = true;
                }
                response_.addHeaderField("Location",location_value);
                return(true);
            }
            return(false);
}

bool HandlerCgi::parseTypeCgi_(std::string &line)
{
    std::string type_value = line.substr(line.find(":") + 1);
     type_value.erase(0, type_value.find_first_not_of(" \t"));
    if (type_value.empty()) 
        return(false);
    response_.addHeaderField("Content-Type",type_value);
    document_response_ = true;            
    return(true);
}
bool HandlerCgi::parseHeaderCgi(std::string &line)
{
    size_t split = line.find(':');
    Logger::log(LOG_TRACE) <<"line = "<<line;
    if (split == std::string::npos || split == 0 || split == line.size() - 1)
    {
         Logger::log(LOG_TRACE)<<"je suis laaaa---";
        
        return false;
    } 
    std::string key = line.substr(0, split);
    key.erase(0, key.find_first_not_of(" \t"));
    key.erase(key.find_last_not_of(" \t") + 1); 
     Logger::log(LOG_TRACE) <<"key = "<<key;

    std::string value = line.substr(split + 1);
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \t") + 1);
    Logger::log(LOG_TRACE)<<"value = "<<value;


    if (key.empty())
        return false;

    if (caseInsensitiveEquality(key, "set-cookie")) {
        response_.addCookie(value);
    }
    else {
        response_.addHeaderField(key, value);
    }
    return true;

}
void HandlerCgi::parseStdoutCgi_()
{
    if (isErrorStatus(status_code_)) {
        return ;
    }
    std::istringstream iss(stdout_cgi_);
    std::string line;
    bool blank_line = false;
    bool status = false;

    
    while(std::getline(iss,line))
    {
        // std::cerr << "getline: '" << line << "'" << std::endl;
        size_t last = line.size()- 1;
        if(line[last] == '\r')
            line.erase(last,1);
        if(line.empty()){
            blank_line = true;
            break;
        }
        std::string key;
        {
            size_t end = line.find(':');
            key = line.substr(0, end);
            if (end >= line.size() || !isTCharString(key)) {
                status_code_ = 500;
                return;
            }
        }
        if (caseInsensitiveEquality(key, "Status")){
            if(!parseStatusCgi_(line,status)){
                status_code_ = 502;
                return;
            }
        }
        if (caseInsensitiveEquality(key, "Content-Type")){
             Logger::log(LOG_TRACE) << "je suis laaaa-- danc content type-";
                     
            if(!parseTypeCgi_(line)){
                status_code_ = 500;
                return;
            }
        }
        if (caseInsensitiveEquality(key, "Location")){
            if(!parseLocationCgi_(line)){
                status_code_ = 500;
                return;
            }
        }
        else
        {
            if(!parseHeaderCgi(line)){
                status_code_ = 500;
                return;
            }
          
        }
    }
    if(!blank_line)
    {
        status_code_ = 500;
        return;
    }
    if(!iss.eof())
    while(std::getline(iss,line))
    {
        response_.setMessageBody(line);
    }
    checkTypeResponse(status);
    if(status_code_ == 500)
        return;
   
    
}

void HandlerCgi::checkTypeResponse(bool &status)
{
   ;
    if(document_response_ && !status){
        status_code_ = 200;}
    if(local_redir_response_)
    {
         Logger::log(LOG_TRACE) <<"je suis la--- local redir ";
        // if(document_response_)
        //     status_code_ = 500;
        // if(status)
        //     status_code_ = 500;
        if(!response_.getMessageBody().empty())
            status_code_ = 500;
        
    }
    if(document_response_ && client_redir_response_)
    {
        document_response_ = false;
        client_redir_response_ = false;
        client_redir_response_with_doc_ = true;
        status_code_ = 302;
        status = true;
    }
    if(!document_response_ && client_redir_response_)
    {
        if(!response_.getMessageBody().empty())
            status_code_ = 500;
    }
}

void    HandlerCgi::childProcess_()
{
    close(reading_pipe_[0]);
    if (post_request_) {
        close(writing_pipe[1]);
    }
    if (dup2(reading_pipe_[1],STDOUT_FILENO) == -1) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Error dup2 fd_cgi_out";
        return ;
    }
    close(reading_pipe_[1]);
    if (post_request_) {
        if (dup2(writing_pipe[0],STDIN_FILENO) == -1) {
            status_code_ = 500;
            Logger::log(LOG_ERROR) << "Error dup2 fd_cgi_in";
            return ;
        }
        close(reading_pipe_[0]);
    }
    size_t size_map =  env_cgi_.size();
    char **env = new char*[size_map + 1];
    size_t  i = 0;
    for (std::map<std::string,std::string>::const_iterator it = env_cgi_.begin(); it != env_cgi_.end(); ++it) {
        std::string value;

        value = it->first + "=" + it->second;
        env[i] = new char[value.size() + 1];
        ::strcpy(env[i], value.c_str());
        ++i;
    }
    env[size_map] = NULL;
    Logger::log(LOG_TRACE, std::cerr) << "query string [env_cgi]: " << env_cgi_["QUERY_STRING"];
    for (size_t j = 0; j < size_map; ++j) {
        Logger::log(LOG_TRACE, std::cerr) << "env[" << j << "]: " << env[j];
    }
    execle(cgi_data_.cgi_bin.c_str(), cgi_data_.cgi_bin.c_str(), script_filename_.c_str(),(char *)NULL,env);
    for (size_t i = 0; i < size_map; ++i){
        delete env[i];
    }
    delete [] env;
    status_code_ = 500;
    Logger::log(LOG_ERROR) << "Error execle";
}

bool    HandlerCgi::isCgiHealthy()
{
    int status;
    pid_t pid_ret = waitpid(pid_, &status, WNOHANG);
    if (pid_ret == -1) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "waitpid error";
        cgiExecutionCleanup_();
        return false;
    }
    if (pid_ret == pid_) {
        int exit_status  = getExitStatus(status);
        if (exit_status != 0) {
            status_code_ = 500;
            Logger::log(LOG_ERROR) << "script cgi did not returned with 0 code";
            cgiExecutionCleanup_();
            return false;
        }
        cgi_exited_ = true;
    }
    return true;
}

void    HandlerCgi::writeToCgiInput_(size_t& start, std::string& buffer)
{
    Logger::log(LOG_TRACE) << "writing >> CGI";
    // Écrire dans le pipe
    if (buffer.empty()) {
        size_t remaining = request_.getMessageBody().size() - start;
        size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
        buffer = request_.getMessageBody().substr(start, chunk_size);
    }
    if (!buffer.empty()) {
        ssize_t bytes_written = ::write(writing_pipe[1], buffer.c_str(), buffer.size());
        if (bytes_written > 0) {
            Logger::log(LOG_TRACE) << "bytes_written: " << bytes_written;
            buffer.erase(0, bytes_written);
            start += bytes_written;
        }
    }
    if (start >= request_.getMessageBody().size()) {
        close(writing_pipe[1]);
        write_done_ = true;
    }
}

void    HandlerCgi::readCgiOutput_()
{
    char    read_buffer[BUFFER_SIZE_];
    ssize_t bytes_read = ::read(reading_pipe_[0], read_buffer, sizeof(read_buffer));
    if (bytes_read > 0) {
        stdout_cgi_+= std::string(read_buffer, bytes_read);
    } else if (bytes_read == 0) {
        close(reading_pipe_[0]);
        read_done_ = true;
    }
}

void    HandlerCgi::parentProcess_()
{
    close(reading_pipe_[1]); // close ecriture pipe sortie cgi
    if (post_request_) {
        close(writing_pipe[0]); // close lecture pipe entree cgi
    }

    std::string write_buffer;
    size_t      start = 0;
        
    time_t start_time = time(NULL);
        
    while (!read_done_ || !write_done_ || !cgi_exited_)
    {
        if (std::difftime(std::time(0), start_time) > TIMEOUT_SECONDS_)
        {
            status_code_ = 504; // Gateway Timeout
            Logger::log(LOG_ERROR) << "CGI execution timed out after " << TIMEOUT_SECONDS_ << " seconds";
            cgiExecutionCleanup_();
            return;
        }
    
        // Préparer select() pour les opérations I/O
        fd_set read_fds, write_fds;
        int max_fd = !post_request_ ? reading_pipe_[0] : std::max(writing_pipe[1], reading_pipe_[0]);
        
        FD_ZERO(&read_fds);
        FD_ZERO(&write_fds);
        
        // Ajouter descripteurs selon besoins
        if (!read_done_)
            FD_SET(reading_pipe_[0], &read_fds);
        if (!write_done_ && start < request_.getMessageBody().size())
            FD_SET(writing_pipe[1], &write_fds);

            
        // Timeout court pour select() (100ms)
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 100000;
        
        // Attendre événements ou timeout court
        int ready = select(max_fd + 1, &read_fds, &write_fds, NULL, &tv);
        
        // Vérifier si le processus a terminé...     
        if (!cgi_exited_) {
            if (!isCgiHealthy()) {
                return ;
            }
        }
        
        // Traiter lecture/écriture seulement si select() a indiqué qu'ils sont prêts
        if (ready > 0) {
            if (!write_done_ && FD_ISSET(writing_pipe[1], &write_fds)) {
                writeToCgiInput_(start, write_buffer);
            }
            if (!read_done_ && FD_ISSET(reading_pipe_[0], &read_fds)) {
                readCgiOutput_();
            }
        }
    }
}

bool    HandlerCgi::cgiExecutionSetup_() {
    script_filename_ = concatenateURL(cgi_data_.root, cgi_data_.script_path);
    if (::access(script_filename_.c_str(), R_OK) != 0) {
        status_code_ = 403;
        return false;
    }
    if (::access(cgi_data_.cgi_bin.c_str(), F_OK | X_OK) != 0 || getResourceType_(cgi_data_.cgi_bin) != REGULAR_FILE_TYPE_) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "binary doesn't exist or not executable or not a file";
        return false;
    }
    
    if (pipe(reading_pipe_) < 0)
    {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Pipe cgi out error";
        return false;
    }
    setNonBlocking(reading_pipe_[0]);
    
    if (post_request_) {
        if (pipe(writing_pipe) < 0) {
            status_code_ = 500;
            Logger::log(LOG_ERROR) << "Pipe cgi in error";
            return false;
        }
        setNonBlocking(writing_pipe[1]);
    }
    return true;
}

void HandlerCgi::executeCgi_()
{
    Logger::log(LOG_TRACE) << "call executeCGI()";
    if (!cgiExecutionSetup_()) {
        return ;
    }
    pid_ = fork();
    if (pid_ < 0) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Fork error";
        return ;
    }
    if (pid_ == 0) {
       childProcess_();
    }
    parentProcess_();
}



void HandlerCgi::handleCgi()
{
    initEnvCgi_();
    executeCgi_();
    Logger::log(LOG_DEBUG)<<stdout_cgi_;
    parseStdoutCgi_();
    
}
