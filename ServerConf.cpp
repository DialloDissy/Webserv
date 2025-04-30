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


static bool checkSize(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > INT_MAX)
         return false;
        else 
            return true;
    }
    else
    {
        return false;   
    }
}


void ServerConf::handleErrorPage_(std::string line)
{
    std::istringstream iss(line);
    std::string chunk;
    std::string sub_chunk;
    int i = 0;
    int countword = 0;
    long nbr = 0 ;
    char *end;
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
            while(iss_chunk>>sub_chunk)
            {
                countword ++;
                if(countword > 2)
                {
                    parse_status_ = false;
                    return;
                }
                if(countword == 1)
                {
                    for (int j = 0; sub_chunk[j]; j++)
                    {
                        if(!std::isdigit(sub_chunk[i]))
                        {
                            parse_status_ = false;
                            return;
                        }
                    }
                    nbr = strtol(sub_chunk.c_str(), &end, 10);
                    if(!checkSize(nbr))
                    {
                        parse_status_ = false;
                        return;
                    }
                }
                if(countword == 2)
                {
                    error_pages_[nbr] = sub_chunk;
                }
            }
        }
    }
    if(i <=1)
        parse_status_= false;
}

bool ServerConf::parseConf_(std::ifstream& ifs){

    std::string     line;
    while(getline(ifs,line))
    {

         if (line.find("error_page:") != std::string::npos)
         {
            handleErrorPage_(line);
            // for (std::map<unsigned int, std::string>::iterator it = error_pages_.begin(); it != error_pages_.end(); ++it) {
            //     std::cout << "Code: " << it->first << " - Message: " << it->second << std::endl;
            // }
        }
          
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
        // else if (line.find("listen"))
        //     yyuuuu(line);
        if (line.find("server:") == 0)
            break;
        if(!parse_status_)
            return(false);
    }
    
    return true;
}