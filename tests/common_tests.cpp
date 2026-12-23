#include <windows.h>

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "contract/product.h"
#include "ipc/framed_io.h"
#include "router/router.h"

#define CHECK(expr)                                                                      \
    do {                                                                                 \
        if (!(expr)) {                                                                   \
            std::cerr << "check failed: " #expr << " at line " << __LINE__ << "\n";     \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

int main()
{
    namespace contract = qya::comm::contract;
    namespace ipc = qya::comm::ipc;
    namespace router = qya::comm::router;

    CHECK(contract::productCode(contract::ProductId::Kantu) == "kantu");
    CHECK(contract::isEmbeddable(contract::ProductId::Search));
    CHECK(!contract::isEmbeddable(contract::ProductId::Kantu));
    CHECK(contract::allProducts().size() == 6);

    contract::CapabilityName parsed;
    CHECK(contract::parseCapability("shot.capture", parsed));
    CHECK(parsed.product == contract::ProductId::Shot);
    CHECK(parsed.action == "capture");
    CHECK(parsed.str() == "shot.capture");
    CHECK(!contract::parseCapability("unknown.x", parsed));

    // framed_io round trip
    HANDLE readEnd = nullptr;
    HANDLE writeEnd = nullptr;
    CHECK(CreatePipe(&readEnd, &writeEnd, nullptr, 0) != FALSE);
    const std::vector<std::uint8_t> payload = {1, 2, 3, 4, 5};
    CHECK(ipc::writeFrame(writeEnd, 7u, payload));
    std::uint32_t type = 0;
    std::vector<std::uint8_t> received;
    CHECK(ipc::readFrame(readEnd, type, received));
    CHECK(type == 7u);
    CHECK(received == payload);
    CloseHandle(readEnd);
    CloseHandle(writeEnd);

    // router
    router::Router r;
    r.registerEndpoint(contract::ProductId::Shot, false, {"shot.capture"});
    r.registerEndpoint(contract::ProductId::Editor, false, {"editor.open"});
    r.registerHandler("shot.capture", [](const std::vector<std::uint8_t>&, std::vector<std::uint8_t>& out) {
        out = {9};
        return true;
    });
    CHECK(r.hasEndpoint(contract::ProductId::Shot));
    CHECK(r.hasCapability("editor.open"));
    CHECK(!r.hasCapability("kantu.open"));
    const auto ok = r.dispatch("shot.capture", {});
    CHECK(ok.status == router::DispatchStatus::Ok && ok.payload.size() == 1 && ok.payload[0] == 9);
    CHECK(r.dispatch("editor.open", {}).status == router::DispatchStatus::HandlerFailed);
    CHECK(r.dispatch("kantu.open", {}).status == router::DispatchStatus::NotFound);

    std::cout << "common_tests: all passed\n";
    return 0;
}