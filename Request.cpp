/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/22 14:45:29 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#define BUFFER_SIZE 1024


const char  Request::SP_ = ' ';
// const char  Request::CR_ = '\r';
const char  Request::CR_ = '^';
const char  Request::LF_ = '\n';
const std::string Request::array_header_fields_[] = 
{
    "Accept",
    "Accept-Charset",
    "Accept-Encoding",
    "Accept-Language",
    "Accept-Ranges",
    "Allow",
    "Cache-Control",
    "Connection",
    "Content-Encoding",
    "Content-Language",
    "If-Match",
    "If-None-Match",
    "Proxy-Authentic0ate",
    "Trailer",
    "Transfer-Encoding",
    "Upgrade",
    "Vary",
    "Via",
    "Warning",
    "WWW-Authenticate",
    "Expect",
};

Request::Request(): parse_status_(HEADER_FIELDS_),buffer_pos_ (0) /// pour les tests
{   
}

Request::~Request(){};
Request::Request(const Request &other)
{
    *this = other;
}

Request &Request::operator=(const Request &rhs)
{
    if(this != &rhs)
    {
        header_fields_ = rhs.header_fields_;
        message_body_ = rhs.message_body_;
        method_ = rhs.method_;
        http_version_ = rhs.http_version_;
        request_uri_ = rhs.request_uri_;
    }
    return(*this);
}

// static bool findCRLine(std::string &token)
// {
//         char last = token[token.length() - 1];
//         // std::cout<<last<<std::endl;
//         if(last == '^')
//         {
//             std::cout<< last << std::endl;
//             return(true);
//         }
//         return(false);
// }

static bool one_seperator_and_pos(std::string &line_,int &pos_separator )
{
    int count_separator = 0;
    
    for(unsigned long i = 0;i<line_.size() ;i++)
    {
        if(line_[i]== ':')
        {
            count_separator += 1;
            pos_separator = i;
        }
    }
    if(count_separator != 1)
        return(false);
    return(true);  
}

static int countWords(const std::string& line) {
   std::istringstream iss(line);
   std::string word;
   int nbr = 0;
    
    while(iss>>word)
        nbr++;
   
    return(nbr);
}

static bool is_non_whitespace_string(const std::string& str) 
{
    // Find first character that is not a space or tab
    std::string::size_type pos = str.find_first_not_of(" \t");
    // If no such character is found, string is all whitespace or empty
    return pos != std::string::npos;
}

static bool handleComma(std::string &second_string)
{
    std::istringstream iss(second_string);
    std::string line;
    while(getline(iss,line,','))
    {
        if(!is_non_whitespace_string(line))
            return(false);
    }
    if(line.empty())
        return(false);
    return(true);
}

static bool parseSecondString(std::string &second_string,std::string &first_string,int pos_separator,std::string line,const std::string array_fields[])
{
    int word = 0;
    if(first_string.empty())
    return(false);
    second_string = line.substr(pos_separator + 1, line.size());
    word = countWords(second_string);
    std::cout<<"first string = "<<first_string<<std::endl;
    if(array_fields->find(first_string) != std::string::npos)
    {
        if(!handleComma(second_string))
            return(false);
    }
    else if(word > 1)
        return(false);
    return(true);
}


static bool parseFirstString(std::string &first_string,std::string line,int pos_separator)
{
    int word = 0;
    first_string = line.substr(0,pos_separator);
    word = countWords(first_string);
    if(word != 1)
    return false;
    return(true);
}
bool Request::parseHeaderFields_()
{
    std::string first_string;
    std::string second_string;
    int pos_separator = 0;
    if(line_.empty())
    {
        if(header_fields_.empty())
        return(false);
        else
        {
            parse_status_ = BODY_;
            return (true);
        }
    }
    if(!one_seperator_and_pos(line_,pos_separator))
    return(false);
    if(!parseFirstString( first_string ,line_,pos_separator))
    return(false);
    if(!parseSecondString(second_string,first_string,pos_separator,line_,array_header_fields_))
    return(false);
    if(header_fields_.count(first_string) > 0)
        return(false);
    header_fields_[first_string] = second_string;
    
    

    
    
    
    // while(std::getline(iss, token,':'))
    // {
    //     i ++;
    //     std::istringstream chunk(token);
    //     while(chunk>>subchunk)
    //         count_word++;
    //     if(i > 2)
    //         return(false);
    //     if(i == 1)
    //     {
    //         if(header_fields_.count(token) > 0)
    //             // same_token_key = true;
    //             return(false);
    //         else 
    //             header_fields_[token];
    //         token_key = token;
    //     }
    //     else if(i == 2)
    //     {
            
            // while(chunkvalue>>subchunk)
            // {
            //     std::cout << "subchunk:" << subchunk << std::endl;
            //     if(subchunk == "," )
            //     {
            //         std::streampos pos = iss.tellg();
            //         std::string next_word;
                    
            //         std::cout << "Mot suivant : " << next_word << std::endl;
            //         iss.seekg(pos);
            //     }
            // }
                // return(false);
        //     if(array_header_fields_->find(token_key) && count_word > 1 )
        //         header_fields_[token_key]+= token;
        //     else 
        //     header_fields_[token_key] = token;
        // }
        // same_token_key = false;
        // std::cout<<"count word  dans le token ["<<i<<"] :"<<count_word<<std::endl;
        // count_word = 0;
        
        // if(count_word != 1)
        //     return(false);

    // }
    // std::cout<<"-----------------------------------"<<std::endl;
    return(true);
}


static bool isForbiddenChar(std::string &line_)
{
    for (size_t i = 0; i < line_.size(); ++i) {
        unsigned char c = line_[i];
        if (c < 0x20 && c != 0x09) { // Allow only HT (\t)
            return true; // Invalid character in line
        }
    }
    return(false);
}


bool Request::parseRequestLine_()
{

    // Skipping CRLF
    if (line_.empty())
        return true;

    std::string token, request_line;
    std::istringstream iss(line_);

    getline(iss, method_, SP_);
    getline(iss, request_uri_, SP_);
    if (!isValidURI(request_uri_)) {
        return false;
    }
    getline(iss, http_version_);
    if (!iss.eof()){ // there is something again after http_version
        return false;
    }
    std::istringstream iss_http_ver(http_version_);
    getline(iss_http_ver, token, '/');
    if (token != "HTTP") {
        return false;
    }
    getline(iss_http_ver, token);
    if (token != "1.1") {
        return false;
    }
    std::cout << "Parsing result:" << std::endl;
    std::cout << "  - method: '" << method_ << "'" << std::endl;
    std::cout << "  - request_uri: '" << request_uri_ << "'" << std::endl;
    std::cout << "  - http_version: '" << http_version_ << "'" << std::endl;

    parse_status_ = HEADER_FIELDS_;
    return true;
}

bool Request::testRequest( char const *av)
{
    char buff[BUFFER_SIZE];
    ssize_t read_fd;
    int socket_fd = ::open(av,O_NONBLOCK , O_RDONLY );
    if(socket_fd < 0)
    return(false);
    
    read_fd = ::read(socket_fd,buff, BUFFER_SIZE);
    if(read_fd < 0)
      return(false);
    buffer_ = std::string(buff, read_fd);

    
    // int j = 0;
    while (parse_status_ != BODY_ && getLineCRLF_()) 
    {
        if(isForbiddenChar(line_))
            return(false);
        switch (parse_status_)
        {
            // std::cout<< "-----je suis la------"<<std::endl;
            case REQUEST_LINE_:
            break;
            // if(!parseRequestLine_())
            // return(false);
            case HEADER_FIELDS_:
            {
                // std::cout<<"----------------"<< line_<<std::endl;
                if(!parseHeaderFields_())
                    return(false);
            }
            default:
            break;
            
        }
        // std::cout<< "line " << j++ << ":" << line_ <<std::endl; 
        line_.clear();

    }
    std::map<std::string,std::string>::iterator it;
    int a = 0;
    for (it = header_fields_.begin(); it != header_fields_.end(); ++it) 
    {
        std::cout << "num : "<<a<<" "<< it->first << ": " << it->second << std::endl;
        a++;
    }
    
    
    if (parse_status_ == BODY_)
        std::cout<< "body"<<std::endl;  
    ;  // if(!parseBody_())
    //     return(false);
    std::cout << "Yo!" << std::endl;
    std::string line2;
    while (getline(iss_, line2))  {
        std::cout << line2 << std::endl;
    }
    
    return(true);
    
}

int Request::getLineCRLF_()
{
    // if (iss_.str().empty()) {
        //     iss_.str(buffer_);
        // }
        
        // std::string chunk;
        // while (getline(iss_, chunk, '\n')) {
            //     line_ += chunk;
            //     char last = chunk[chunk.length() - 1];
            //     if(last == '^' && !iss_.eof()) { // CRLF reached
            //         line_.erase(line_.length()-1);
            //         return 1;
            //     }
            //     if(!iss_.eof())
            //         line_ += '\n';
            // }
            // iss_.clear();
            
            size_t pos = buffer_.find("^\n", buffer_pos_); //changer ^ par /r
            if (pos == std::string::npos) {
                return 0;  // No complete line yet
            }
    line_ = buffer_.substr(buffer_pos_, pos - buffer_pos_);
    buffer_pos_ = pos + 2; // Skip over \r\n
    return 1;

}
