#pragma once
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace lithosdb {
    enum class StatusCode {
        kOk = 0,
        kNotFound,
        kCorruption,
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
    static Status Corruption(std::string msg = "") {
        return Status(StatusCode::kCorruption, std::move(msg));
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

    bool ok() const {return code_ == StatusCode::kOk; }
    bool is_not_found() const {return code_ == StatusCode::kNotFound; }
    bool is_corruption() const { return code_ == StatusCode::kCorruption; }
    bool is_io_error() const { return code_ == StatusCode::kIoError; }
    bool is_invalid_argument() const { return code_ == StatusCode::kInvalidArgument; }
    bool is_closed() const { return code_ == StatusCode::kClosed; }

    StatusCode code() const {return code_;}
    std::string_view message() const { return message_; }

    std::string ToString() const;

private:
    Status(StatusCode code, std::string msg) 
        : code_(code), message_(std::move(msg)) {}

    StatusCode code_ = StatusCode::kOk;
    std::string message_;
    };
template <typename T>
class Result {
public:
    // Implicitly construct from a value (happy path) or an error Status.
    Result(T value) : state_(std::move(value)) {}
    Result(Status status) : state_(std::move(status)) {}

    bool ok() const { return std::holds_alternative<T>(state_); }

    const T& value() const {return std::get<T>(state_); }
    T& value() { return std::get<T>(state_); }

    const Status& status() const { return std::get<Status>(state_); }
private:
    std::variant<T, Status> state_;
};
} // namespace lithosdb