#include "endpoint.h"
#include <charconv>
#include <cstdlib>
#include <format>
#include <string_view>

namespace xvc {
std::string device_host() {
    const auto value=std::getenv("THORVISION_DEVICE_HOST");
    return value && *value ? value : "192.168.177.100";
}
int device_port() {
    if(const auto value=std::getenv("THORVISION_DEVICE_PORT")) {
        const std::string_view text(value);
        int port=0;
        const auto parsed=std::from_chars(text.data(),text.data()+text.size(),port);
        if(parsed.ec==std::errc{} && parsed.ptr==text.data()+text.size() && port>0 && port<=65535)
            return port;
    }
    return 8000;
}
std::string device_url() {return std::format("http://{}:{}",device_host(),device_port());}
}
