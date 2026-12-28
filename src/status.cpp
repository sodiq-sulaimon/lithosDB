#include "lithosdb/status.hpp"

namespace lithosdb {
    
std::string Status::ToString() const {
    const char* prefix = "Unknown";
    switch (code_) {
        case StatusCode::kOk:
            return "OK";
        case StatusCode::kNotFound:
            prefix = "NotFound";
            break;
        case StatusCode::kCorruption:
            prefix = "Corruption";
            break;
        case StatusCode::kIoError:
            prefix = "IoError";
            break;
        case StatusCode::kInvalidArgument:
            prefix = "InvalidArgument";
            break;
        case StatusCode::kClosed:
            prefix = "Closed";
            break;
    }

    if (message_.empty()) {
        return prefix;
    }
    return std::string(prefix) + ": " + message_;
}
}  // namespace lithosdb