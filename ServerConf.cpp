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


static bool has_exact_key(const std::string& line, const std::string& key)
{
    std::string::size_type pos = line.find(key);
    if (pos == std::string::npos)
        return false;

    // check que ce n'est pas une sous-partie d'un mot
    if (pos != 0 && !std::isspace(line[pos - 1]))
        return false;

    return true;
}


std::string ServerConf::handleIndex_(std::string line)
{
    std::istringstream iss(line);
    std::string chunk;
    int i = 0;
    int countword = 0;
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
            std::istringstream iss_chunk(chunk);
            while(iss_chunk>>chunk)
            countword ++;
            if(countword == 1)
            {
                return(chunk);
            }
            else if(countword > 1)
            {
                parse_status_ = false;
                return(NULL);    
            }
        }
    }
    if(i <=1)
        parse_status_= false;
    return(NULL);

}



bool ServerConf::parseConf_(std::ifstream& ifs){

    std::string     line;
    while(getline(ifs,line))
    {

        //  if (line.find("listen:"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        if (has_exact_key(line,"index"))
        {
            if(index.empty())
            {
                index = handleIndex_(line);
                std::cout<<index<<std::endl;
            }
            /// else pour les autres index

        }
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