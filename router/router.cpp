#include "router/router.h"

#include <algorithm>

namespace qya::comm::router {

void Router::registerEndpoint(contract::ProductId product, bool embedded, std::vector<std::string> capabilities)
{
    for (EndpointInfo& endpoint : endpoints_) {
        if (endpoint.product == product) {
            endpoint.embedded = embedded;
            endpoint.capabilities = std::move(capabilities);
            return;
        }
    }
    EndpointInfo info;
    info.product = product;
    info.embedded = embedded;
    info.capabilities = std::move(capabilities);
    endpoints_.push_back(std::move(info));
}

void Router::registerHandler(const std::string& capability, Handler handler)
{
    for (auto& entry : handlers_) {
        if (entry.first == capability) {
            entry.second = std::move(handler);
            return;
        }
    }
    handlers_.emplace_back(capability, std::move(handler));
}

bool Router::hasEndpoint(contract::ProductId product) const
{
    return std::any_of(endpoints_.begin(), endpoints_.end(),
                       [product](const EndpointInfo& endpoint) { return endpoint.product == product; });
}

bool Router::hasCapability(std::string_view capability) const
{
    for (const EndpointInfo& endpoint : endpoints_) {
        for (const std::string& item : endpoint.capabilities) {
            if (item == capability) {
                return true;
            }
        }
    }
    return false;
}

std::vector<EndpointInfo> Router::endpoints() const { return endpoints_; }

CallResult Router::dispatch(std::string_view capability, const std::vector<std::uint8_t>& request)
{
    CallResult result;
    if (!hasCapability(capability)) {
        result.status = DispatchStatus::NotFound;
        return result;
    }
    Handler handler;
    for (const auto& entry : handlers_) {
        if (entry.first == capability) {
            handler = entry.second;
            break;
        }
    }
    if (!handler) {
        result.status = DispatchStatus::HandlerFailed;
        return result;
    }
    result.status = handler(request, result.payload) ? DispatchStatus::Ok : DispatchStatus::HandlerFailed;
    return result;
}

} // namespace qya::comm::router