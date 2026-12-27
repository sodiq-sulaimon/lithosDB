#pragma once
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace lithosdb {
    enum class StatusCode {
        kOk = 0,
        kNotFound,
        kIoError,
        kInvalidArgument,
        kClosed,
    };

    class Status {
    public:
    Status() = default;

    static Status Ok() {
        return Status();
    }
    static Status NotFound(std::string msg = "") {
        return Status(StatusCode::kNotFound, std::move(msg));
    }
    static Status IOError(std::string msg = "") {
        return Status(StatusCode::kIoError, std::move(msg));
    }
    static Status InvalidArgument(std::string msg = "") {
        return Status(StatusCode::kInvalidArgument, std::move(msg));
    }
    static Status kClosed(std::string msg = "") {
        return Status (StatusCode::kClosed, std::move(msg));
    }
private:
    Status(StatusCode code, std::string msg) 
        : code_(code), message_(std::move(msg)) {}

    StatusCode code_ = StatusCode::kOk;
    std::string message_;

    };
}