#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace qya::comm::contract {

enum class ProductId {
    Desktop,
    Search,
    Shot,
    Notes,
    Kantu,
    Editor,
};

struct ProductInfo {
    ProductId id = ProductId::Desktop;
    std::string_view code;       // desktop / search / shot / notes / kantu / editor
    std::string_view displayName;
    bool embeddable = false;     // 是否支持内置运行
};

std::string_view productCode(ProductId id);
std::string_view productDisplayName(ProductId id);
bool isEmbeddable(ProductId id);
std::vector<ProductId> allProducts();

// 能力名统一使用 "<product>.<action>" 格式。
struct CapabilityName {
    ProductId product = ProductId::Desktop;
    std::string action;

    std::string str() const;
};

bool parseCapability(std::string_view text, CapabilityName& out);

} // namespace qya::comm::contract