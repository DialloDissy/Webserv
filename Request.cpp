/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/21 16:11:39 by sidiallo         ###   ########.fr       */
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

namespace http_io {

    // Skips only ASCII space characters (0x20), not all isspace.
    std::istream& skip_spaces(std::istream& is) {
        while (is.peek() == ' ') {
            is.get(); // consume the space
        }
        return is;
    }

    // You can add more manipulators here in the future.
}

Request::Request(): parse_status_(REQUEST_LINE_),buffer_pos_ (0) /// pour les tests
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

static bool one_seperator_and_pos(std::string &line_,int &pos_seperator )
{
    int count_separator = 0;
    
    for(unsigned long i = 0;i<line_.size() ;i++)
    {
        if(line_[i]== ':')
        {
            count_separator += 1;
            pos_seperator = i;
        }
    }
    if(count_separator != 1)
        return(false);
    return(true);  
}

// static bool parsefirstString(std::string first_string,std::string line)
// {
    
// }

bool Request::parseHeaderFields_()
{
    // std::istringstream iss (line_);
    // std::string subchunk;
    std::string first_string;
    std::string second_string;
    // int count_word = 0;
    // int i = 0;
    // std::string token_key;
    // bool same_token_key = false;
    int pos_seperator = 0;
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

    if(!one_seperator_and_pos(line_,pos_seperator))
        return(false);
    std::cout<<pos_seperator<<std::endl;

    // first_string = line_.substr(0,pos_seperator);
    // if(!firstString( first_string ,line_))
    //     return(false);
    // if(!parse_second_string(line_))
    //     return(false);
    second_string = line_.substr(pos_seperator + 1,line_.size());
    std::cout<<first_string<<"--"<<second_string<<std::endl;

    
    
    
    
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

static bool is_all_uppercase(const std::string& str) {
    for (std::string::const_iterator it = str.begin(); it != str.end(); ++it) {
        if (std::isalpha(*it) && !std::isupper(*it)) {
            return false;
        }
    }
    return true;
}

 static bool isTChar(char c) {
        return (std::isalnum(static_cast<unsigned char>(c)) ||  // ALPHA / DIGIT
                c == '!' || c == '#' || c == '$' || c == '%' ||
                c == '&' || c == '\'' || c == '*' || c == '+' ||
                c == '-' || c == '.' || c == '^' || c == '_' ||
                c == '`' || c == '|' || c == '~');
    }

    static bool isTCharString(const std::string& s) {
        for (std::string::const_iterator it = s.begin(); it != s.end(); ++it) {
            if (!isTChar(*it))
                return false;
        }
        return true;
    }

bool Request::parseRequestLine_()
{

    // Skipping CRLF
    if (line_.empty())
        return true;

    std::string token;
    std::istringstream iss(line_);

    getline(iss, method_, SP_);
    if (method_.empty() || !is_all_uppercase(method_) || !isTCharString(method_)) {
        return false;
    }
    iss >> http_io::skip_spaces;
    getline(iss, request_uri_, SP_);
    if (request_uri_[0] != '/' || !isValidURI(request_uri_)) {
        return false;
    }
    iss >> http_io::skip_spaces;
    getline(iss, token, '/');
    if (token != "HTTP") {
        return false;
    }
    getline(iss, http_version_, SP_);
    if (http_version_ != "1.1") {
        return false;
    }
    std::cout << "Yo!" << std::endl;
    iss >> http_io::skip_spaces;
    if (!iss.eof()) {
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
    ssize_t read_fd = -1;
    int socket_fd = ::open(av,O_NONBLOCK , O_RDONLY );
    if(socket_fd < 0)
        return(false);
    
    while (parse_status_ != DONE_ && read_fd)
    {
        read_fd = ::read(socket_fd,buff, BUFFER_SIZE);
        if(read_fd < 0)
          return(false);
        buffer_ += std::string(buff, read_fd);
    
        
        // int j = 0;
        while (parse_status_ < BODY_ && getLineCRLF_()) 
        {
            if(isForbiddenChar(line_))
                return(false);
            switch (parse_status_)
            {
                // std::cout<< "-----je suis la------"<<std::endl;
                case REQUEST_LINE_:
                    if(!parseRequestLine_())
                        return(false);
                    break;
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
        // std::string line2;
        // while (getline(iss_, line2))  {
        //     std::cout << line2 << std::endl;
        // }
        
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
