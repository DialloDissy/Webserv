/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 20:29:02 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/10 21:59:22 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HandlerCgi.hpp"
#include "utils.hpp"
#include "Logger.hpp"
#include <sys/select.h>
#include <ctime>

HandlerCgi::HandlerCgi(Request &request, CgiData &data, HttpStatusCode& status_code)
            : request_(request), cgi_data_(data), status_code_(status_code)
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


void HandlerCgi::parseStdoutCgi_(){
    
}




void HandlerCgi::executeCgi_()
{
    Logger::log(LOG_TRACE) << "call executeCGI()";
    script_filename_ = concatenateURL(cgi_data_.root, cgi_data_.script_path);
    if (::access(script_filename_.c_str(), R_OK) != 0) {
        status_code_ = 403;
        return ;
    }
    if (::access(cgi_data_.cgi_bin.c_str(), F_OK | X_OK) != 0 || getResourceType_(cgi_data_.cgi_bin) != REGULAR_FILE_TYPE_) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "binary doesn't exist or not executable or not a file";
        return ;
    }
    int fd_cgi_out[2];
    
    if (pipe(fd_cgi_out) < 0)
    {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Pipe cgi out error";
        return ;
    }
    
    int fd_cgi_in[2];
    if (cgi_data_.method == "POST") {
        
        if (pipe(fd_cgi_in) < 0)
        {
            status_code_ = 500;
            Logger::log(LOG_ERROR) << "Pipe cgi in error";
            return ;
        }
    }
    
    pid_t pid = fork();
    if (pid < 0) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Fork error";
        return ;
    }
    if (pid == 0) // Child process
    {
        close(fd_cgi_out[0]);
        if (cgi_data_.method == "POST") {
            close(fd_cgi_in[1]);
        }
        if (dup2(fd_cgi_out[1],STDOUT_FILENO == -1))
        {
            status_code_ = 500;
            Logger::log(LOG_ERROR) << "Error dup2 fd_cgi_out";
            return ;
        }
        close(fd_cgi_out[1]);
        if (cgi_data_.method == "POST") {
            if (dup2(fd_cgi_in[0],STDIN_FILENO) == -1) {
                status_code_ = 500;
                Logger::log(LOG_ERROR) << "Error dup2 fd_cgi_in";
                return ;
            }
            close(fd_cgi_out[0]);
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
        std::cerr << "query string [env_cgi]: " << env_cgi_["QUERY_STRING"] << std::endl;
        for (size_t j = 0; j < size_map; ++j) {
            std::cerr << "env[" << j << "]: " << env[j] << std::endl;
        }
        execle(cgi_data_.cgi_bin.c_str(), cgi_data_.cgi_bin.c_str(), script_filename_.c_str(),(char *)NULL,env);
        for (size_t i = 0; i < size_map; ++i){
            delete env[i];
        }
        delete [] env;
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Error execle";
        return ;
    
        }
    else { // Parent process
        close(fd_cgi_out[1]); // close ecriture pipe sortie cgi
        if (cgi_data_.method == "POST") {
            close(fd_cgi_in[0]); // close lecture pipe entree cgi
        }        
        std::string write_buffer;
        size_t      start = 0;
        bool    read_done = false;
        bool    write_done = cgi_data_.method == "POST" ? false : true;
        bool    cgi_exited = false;
        
        time_t start_time = time(NULL);
        const time_t timeout_seconds = 10; // 10 secondes de timeout global

        Logger::log(LOG_TRACE) << "write_done: " << write_done;
        
        while (!read_done || !write_done || !cgi_exited)
        {
            if (std::difftime(std::time(0), start_time) > timeout_seconds)
            {
                status_code_ = 504; // Gateway Timeout
                Logger::log(LOG_ERROR) << "CGI execution timed out after " << timeout_seconds << " seconds";
                cgiExecutionCleanup(pid, fd_cgi_in[1], fd_cgi_out[0], cgi_exited, write_done, read_done);
                return;
            }
            
            if (!cgi_exited) {
                int status;
                pid_t pid_ret = waitpid(pid, &status, WNOHANG);
                if (pid_ret == -1) {
                    status_code_ = 500;
                    Logger::log(LOG_ERROR) << "waitpid error";
                    cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                    return ;
                }
                if (pid_ret == pid) {
                    int exit_status  = getExitStatus(status);
                    if (exit_status != 0) {
                        status_code_ = 500;
                        Logger::log(LOG_ERROR) << "script cgi did not returned with 0 code";
                        cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                        return ;
                    }
                    cgi_exited = true;
                }
            }

             // Préparer select() pour les opérations I/O
            fd_set read_fds, write_fds;
            struct timeval tv;
            int max_fd = fd_cgi_out[0];
            // if (cgi_data_.method == "POST") {
            //     max_fd = std::max(fd_cgi_in[1], fd_cgi_out[0]);
            // }
            
            FD_ZERO(&read_fds);
            FD_ZERO(&write_fds);
            
            // Ajouter descripteurs selon besoins
            if (!read_done)
                FD_SET(fd_cgi_out[0], &read_fds);
            // if (!write_done && !write_buffer.empty())
            //     FD_SET(fd_cgi_in[1], &write_fds);

            if (!write_done) { // && FD_ISSET(fd_cgi_in[1], &write_fds)) {
                Logger::log(LOG_TRACE) << "writing >> CGI";
                // Écrire dans le pipe
                if (write_buffer.empty()) {
                    write_buffer = request_.getMessageBody().substr(start, 4096);
                }
                ssize_t bytes_written = ::write(fd_cgi_in[1], write_buffer.c_str(), write_buffer.size());
                if (bytes_written > 0) {
                    Logger::log(LOG_TRACE) << "bytes_written: " << bytes_written;
                    write_buffer.erase(0, bytes_written);
                    start += bytes_written;
                } else if (start >= request_.getMessageBody().size()) {
                    close(fd_cgi_in[1]);
                    write_done = true;
                } else {
                    Logger::log(LOG_ERROR) << "Write error pipe cgi in";
                    cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                    return ;
                }
            }
                
            // Timeout court pour select() (100ms)
            tv.tv_sec = 0;
            tv.tv_usec = 100000;
            
            // Attendre événements ou timeout court
            int ready = select(max_fd + 1, &read_fds, &write_fds, NULL, &tv);
            
            // Vérifier si le processus a terminé...
            // [code existant pour waitpid...]
            
            // Traiter lecture/écriture seulement si select() a indiqué qu'ils sont prêts
            if (ready > 0) {
                if (!read_done && FD_ISSET(fd_cgi_out[0], &read_fds)) {
                    // Lire depuis le pipe
                    char    read_buffer[4096];
                    ssize_t bytes_read = ::read(fd_cgi_out[0], read_buffer, sizeof(read_buffer));
                    Logger::log(LOG_TRACE) << "bytes_read = " << bytes_read;
                    if (bytes_read > 0) {
                        stdout_cgi_+= std::string(read_buffer, bytes_read);
                    } else if (bytes_read == 0) {
                        close(fd_cgi_out[0]);
                        read_done = true;
                    } else {
                        status_code_ = 500;
                        Logger::log(LOG_ERROR) << "Read error pipe cgi out";
                        cgiExecutionCleanup(pid, fd_cgi_in[0], fd_cgi_out[1], cgi_exited, write_done, read_done);
                        return ;
                    }
                }
            }


        }
    }
     
}



void HandlerCgi::handleCgi()
{
    initEnvCgi_();
    executeCgi_();
    parseStdoutCgi_();
    std::cout<<stdout_cgi_<<std::endl;
    
}
