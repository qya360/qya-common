#include "contract/product.h"

namespace qya::comm::contract {

namespace {
constexpr ProductInfo kProducts[] = {
    {ProductId::Desktop, "desktop", "青芽桌面助手", false},
    {ProductId::Search, "search", "青芽文件搜索", true},
    {ProductId::Shot, "shot", "青芽截图", true},
    {ProductId::Notes, "notes", "青芽便签待办", true},
    {ProductId::Kantu, "kantu", "青芽看图", false},
    {ProductId::Editor, "editor", "青芽图片编辑", false},
};

const ProductInfo& infoOf(ProductId id)
{
    for (const ProductInfo& info : kProducts) {
        if (info.id == id) {
            return info;
        }
    }
    return kProducts[0];
}
} // namespace

std::string_view productCode(ProductId id) { return infoOf(id).code; }
std::string_view productDisplayName(ProductId id) { return infoOf(id).displayName; }
bool isEmbeddable(ProductId id) { return infoOf(id).embeddable; }

std::vector<ProductId> allProducts()
{
    std::vector<ProductId> out;
    for (const ProductInfo& info : kProducts) {
        out.push_back(info.id);
    }
    return out;
}

std::string CapabilityName::str() const
{
    std::string out(productCode(product));
    out.push_back('.');
    out += action;
    return out;
}

bool parseCapability(std::string_view text, CapabilityName& out)
{
    const std::size_t dot = text.find('.');
    if (dot == std::string_view::npos || dot == 0 || dot + 1 >= text.size()) {
        return false;
    }
    const std::string_view code = text.substr(0, dot);
    for (ProductId id : allProducts()) {
        if (productCode(id) == code) {
            out.product = id;
            out.action = std::string(text.substr(dot + 1));
            return true;
        }
    }
    return false;
}

} // namespace qya::comm::contract