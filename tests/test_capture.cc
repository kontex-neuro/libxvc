#include <catch2/catch_test_macros.hpp>
#include "capture.h"

TEST_CASE("Shared camera requests carry exact source capability identity and port without recorder config", "[capture]") {
    xvc::CaptureRequest request{3,"/dev/v4l/by-id/camera-a","camera",5001,{"image/jpeg",std::nullopt,640,480,30000,1001}};
    auto payload=xvc::capture_start_payload(request);
    REQUIRE(payload["stable_id"]==request.stable_id);
    REQUIRE(payload["port"]==5001);
    REQUIRE(payload["capability"]=="image/jpeg,width=640,height=480,framerate=30000/1001");
    REQUIRE_FALSE(payload.contains("recording")); REQUIRE_FALSE(payload.contains("revision"));
}

TEST_CASE("Camera metadata is usable without SSD state and invalid source rates are rejected", "[capture]") {
    const std::string data=R"([{"id":3,"stable_id":"camera-a","srt_port":5001,"active_profile":{"codec":"jpeg","width":640,"height":480,"fps_n":30,"fps_d":1}}])";
    auto reply=xvc::parse_capture_state(data); REQUIRE(reply);
    REQUIRE(reply.state["capture_only"]==true);
    REQUIRE(reply.state["cameras"][0]["profile"]["width"]==640);
    REQUIRE_FALSE(reply.state.contains("storage"));
    auto bad=nlohmann::json::parse(data); bad[0]["active_profile"]["fps_d"]=0;
    REQUIRE_FALSE(xvc::parse_capture_state(bad.dump()));
}

TEST_CASE("A detected camera keeps stable identity before a capture source or recorder exists", "[capture]") {
    auto camera=Camera::parse(R"({"id":3,"device_id":"v4l2:/dev/video3","name":"fixture camera","stable_id":"/dev/v4l/by-path/fixture","srt_port":null,"active_profile":null,"caps":[{"media_type":"image/jpeg","width":640,"height":480,"framerate":"30/1"}]})");
    REQUIRE(camera);
    REQUIRE(camera->stable_id()=="/dev/v4l/by-path/fixture");
    REQUIRE_FALSE(camera->active_profile());
}

TEST_CASE("Active source metadata is independent of recorder state", "[capture]") {
    auto row=nlohmann::json::parse(R"({"id":3,"device_id":"v4l2:/dev/video3","name":"fixture","stable_id":"camera-a","srt_port":9010,"active_profile":{"codec":"h265","width":1280,"height":720,"fps_n":30,"fps_d":1},"caps":[]})");
    auto camera=Camera::parse(row.dump());REQUIRE(camera);
    REQUIRE(camera->port()==9010);REQUIRE(camera->stable_id()=="camera-a");
    REQUIRE(camera->active_profile());REQUIRE(camera->active_profile()->media_type=="video/x-h265");
    row["srt_port"]=65536;REQUIRE_FALSE(Camera::parse(row.dump()));
    row["srt_port"]=9010;row["active_profile"]["width"]=4294967297ULL;
    REQUIRE_FALSE(Camera::parse(row.dump()));
}

TEST_CASE("A server-owned capture port cannot be reallocated to an idle camera", "[capture]") {
    auto active=std::make_unique<Camera>(0,"active","active");
    active->adopt_capture_state("stable-active",9000);
    {
        auto refreshed=std::make_unique<Camera>(0,"active","active");
        refreshed->adopt_capture_state("stable-active",9000);
    }
    std::vector<std::unique_ptr<Camera>> idle;
    for(int id=1;id<=63;++id) {
        auto camera=std::make_unique<Camera>(id,"idle","idle");
        REQUIRE(camera->port()!=9000);idle.push_back(std::move(camera));
    }
    REQUIRE_THROWS_AS(Camera(64,"full","full"),std::runtime_error);
}
