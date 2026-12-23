#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "contract/product.h"

namespace qya::comm::router {

enum class DispatchStatus {
    Ok,
    NotFound,
    InvalidRequest,
    HandlerFailed,
};

struct CallResult {
    DispatchStatus status = DispatchStatus::NotFound;
    std::vector<std::uint8_t> payload;
};

using Handler = std::function<bool(const std::vector<std::uint8_t>& request, std::vector<std::uint8_t>& response)>;

struct EndpointInfo {
    contract::ProductId product = contract::ProductId::Desktop;
    bool embedded = false;
    std::vector<std::string> capabilities;
};

// 能力注册与调用路由。所有能力都经由能力名寻址；离线时返回 NotFound。
class Router {
public:
    void registerEndpoint(contract::ProductId product, bool embedded, std::vector<std::string> capabilities);
    void registerHandler(const std::string& capability, Handler handler);
    bool hasEndpoint(contract::ProductId product) const;
    bool hasCapability(std::string_view capability) const;
    std::vector<EndpointInfo> endpoints() const;

    CallResult dispatch(std::string_view capability, const std::vector<std::uint8_t>& request);

private:
    std::vector<EndpointInfo> endpoints_;
    std::vector<std::pair<std::string, Handler>> handlers_;
};

} // namespace qya::comm::router