/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 20:29:02 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/09 18:55:13 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HandlerCgi.hpp"
#include "utils.hpp"

HandlerCgi::HandlerCgi(Request &request, CgiData &data, HttpStatusCode& status_code)
            : request_(request), cgi_data_(data), status_code_(status_code)
{
    
}

void HandlerCgi::initEnvCgi_()
{
    static const std::string    excluded_header_field = \
        "transfer-encoding:content-length:content-type:host";
// CONTENT_LENGTH: Only for POST
if (request_.getMethod() == "POST") {
    {
        std::string value;
        request_.getHeaderField("Content-Type", value);
        env_cgi_["CONTENT_TYPE"] = value;
    }
    {
        std::ostringstream  value;
        value << request_.getMessageBody().size();
        env_cgi_["CONTENT_LENGTH"] = value.str();        
    }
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

// SERVER_NAME: Always
env_cgi_["SERVER_NAME"] = cgi_data_.host;

// SERVER_PORT: Always
env_cgi_["SERVER_PORT"] = cgi_data_.port;

// SERVER_PROTOCOL: Always
env_cgi_["SERVER_PROTOCOL"] = "HTTP/1.1";

// SERVER_SOFTWARE: Always
env_cgi_["SERVER_SOFTWARE"] = "Webserv";

const std::map<std::string,std::string>& request_header_fields_ = request_.getHeaderFieldMap();
for (std::map<std::string,std::string>::const_iterator it = request_header_fields_.begin(); it != request_header_fields_.end(); ++it) {
    std::string key = getLowerStr(it->first);
    std::string value = it->second;

    if (excluded_header_field.find(key) == std::string::npos) {
        key = "HTTP_" + getUpperStr(key);
        key.replace(key.begin(), key.end(), '-', '_');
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

void HandlerCgi::executeCgi_()
{
    script_filename_ = concatenateURL(cgi_data_.root, cgi_data_.script_path);
    if (::access(script_filename_.c_str(), R_OK) != 0) {
        status_code_ = 403;
        return ;
    }
    if (::access(cgi_data_.cgi_bin.c_str(), F_OK | X_OK) != 0 || getResourceType_(cgi_data_.cgi_bin) != REGULAR_FILE_TYPE_) {
        status_code_ = 500;
        return ;
    }
    int fd_cgi[2];
    
    if (pipe(fd_cgi) != 0)
    {
        status_code_ = 500;
        return ;
    }
    int pid = fork();
    if (pid < 0) {
        status_code_ = 500;
        return ;
    }
    if (pid == 0) // Child process
    {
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
        dup2(fd_cgi[1],STDOUT_FILENO);
        close(fd_cgi[0]);
        execle(cgi_data_.cgi_bin.c_str(),script_filename_.c_str(),(char *)NULL,env);
        delete [] env;
        status_code_ = 500;
        return ;

        
        
    }
    else { // Parent process
        close(fd_cgi[0]);
        
        char    read_buffer[1024] = {0};
        int status;
        while (true)
        {
            int pid_ret = waitpid(pid, &status, WNOHANG);
            if(pid_ret == -1) {
                status_code_ = 500;
                // kill child
                return ;
            }
            if (pid_ret == pid) {
                int exit_status  = getExitStatus(status);
                if (exit_status != 0) {
                    status_code_ = 500;
                    return ;
                }
                break;
            }
            int bytes_written = write
            int bytes_read = ::read(fd_cgi[0], read_buffer, 1024);
            if (bytes_read >= 0) {
                stdout_cgi_+= std::string(read_buffer, bytes_read);
            }
        }
    }
     
}



void HandlerCgi::handleCgi()
{
    initEnvCgi_();
    executeCgi_();
    
}
