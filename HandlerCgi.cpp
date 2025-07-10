/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 20:29:02 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/10 16:13:47 by sidiallo         ###   ########.fr       */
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
        "transfer-encoding:content-length:content-type:host:trailer";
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

void    cgiExecutionCleanup(pid_t pid, int fd_in, int fd_out, bool cgi_exited, bool write_done, bool read_done)
{
    if (!cgi_exited) {
        kill(pid, SIGKILL);
        waitpid(pid, NULL, 0);
    }
    if (!write_done)
        close(fd_in);
    if (!read_done)
        close(fd_out);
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
    int fd_cgi_out[2];
    
    if (pipe(fd_cgi_out) != 0)
    {
        status_code_ = 500;
        return ;
    }
    setNonBlocking(fd_cgi_out[0]);
    
    int fd_cgi_in[2];
    if (cgi_data_.method == "POST") {
        
        if (pipe(fd_cgi_in) != 0)
        {
            status_code_ = 500;
            return ;
        }
        setNonBlocking(fd_cgi_in[1]);
    }
    
    pid_t pid = fork();
    if (pid < 0) {
        status_code_ = 500;
        return ;
    }
    if (pid == 0) // Child process
    {
        close(fd_cgi_out[0]);
        if (cgi_data_.method == "POST") {
            close(fd_cgi_in[1]);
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
        dup2(fd_cgi_out[1],STDOUT_FILENO);
        execle(cgi_data_.cgi_bin.c_str(),script_filename_.c_str(),(char *)NULL,env);
        delete [] env;
        status_code_ = 500;
        return ;
    
        }
    else { // Parent process
        close(fd_cgi_out[1]);
        if (cgi_data_.method == "POST") {
            close(fd_cgi_in[0]);
        }        
        std::string write_buffer;
        size_t      start = 0;
        bool    read_done = false;
        bool    write_done = cgi_data_.method == "POST" ? false : true;
        bool    cgi_exited = false;
        while (!read_done || !write_done || !cgi_exited)
        {
            if (!cgi_exited) {
                int status;
                pid_t pid_ret = waitpid(pid, &status, WNOHANG);
                if (pid_ret == -1) {
                    status_code_ = 500;
                    cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                    return ;
                }
                if (pid_ret == pid) {
                    int exit_status  = getExitStatus(status);
                    if (exit_status != 0) {
                        status_code_ = 500;
                        cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                        return ;
                    }
                    cgi_exited = true;
                }
            }
            if (!write_done) {                
                if (write_buffer.empty()) {
                    write_buffer = request_.getMessageBody().substr(start, 4096);
                }
                ssize_t bytes_written = ::write(fd_cgi_in[1], write_buffer.c_str(), write_buffer.size());
                if (bytes_written > 0) {
                    write_buffer.erase(0, bytes_written);
                    start += bytes_written;
                } else if (start >= request_.getMessageBody().size()) {
                    close(fd_cgi_in[1]);
                    write_done = true;
                } else {
                    status_code_ = 500;
                    cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                    return ;
                }
            }
            if (!read_done) {
                char    read_buffer[4096];
                ssize_t bytes_read = ::read(fd_cgi_out[0], read_buffer, sizeof(read_buffer));
                if (bytes_read > 0) {
                    stdout_cgi_+= std::string(read_buffer, bytes_read);
                } else if (bytes_read == 0) {
                    close(fd_cgi_out[0]);
                    read_done = true;
                } else {
                    status_code_ = 500;
                    cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                    return ;
                }
            }
        }
    }
     
}



void HandlerCgi::handleCgi()
{
    initEnvCgi_();
    executeCgi_();
    
}
