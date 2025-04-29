#include <ServerConf.hpp>

ServerConf::ServerConf(){};
ServerConf::~ServerConf(){};
ServerConf::ServerConf(const ServerConf &other)
{
    *this = other;
};

ServerConf &ServerConf::operator=(const ServerConf &rhs)
{
    if(this != &rhs)
    {
        listen_ = rhs.listen_;
        server_name_ = rhs.server_name_;
        client_max_body_size_ = rhs.client_max_body_size_;
        allowed_methods_ = rhs.allowed_methods_;
        root_ = rhs.root_;
        error_pages_ = rhs.error_pages_;
        location_ = rhs.location_;
    }
    return(*this);
}

ServerConf::ServerConf(std::ifstream& ifs): parse_status_(true), autoindex_("off")
{
    if(!parseConf_(ifs))
        throw ServerConf::ParsingConfException();
}

const char* ServerConf::ParsingConfException::what() const throw() {
    return "webserv: parsing conf error";
}

static bool checkIntSize(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > 1024)
         return false;
        else 
            return true;
    }
    else
    {
        return false;   
    }
}




void ServerConf::client_body_size_(std::string line)
{
    // std::cout<<line<<std::endl;
    std::istringstream iss(line);
    std::string chunk;
    int i = 0;
    int countword = 0;
    long nbr = 0;
    char  *end;
    
    
    while(getline(iss,chunk,':'))
    {
        i++;
        if( i > 2)
        {
            parse_status_ = false;
            break;
        }
        if(i == 2)
        {
            std::string rest;
            // std::cout<<chunk<<std::endl;
            std::istringstream iss_chunk(chunk);
            while(iss_chunk>>chunk)
                countword ++;
            if(countword == 1)
            {
                nbr = strtol(chunk.c_str(), &end, 10);
                if(!nbr)
                    parse_status_ = false;
            if(checkIntSize(nbr) == true && end[0] == '\0')
                client_max_body_size_ = nbr;
            else 
                parse_status_ = false;
            }
            else if(countword > 1)
                parse_status_ = false;    
        }
    }
    if(i <=1)
        parse_status_= false;
}


bool ServerConf::parseConf_(std::ifstream& ifs)
{

    std::string     line;
    // std::cout<<line<<std::endl;
    while(getline(ifs,line))
    {
        
        if (line.find("client_max_body_size:") != std::string::npos)
        {
            client_body_size_(line);
        }
        //  if (line.find("listen:"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        if (line.find("server:") == 0)
            break;
        if(!parse_status_)
            return(false);
    }
    
    return true;
}