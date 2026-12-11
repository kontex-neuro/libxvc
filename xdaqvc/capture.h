#pragma once
#include "camera.h"
#include "endpoint.h"
#include <nlohmann/json.hpp>

namespace xvc {
struct CaptureRequest {
    int id;
    std::string stable_id;
    std::string name;
    unsigned short port;
    Camera::Cap capability;
};
struct CaptureReply {
    nlohmann::json state;
    std::string error;
    int status = 0;
    explicit operator bool() const { return status == 200 && error.empty(); }
};
nlohmann::json capture_start_payload(const CaptureRequest &request);
std::optional<Camera::Cap> parse_capture_profile(const nlohmann::json &profile);
CaptureReply parse_capture_state(std::string_view response);
class CaptureClient {
public:
    explicit CaptureClient(std::string base=device_url()):base_(std::move(base)) {}
    CaptureReply state() const;
    CaptureReply apply(const CaptureRequest &request) const;
private:
    std::string base_;
};
}
