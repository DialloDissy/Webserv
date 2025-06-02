/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/06/02 20:53:28 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#include "ServerConf.hpp"
#define BUFFER_SIZE 4000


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

Request::Request(): parse_status_(REQUEST_LINE_),byte_needed_(0)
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



static bool one_seperator_and_pos(std::string &line_,int &pos_separator )
{
    // recuperer excatement la cle 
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
    // if(word == 0)
    //     return(true);
    while(getline(iss,line,','))
    {
        if(!is_non_whitespace_string(line))
            return(false);
    }
    if(line.empty())
        return(false);
    return(true);
}

static bool parseSecondString(std::string &second_string,std::string &first_string,int pos_separator,std::string line,const std::string array_fields[],size_t size)
{
    int word = 0;
    if(first_string.empty())
        return(false);
    second_string = line.substr(pos_separator + 1, line.size());
    word = countWords(second_string);
    if(word == 0)
        return(true);
    if(first_string == "Host")
        if(word != 1)
            return(false);
    for (size_t i = 0; i < size; ++i)
    {
        if (array_fields[i] == first_string)
        {
            if(!handleComma(second_string))
            return(false);
            break;
        }
    }
    

    return(true);
}


static bool parseFirstString(std::string &first_string,std::string line,int pos_separator)
{
    int word = 0;
    int i = 0;
    int last_occ = 0;
    int first_occ = 0;
    first_string = line.substr(i,pos_separator);
    word = countWords(first_string);
    if(word != 1)
        return false;
    while(isspace(first_string[i]))
        i++;
    first_occ = i;
    while(first_string[i])
    {
        if(!isspace(first_string[i]))
            last_occ++;
        i++;
    }
    first_string = line.substr(first_occ,last_occ);
    
    return(true);
}
bool Request::parseHeaderFields_()
{
    std::string first_string;
    std::string second_string;
    int pos_separator = 0;
    size_t size = sizeof(Request::array_header_fields_) / sizeof(std::string);
    int flag = false;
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
    if(!parseSecondString(second_string,first_string,pos_separator,line_,array_header_fields_,size))
    return(false);
    if(header_fields_.count(first_string) > 0)
    {
        for (size_t i = 0; i < size; ++i)
        {
            if (array_header_fields_[i] == first_string)
            {
                if(is_non_whitespace_string(second_string))
                {
                    header_fields_[first_string]+= " , ";
                    header_fields_[first_string]+= second_string;
                }
                flag = true;
                break;
            }
        }
        if(flag == false)
            return(false);
    }
    else if (is_non_whitespace_string(second_string))
        header_fields_[first_string] = second_string;
    // else
    //     header_fields_[first_string];
    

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
        
        int Request::parseBody_()
        {
            if (header_fields_.count("Transfer-Encoding")
            && header_fields_.count("Content-Length")) {
                return ERROR_;
            }
            if (header_fields_.count("Transfer-Encoding")) {
                return getBodyByTransferEncoding_();
            }
            else if (header_fields_.count("Content-Length")) {
                return getBodyByContentLength_();
            }
            return DONE_;
        }   
        


static long stringToInt(const std::string& str) 
{
    int i  = 0;
    
    while(isspace(str[i]))
        i++;
    if(!isdigit(str[i]))
        return(-1);
    std::istringstream iss(str);
    long result;
    iss >> result;
    // Vérifie si la conversion a échoué
    if (iss.fail() || !iss.eof()) 
    {
        std::cerr << "Erreur de conversion: '" << str << "'" << std::endl;
        return (-1);  
    }
    return (result);
}

int Request::getBodyByTransferEncoding_()
{
    return(0);
}
        
int Request::getBodyByContentLength_()
{
    int buffer_length = 0;
    if(byte_needed_ == 0)
    {
        byte_needed_ = stringToInt(header_fields_["Content-Length"]);
        if(byte_needed_ < 0 || byte_needed_ > ServerConf::MAX_BODY_SIZE)
            return(0);
    }
    buffer_length = buffer_.size();
    std::cout<<"buffer length :"<<buffer_length<<std::endl;
    std::cout<<"content length :"<<byte_needed_<<std::endl;
    if(buffer_length < byte_needed_)
    {
        message_body_ += buffer_.substr(0,buffer_length);
        byte_needed_ -= buffer_length; 
        buffer_ = buffer_.erase(0,buffer_length);
        
        return(1);
    }
    std::cout<<"buffer length :"<<buffer_length<<std::endl;
    std::cout<<"content length :"<<byte_needed_<<std::endl;
    message_body_ += buffer_.substr(0,byte_needed_);
    buffer_ = buffer_.erase(0,byte_needed_);
    return  parse_status_ = DONE_;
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
        // std::map<std::string,std::string>::iterator it;
        // int a = 0;
        // for (it = header_fields_.begin(); it != header_fields_.end(); ++it) 
        // {
        //     std::cout << "num : "<<a<<" "<< it->first << ": " << it->second << std::endl;
        //     a++;
        // }
        std::cout<< "---buffer before body--- : "<<buffer_<<std::endl;
        
        
        if (parse_status_ == BODY_) {
            if(parseBody_() == ERROR_)
            {
                return(false);
            }
        }
        
        
        // std::string line2;
        // while (getline(iss_, line2))  {
            //     std::cout << line2 << std::endl;
            // }
            
        }
        std::cout<<"----------MESSAGE-BODY-------------"<<std::endl;
        std::cout<<message_body_<<std::endl;
        std::cout<<"----------BUFFER-------------"<<std::endl;
        std::cout<<buffer_<<std::endl;
        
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
            
    size_t pos = buffer_.find("^\n"); //changer ^ par /r
    if (pos == std::string::npos) {
        return 0;  // No complete line yet
    }
    line_ = buffer_.substr(0, pos);
    buffer_.erase(0, pos + 2);
    return 1;

}
