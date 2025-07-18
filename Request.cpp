/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/05/07 15:29:46 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/10 21:07:20 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#include "ServerConf.hpp"
#include "Logger.hpp"
#include "utils.hpp"

#define BUFFER_SIZE 4096


const char  Request::SP_ = ' ';
// const char  Request::CR_ = '\r';
const char  Request::CR_ = '\r';
const char  Request::LF_ = '\n';
const char*  Request::OWS_ = " \t";
const char*  Request::CRLF_ = "\r\n";
const char* Request::TRANSFER_ENCODING_FIELDNAME = "transfer-encoding";
const char* Request::HOST_FIELDNAME = "host";
const char* Request::CONTENT_LENGTH_FIELDNAME = "content-length";
const char* Request::CONTENT_TYPE_FIELDNAME = "content-type";
const char* Request::TRAILER_FIELDNAME = "trailer";
const char* Request::CHUNKED_= "chunked";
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
    "Proxy-Authenticate",
    "Trailer",
    TRANSFER_ENCODING_FIELDNAME,
    "Upgrade",
    "Vary",
    "Via",
    "Warning",
    "WWW-Authenticate",
    "Expect",
};


Request::Request():
    connection_closed_(false),
    parse_status_(REQUEST_LINE_),
    decode_state_(READ_ENCODING_),
    chunk_size_(0),
    byte_needed_(0)
{   
}

Request::~Request(){};

Request::Request(const Request &other):
    status_code_(other.status_code_),
    last_activity_(other.last_activity_),
    connection_closed_(false),
    header_fields_(other.header_fields_),
    message_body_(other.message_body_),
    method_(other.method_),
    path_(other.path_),
    host_(other.host_),
    query_(other.query_),
    http_version_(other.http_version_),
    parse_status_(other.parse_status_),
    decode_state_(other.decode_state_),
    chunk_size_(other.chunk_size_),
    byte_needed_(other.byte_needed_),
    line_(other.line_),
    buffer_(other.buffer_)
{
}

// Request &Request::operator=(const Request &rhs)
// {
//     if(this != &rhs)
//     {
//         header_fields_ = rhs.header_fields_;
//         message_body_ = rhs.message_body_;
//         method_ = rhs.method_;
//         path_ = rhs.path_;
//         host_ = rhs.host_;
//         query_ = rhs.query_;
//         http_version_ = rhs.http_version_;
//     }
//     return(*this);
// }

// WARN - percentage encoded not accepted because no UTF8 handling
// static bool isValidHTTPHost(const std::string& s) {
//     static const std::string unreserved_non_alnum  = "-._~";
//     static const std::string hex_digit = "0123456789ABCDEFabcdef";
//     static const std::string sub_delims = "!$&'()*+,;=";

//     if (s.empty()) {
//         return false;
//     }

//     Logger::log(LOG_TRACE) << "[function call] isValidHTTPHost()";
//     Logger::log(LOG_TRACE) << "s: " << s;
//     for (size_t i = 0; i < s.size(); ++i) {
//         char c = s[i];
//         if (
//             !std::isalnum(c) && unreserved_non_alnum.find(c) == std::string::npos &&
//             sub_delims.find(c) == std::string::npos
//         ) {
//             Logger::log(LOG_TRACE) << "returned false on index " << i;
//             Logger::log(LOG_TRACE) << "[end function] isValidHTTPHost()";
//             return false;
//         }
//     }
//     Logger::log(LOG_TRACE) << "[end function] isValidHTTPHost()";
//     return true;
// }

static bool one_seperator_and_pos(std::string &line_,int &pos_separator )
{
    // recuperer excatement la cle 
    // int count_separator = 0;
    
    for(unsigned long i = 0;i<line_.size() ;i++)
    {
        if(line_[i]== ':')
        {
                pos_separator = i;
                return(true);
        }
    }
    // if(count_separator != 1)
    //     return(false);
    return(false);  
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
    if(caseInsensitiveEquality(first_string, Request::HOST_FIELDNAME))
        if(word != 1)
            return(false);
    for (size_t i = 0; i < size; ++i)
    {
        if (caseInsensitiveEquality(array_fields[i], first_string))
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
    // int word = 0;
    // int i = 0;
    // int last_occ = 0;
    // int first_occ = 0;
    first_string = getLowerStr(line.substr(0,pos_separator));
    if (!isTCharString(first_string))
        return false;
    // word = countWords(first_string);
    // if(word != 1)
    //     return false;
    // while(isspace(first_string[i]))
    //     i++;
    // first_occ = i;
    // while(first_string[i])
    // {
    //     if(!isspace(first_string[i]))
    //         last_occ++;
    //     i++;
    // }
    // first_string = getLowerStr(line.substr(first_occ,last_occ));
    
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
            if (header_fields_.count(HOST_FIELDNAME) && host_.empty()) {
                std::string value = trim(header_fields_[HOST_FIELDNAME], OWS_);
                size_t  end_host = value.find(':');
                host_ = value.substr(0, end_host);
            }
            if (!header_fields_.count(HOST_FIELDNAME) || !isValidHTTPHost(host_)) {
                return false;
            }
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


static bool is_all_uppercase(const std::string& str) {
    for (std::string::const_iterator it = str.begin(); it != str.end(); ++it) {
        if (std::isalpha(*it) && !std::isupper(*it)) {
            return false;
        }
    }
    return true;
}

//  static bool isTChar(char c) {
//     return (std::isalnum(static_cast<unsigned char>(c)) ||  // ALPHA / DIGIT
//             c == '!' || c == '#' || c == '$' || c == '%' ||
//             c == '&' || c == '\'' || c == '*' || c == '+' ||
//             c == '-' || c == '.' || c == '^' || c == '_' ||
//             c == '`' || c == '|' || c == '~');
// }

// static bool isTCharString(const std::string& s) {
//     for (std::string::const_iterator it = s.begin(); it != s.end(); ++it) {
//         if (!isTChar(*it))
//             return false;
//     }
//     return true;
// }



static bool isValidURIScheme(const std::string& s) {
    //   scheme      = ALPHA *( ALPHA / DIGIT / "+" / "-" / "." )
    if (!::isalpha(s[0])) {
        return false;
    }
    for (size_t i = 1; i < s.size(); ++i) {
        int c = s[i];
        if (!::isalnum(c) && c != '+' && c != '-' && c != '.') {
            return false;
        } 
    }
    return true;
}

// static bool isValidAbsoluteFormURI(const std::string& s) {
//     Logger::log(LOG_TRACE) << "[function call] isValidAbsoluteFormURI()";
//     // 1. Check if URI contains ":" — if not, error 400
//     // 2. Check that after ":" is "//" — if not, error 400
//     size_t  start = s.find("://");
//     Logger::log(LOG_TRACE) << "start: " << start;
//     if (start == std::string::npos) {
//         Logger::log(LOG_TRACE) << "[parsing error] no '://' in URI absolute-form";
//         return false;
//     }
//     // check if scheme is valid
//     if (!isValidURIScheme(s.substr(0, start))) {
//         Logger::log(LOG_TRACE) << "[parsing error] invalid uri scheme in URI absolute-form";
//         return false;

//     }
//     // 3. Extract everything between "//" and next "/" or end → authority
//     start += 3;
//     size_t end;
//     // TODO - you should search up to the first ?, if no occurences up to the first #, if no occurences, it would take the whole string
//     {
//         size_t htag_pos = s.find('#', start);
//         size_t question_mark_pos = s.find('?', start);
//         end = (htag_pos < question_mark_pos) ? htag_pos : question_mark_pos;

//     }
//     Logger::log(LOG_TRACE) << "start: " << start;
//     Logger::log(LOG_TRACE) << "end: " << end;
//     std::string hier_part = s.substr(start, end - start);
//     Logger::log(LOG_TRACE) << "hier part: " << hier_part;
//     std::string authority, path_abs_empty;
//     {
//         size_t  auth_end = hier_part.find('/');
//         authority = hier_part.substr(0, auth_end);
//         path_abs_empty = (auth_end < hier_part.size() ? hier_part.substr(auth_end) : "");
//     }
//     Logger::log(LOG_TRACE) << "authority: " << authority;
//     Logger::log(LOG_TRACE) << "path abs_empty: " << path_abs_empty;
//     // b. Else → IPv4 or domain
//     //     - Split at ":" if present → host and port
//     std::string host, port;
//     {
//         std::istringstream  iss(authority);
//         getline(iss, host, ':');
//         Logger::log(LOG_TRACE) << "host: " << host;
//         getline(iss, port);
//         Logger::log(LOG_TRACE) << "port: " << port;
//         // 4. Validate:
//         // - Port (if any) is numeric and in [1, 65535]
//         // - Host is not empty, no userinfo, valid chars
//         if (!port.empty()) {
//             char *end_str;
//             long port_int = strtol(port.c_str(), &end_str, 10);
//             Logger::log(LOG_TRACE) << "port_int: " << port_int;
        
//             if (iss.fail() || !iss.eof() || !(checkIntPort(port_int) && end_str[0] == '\0')) {
//               return false;
//             }
    
//         }
//     }
//     if (host.empty() || !isValidHTTPHost(host)) {
//         return false;
//     }
//     // 5. Parse path:
//     // - Everything after host[:port]
//     std::string query;
//     if (end < s.size()) {
//         size_t start_query = end;
//         size_t end_query = s.find('#');
//         query = s.substr(start_query, end_query - start_query);
//     }
//     // - Validate that it uses only valid URI characters
//     Logger::log(LOG_TRACE) << "query: " << query;
//     if (!isValidURI(path_abs_empty) || !isValidURI(query)) {
//         return false;
//     }
//     // - Reject unescaped spaces or bad %
//     // ... todo maybe 
//     return true;
// }

static bool    parseAbsoluteFormURI(const std::string& request_target, std::string& path, std::string& host, std::string& query) {
    size_t start_hier;
    {
        size_t scheme_sep = request_target.find("://");
        if (scheme_sep == std::string::npos) {
            Logger::log(LOG_TRACE) << "[parsing error] no '://' in URI absolute-form";
            return false;
        }
        if (!isValidURIScheme(request_target.substr(0, scheme_sep))) {
            Logger::log(LOG_TRACE) << "[parsing error] invalid uri scheme in URI absolute-form";
            return false;
        }
        start_hier = scheme_sep + 3;
    }
    size_t end_hier;
    {
        size_t htag_pos = request_target.find('#', start_hier);
        size_t question_mark_pos = request_target.find('?', start_hier);
        end_hier = (htag_pos < question_mark_pos) ? htag_pos : question_mark_pos;
    }
    std::string hier_part = request_target.substr(start_hier, end_hier - start_hier);
    std::string authority;
    {
        size_t end_auth = hier_part.find('/');
        authority = hier_part.substr(0, end_auth);
        path = (end_auth < hier_part.size() ? hier_part.substr(end_auth) : "");
        if (!isValidURI(path)) {
            return false;
        }
        size_t end_host = authority.find(':');
        host = authority.substr(0, end_host);
        if (!isValidHTTPHost(host)) {
            return false;
        }
        std::string port;
        port = (end_host < authority.size()) ? authority.substr(end_host + 1) : "";
        if (!port.empty()) {
            char *end_str;
            long port_int = strtol(port.c_str(), &end_str, 10);
            Logger::log(LOG_TRACE) << "port_int: " << port_int;
        
            if (end_str[0] != '\0' || !checkIntPort(port_int)) {
              return false;
            }
        }
    }
    if (end_hier < request_target.size()) {
        size_t start_query = end_hier + 1;
        size_t end_query = request_target.find('#');
        query = request_target.substr(start_query, end_query - start_query);
        if (!isValidURI(query)) {
            return false;
        }
    }
    return true;
}

static bool    parseOriginFormURI(const std::string& request_target, std::string& path,  std::string& query) {
    size_t htag_pos = request_target.find('#');
    size_t question_mark_pos = request_target.find('?');
    size_t end_path = (htag_pos < question_mark_pos) ? htag_pos : question_mark_pos;
    path = request_target.substr(0, end_path);
    if (!isValidURI(path)) {
        return false;
    }
    if (end_path < request_target.size()) {
        size_t start_query = end_path + 1;
        size_t end_query = request_target.find('#');
        query = request_target.substr(start_query, end_query - start_query);
        if (!isValidURI(query)) {
            return false;
        }
    }
    return true;
}

bool Request::parseRequestLine_()
{
    Logger::log(LOG_TRACE) << "parseRequestLine_() called";
    // Skipping CRLF
    if (line_.empty())
        return true;

    std::string token;
    std::istringstream iss(line_);

    getline(iss, method_, SP_);
    if (method_.empty() || !is_all_uppercase(method_) || !isTCharString(method_)) {
        Logger::log(LOG_WARN) << "\"" << line_ << "\": invalid method";
        status_code_ = 400;
        return false;
    }
    std::string request_target;
    getline(iss, request_target, SP_);
    if (request_target[0] != '/' && !parseAbsoluteFormURI(request_target, path_, host_, query_)) {
        Logger::log(LOG_WARN) << "\"" << line_ << "\": invalid absolute-form URI";
        status_code_ = 400;
        return false;
    }
    else if(request_target[0] == '/' && !parseOriginFormURI(request_target, path_, query_)) {
        Logger::log(LOG_WARN) << "\"" << line_ << "\": invalid origine-form URI";
        status_code_ = 400;
        return false;
    }
    if (!normalizeURL(path_)) {
        Logger::log(LOG_WARN) << "\"" << path_ << "\": failed to normalize URL";
        status_code_ = 400;
        return false;
    }
    getline(iss, token, '/');
    if (token != "HTTP") {
        Logger::log(LOG_WARN) << "\"" << line_ << "\": bad format HTTP version";
        status_code_ = 400;
        return false;
    }
    getline(iss, http_version_);
    if (http_version_ != "1.1") {
        Logger::log(LOG_WARN) << "\"" << line_ << "\": non-handled HTTP version";
        status_code_ = 505;
        return false;
    }
    if (!iss.eof()) {
        Logger::log(LOG_WARN) << "\"" << line_ << "\": unexpected token(s) after HTTP version";
        status_code_ = 400;
        return false;
    }
    Logger::log(LOG_DEBUG) << "Request line parsing result:";
    Logger::log(LOG_DEBUG) << "  - method: '" << method_ << "'";
    Logger::log(LOG_DEBUG) << "  - path: '" << path_ << "'";
    Logger::log(LOG_DEBUG) << "  - host: '" << host_ << "'";
    Logger::log(LOG_DEBUG) << "  - query: '" << query_ << "'";
    Logger::log(LOG_DEBUG) << "  - http_version: '" << http_version_ << "'";

    parse_status_ = HEADER_FIELDS_;
    return true;
}

int Request::parseBody_()
{
	if (header_fields_.count(TRANSFER_ENCODING_FIELDNAME)
        && header_fields_.count(CONTENT_LENGTH_FIELDNAME)) {
		return ERROR_;
	}
	if (header_fields_.count(TRANSFER_ENCODING_FIELDNAME)) {
		return getBodyByTransferEncoding_();
	}
	if (!header_fields_.count(TRANSFER_ENCODING_FIELDNAME)
        && !header_fields_.count(CONTENT_LENGTH_FIELDNAME)) {
        return parse_status_ = DONE_;
    }
    return getBodyByContentLength_();
}   

bool    Request::parseBodyChunkReadSize_(int& status)
{
    //─── STEP 1: Read “chunk-size” line ───────────────────────
    size_t index_crlf = buffer_.find(CRLF_);
    if (index_crlf == std::string::npos) {
        return status = NEED_MORE_DATA_, false;
    }
    // extract and consume the size line
    std::string line = buffer_.substr(0, index_crlf);
    buffer_.erase(0, index_crlf + 2);
    std::istringstream  iss(line);
    std::string token;
    getline(iss, token, ';'); // we don't check grammar after the ; since we ignore after it
    if (!std::isalnum(token[0])) {
        // respond 400 Bad Request
        return status = ERROR_, false;
    }
        // std::cout << token << std::endl;
    // parse hex; reject on error
    if (!extractHex(token, chunk_size_)) {
        // respond 400 Bad Request
        return status = ERROR_, false;

    }
        // std::cout << "chunk size: " << chunk_size_ << std::endl;
    // decide next state
    decode_state_ = (chunk_size_ > 0 ? READ_DATA_ : READ_TRAILER_);
    return true;
}

bool    Request::parseBodyChunkData_(int& status)
{
    //─── STEP 2: Read chunk-data ────────────────────────────
    // need chunk_size bytes + trailing CRLF
    if (buffer_.length() < chunk_size_ + 2) {
        return status = NEED_MORE_DATA_, false;
    }
    
    // extract data
    if (message_body_.length() + chunk_size_ > ServerConf::MAX_BODY_SIZE) {
        // respond  413 Payload Too Large
        return status = ERROR_, false;
    }
    std::string data_chunk = buffer_.substr(0, chunk_size_);
    if (buffer_.compare(chunk_size_, 2, CRLF_) != 0) {
        // respond 400 Bad Request
        return status = ERROR_, false;
    }

    // append and accumulate length
        // std::cout << "data chunk: " << data_chunk << std::endl;
    message_body_.append(data_chunk.data(), chunk_size_);
        // std::cout << "message body length: " << message_body_.length() << std::endl;
        // std::cout << "message body: " << message_body_ << std::endl;
     
    // remove consumed bytes
    buffer_.erase(0, chunk_size_ + 2);
    
    // loop back for next chunk-size
    decode_state_ = READ_SIZE_;
    return true;
}

bool Request::isAllowedTrailerHeader_(const std::string& line) {
    // (normalized to lower-case before calling this)
    static const char* forbidden[] = {
        // — Message framing (RFC 7230 § 4.1):
        "transfer-encoding",
        "content-length",

        // — Routing (RFC 7230 § 5.4):
        "host",

        // — Request modifiers / conditional (RFC 7231 § 5):
        "if-match",
        "if-none-match",
        "if-modified-since",
        "if-unmodified-since",
        "if-range",

        // — Authentication (RFC 7235):
        "authorization",
        "proxy-authorization",
        "www-authenticate",
        "proxy-authenticate",
        // — Cookies (RFC 6265):
        "cookie",
        "set-cookie",

        // — Response control data (RFC 7231 § 7.1):
        "cache-control",
        "expires",
        "age",
        "warning",

        // — Payload processing (RFC 7231 § 3.1.2.1):
        "content-encoding",
        "content-type",
        "content-range",

        // — The Trailer header itself
        "trailer"
    };
    static const size_t n = sizeof(forbidden)/sizeof(*forbidden);

    std::istringstream  iss(line);
    std::string name;
    getline(iss, name, ':');
    for (size_t i = 0; i < n; ++i) {
        if (caseInsensitiveEquality(name, forbidden[i])) {
            return false;  // not allowed in a trailer
        }
    }
    return true;  // everything else is permitted
}

bool    Request::parseBodyChunkTrailer_(int& status)
{
    //─── STEP 3: Read trailers ──────────────────────────────
    size_t index_crlf = buffer_.find(CRLF_);
    if (index_crlf == std::string::npos) {
        return status = NEED_MORE_DATA_, false;
    }
    
    std::string line = buffer_.substr(0, index_crlf);
    buffer_.erase(0, index_crlf + 2);

    if (line.empty()) {
        decode_state_ = READ_DONE_;
        parse_status_ = DONE_;
        return false;
    }
    if (isForbiddenHeaderFieldChar(line)) {
        // respond 400 Bad Request
        return status = ERROR_, false;
    }
    
    if (isAllowedTrailerHeader_(line)) {
        line_ = line;
        if (!parseHeaderFields_()) {
            // respond 400 Bad Request
            return status = ERROR_, false;
        }
    }
    // else ignore unknown trailer
    return true;

}

bool    Request::parseBodyChunkFinalRoutine_(int& status) {
    //─── STEP 4: Finalize ──────────────────────────────────
    // set Content-Length and clean up TE/Trailer headers
    header_fields_[CONTENT_LENGTH_FIELDNAME] =  nbrToStr(message_body_.length());
    header_fields_[TRANSFER_ENCODING_FIELDNAME].clear();
    // We could check message body integrety by checking if header field listed in Trailer are present
    header_fields_.erase(TRAILER_FIELDNAME);

    return status = DONE_, true;
}

bool Request::parseTransferEncoding_(int& status) {
    std::string raw = header_fields_[TRANSFER_ENCODING_FIELDNAME];
    std::istringstream iss(raw);
    std::string token;
    int count = 0;

    while (std::getline(iss, token, ',')) {
        token = getLowerStr(trim(token, OWS_));  // drop OWS and downcase

        // If it's not exactly "chunked", we don't support it
        if (token != CHUNKED_) {
            // unsupported transfer-coding
            // respond(501, "Not Implemented");
            return status = ERROR_, false;
        }

        count++;
        // If they ever specify chunked more than once, that's a 400
        if (count > 1) {
            // respond(400, "Bad Request");
            return status = ERROR_, false;
        }
    }

    // Must have exactly one "chunked"
    if (count == 0) {
        // TE header present but no chunked coding → 400
        // respond(400, "Bad Request");
        return status = ERROR_, false;
    }

    return decode_state_ = READ_SIZE_, true;
}


int Request::getBodyByTransferEncoding_()
{
    static bool (Request::*decode_routine[NB_DECODE_STATE_])(int&) = {
        &Request::parseTransferEncoding_,
        &Request::parseBodyChunkReadSize_,
        &Request::parseBodyChunkData_,
        &Request::parseBodyChunkTrailer_,
        &Request::parseBodyChunkFinalRoutine_
    };

    int status = NEED_MORE_DATA_;
    while ((this->*decode_routine[decode_state_])(status));

    return status;
}
        
int Request::getBodyByContentLength_()
{
    int buffer_length = 0;
    if(byte_needed_ == 0)
    {
        byte_needed_ = stringToInt(header_fields_[CONTENT_LENGTH_FIELDNAME]);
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

bool Request::parse(int socket_fd, HttpStatusCode& status_code, time_t& last_activity, struct epoll_event ev)
{
    // input loading
    status_code_ = status_code;
    last_activity_ = last_activity;

    if (parse_status_ == DONE_) {
        parse_status_ = REQUEST_LINE_;
    }
    char buff[BUFFER_SIZE];
    memset(buff, '\0', BUFFER_SIZE);
    Logger::log(LOG_DEBUG) << "Request::parse() called";
    // if (!(ev.events & EPOLLIN)) {
    //     return false;
    // }
    (void)ev;
    ssize_t bytes_read = ::read(socket_fd,buff, BUFFER_SIZE);
    Logger::log(LOG_TRACE) << "bytes read: " << bytes_read;
    if (bytes_read == 0) {
        // connection_closed_ = true;
        // input update
        status_code = status_code_;
        last_activity = last_activity_;
        return false;
    }
    if(bytes_read < 0) {
        // input update
        status_code = status_code_;
        last_activity = last_activity_;
        return(false);
    }
    buffer_ += std::string(buff, bytes_read);

    Logger::log(LOG_TRACE) << "Request::parse(): buffer: " << buffer_;

    // int j = 0;
    Logger::log(LOG_TRACE) << "buffer size = " << buffer_.size();

    while (parse_status_ < BODY_ && getLineCRLF_()) 
    {
        Logger::log(LOG_TRACE) << "line = " << line_;
        if(isForbiddenHeaderFieldChar(line_))
            return(status_code_ = 400,false);
        switch (parse_status_)
        {
            // std::cout<< "-----je suis la------"<<std::endl;
            case REQUEST_LINE_:
                if(!parseRequestLine_()) {
                    // input update
                    status_code = status_code_;
                    last_activity = last_activity_;
                    return(false);
                }
                break;
            case HEADER_FIELDS_:
            {
                // std::cout<<"----------------"<< line_<<std::endl;
                if(!parseHeaderFields_()) {
                    status_code_ = 400;
                    // input update
                    status_code = status_code_;
                    last_activity = last_activity_;
                    return(false);
                }
            }
            default:
                break;
            
        }
        // std::cout<< "line " << j++ << ":" << line_ <<std::endl; 
        line_.clear();

    }

    Logger::log(LOG_TRACE) << "parse status: " << parse_status_;
    // std::map<std::string,std::string>::iterator it;
    // int a = 0;
    // for (it = header_fields_.begin(); it != header_fields_.end(); ++it) 
    // {
    //     std::cout << "num : "<<a<<" "<< it->first << ": " << it->second << std::endl;
    //     a++;
    // }
    
    if (parse_status_ == BODY_) {
        std::cout<< "body"<<std::endl;  
        if(parseBody_() == ERROR_)
        {
            std::cerr << "Error parsing body" << std::endl;
            // input update
            status_code = status_code_;
            last_activity = last_activity_;
            status_code_ = 400;
            return(false);
        }
    }
    
    
    // std::string line2;
    // while (getline(iss_, line2))  {
        //     std::cout << line2 << std::endl;
        // }
        
    Logger::log(LOG_TRACE) << "parse status: " << parse_status_;

    std::cout<<"----------BUFFER-------------"<<std::endl;
    std::cout<<buffer_<<std::endl;
        
    std::cout << "message body: ";
    for (size_t i = 0; i < message_body_.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(message_body_[i]);
        if (isprint(c)) {
            std::cout << message_body_[i];
        } else {
            printf("\\x%02X", c);
        }
    }
    std::cout << std::endl;
        std::map<std::string,std::string>::iterator it;
        int a = 0;
        for (it = header_fields_.begin(); it != header_fields_.end(); ++it) 
        {
            std::cout << "num : "<<a<<" "<< it->first << ": " << it->second << std::endl;
            a++;
        }
    
    if (parse_status_ == DONE_) {
        Logger::log(LOG_TRACE) << "parsing done !";
        last_activity_ = std::time(0);
          // input update
            status_code = status_code_;
            last_activity = last_activity_;
        return false;
    }
    // input update
    status_code = status_code_;
    last_activity = last_activity_;
    return true;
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
            
    size_t pos = buffer_.find(CRLF_); //changer ^ par /r
    if (pos == std::string::npos) {
        return 0;  // No complete line yet
    }
    line_ = buffer_.substr(0, pos);
    buffer_.erase(0, pos + 2);
    return 1;

}
