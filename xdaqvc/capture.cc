#include "capture.h"
#include <cpr/cpr.h>
#include <limits>

namespace xvc {
std::optional<Camera::Cap> parse_capture_profile(const nlohmann::json &profile) {
    if(!profile.is_object() || !profile.contains("codec") ||
       (profile["codec"]!="jpeg" && profile["codec"]!="h265")) return std::nullopt;
    for(const auto name:{"width","height","fps_n","fps_d"}) {
        if(!profile.contains(name) || !profile[name].is_number_integer()) return std::nullopt;
        const auto value=profile[name].get<double>();
        if(value<=0 || value>(std::numeric_limits<int>::max)()) return std::nullopt;
    }
    return Camera::Cap{profile["codec"]=="h265"?"video/x-h265":"image/jpeg",std::nullopt,
        profile["width"].get<int>(),profile["height"].get<int>(),
        profile["fps_n"].get<int>(),profile["fps_d"].get<int>()};
}
nlohmann::json capture_start_payload(const CaptureRequest &request) {
    nlohmann::json value={{"id",request.id},{"name",request.name},{"port",request.port},
                         {"capability",request.capability.to_string()}};
    if(!request.stable_id.empty()) value["stable_id"]=request.stable_id;
    return value;
}

CaptureReply parse_capture_state(std::string_view response) {
    auto cameras=nlohmann::json::parse(response,nullptr,false);
    if(!cameras.is_array()) return {{},"Shared camera state is not an array",500};
    auto rows=nlohmann::json::array();
    for(auto camera:cameras) {
        if(!camera.is_object() || !camera.contains("id") || !camera["id"].is_number_integer())
            return {{},"Shared camera state lacks camera identity",500};
        if(camera.contains("active_profile") && camera["active_profile"].is_object()) {
            const auto &profile=camera["active_profile"];
            if(!parse_capture_profile(profile)) return {{},"Invalid shared camera profile",500};
            camera["profile"]=profile;
            if(!camera.contains("srt_port") || !camera["srt_port"].is_number_integer()
               || camera["srt_port"].get<int>()<1024 || camera["srt_port"].get<int>()>65535)
                return {{},"Shared camera source has an invalid SRT port",500};
        }
        rows.push_back(std::move(camera));
    }
    return {{{"capture_only",true},{"cameras",rows}},"",200};
}

CaptureReply CaptureClient::state() const {
    auto response=cpr::Get(cpr::Url{base_+"/cameras"},cpr::Timeout{std::chrono::milliseconds{1500}},cpr::Redirect{false});
    if(response.error.code!=cpr::ErrorCode::OK) return {{},"Shared camera service is unreachable",0};
    if(response.status_code!=200) return {{},response.text,static_cast<int>(response.status_code)};
    return parse_capture_state(response.text);
}

CaptureReply CaptureClient::apply(const CaptureRequest &request) const {
    auto &cap=request.capability;
    if(request.id<0 || request.port<1024 || cap.width<=0 || cap.height<=0 || cap.fps_n<=0 || cap.fps_d<=0)
        return {{},"Select a supported shared camera profile",422};
    std::string endpoint;
    if(cap.media_type=="video/x-h265") endpoint="/h265";
    else if(cap.media_type=="image/jpeg" || cap.media_type=="video/x-raw") endpoint="/jpeg";
    else return {{},"Unsupported shared capture format",422};
    auto response=cpr::Post(cpr::Url{base_+endpoint},cpr::Header{{"Content-Type","application/json"}},
                            cpr::Body{capture_start_payload(request).dump()},cpr::Timeout{std::chrono::seconds{15}},cpr::Redirect{false});
    if(response.error.code!=cpr::ErrorCode::OK) return {{},"Shared source change could not be confirmed",0};
    if(response.status_code!=200) return {{},response.text,static_cast<int>(response.status_code)};
    auto current=state();
    if(!current) return current;
    for(const auto &camera:current.state["cameras"]) {
        const bool same=request.stable_id.empty()?camera["id"]==request.id:camera.value("stable_id",std::string{})==request.stable_id;
        if(same && camera.contains("profile") && camera.contains("srt_port") && camera["srt_port"]==request.port) {
            const auto &profile=camera["profile"];
            if(profile["width"]==cap.width && profile["height"]==cap.height && profile["fps_n"]==cap.fps_n
               && profile["fps_d"]==cap.fps_d && profile["codec"]==(cap.media_type=="video/x-h265"?"h265":"jpeg")) return current;
        }
    }
    return {{},"The selected camera/source was not confirmed after applying the change",409};
}
}
