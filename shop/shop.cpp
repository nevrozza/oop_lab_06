#include "shop.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>
#include <utility>

namespace {

bool valid_product(const Product& product) {
    return product.id > 0 && !product.name.empty() && !product.category.empty()
        && std::isfinite(product.price) && product.price >= 0;
}

bool valid_client(const Client& client) {
    return client.id > 0 && !client.name.empty();
}

}

ShopCommands::ShopCommands(Shop& shop) : shop_(shop) {}

bool ShopCommands::add_product(Product product) {
    return valid_product(product) && shop_.products_.emplace(product.id, std::move(product)).second;
}

bool ShopCommands::update_product(Product product) {
    if (!valid_product(product) || !shop_.products_.contains(product.id)) {
        return false;
    }
    for (const auto& entry : shop_.orders_) {
        const Order& order = *entry.second;
        if (order.product_id() == product.id && !std::isfinite(order.total(product.price))) {
            return false;
        }
    }
    shop_.products_.at(product.id) = std::move(product);
    return true;
}

bool ShopCommands::remove_product(int id) {
    if (std::any_of(shop_.orders_.begin(), shop_.orders_.end(), [id](const auto& entry) {
        return entry.second->product_id() == id;
    })) {
        return false;
    }
    return shop_.products_.erase(id) != 0;
}

bool ShopCommands::add_client(Client client) {
    return valid_client(client) && shop_.clients_.emplace(client.id, std::move(client)).second;
}

bool ShopCommands::update_client(Client client) {
    if (!valid_client(client) || !shop_.clients_.contains(client.id)) {
        return false;
    }
    shop_.clients_.at(client.id) = std::move(client);
    return true;
}

bool ShopCommands::remove_client(int id) {
    if (std::any_of(shop_.orders_.begin(), shop_.orders_.end(), [id](const auto& entry) {
        return entry.second->client_id() == id;
    })) {
        return false;
    }
    return shop_.clients_.erase(id) != 0;
}

bool ShopCommands::valid_order(const Order& order) const {
    const auto product = shop_.products_.find(order.product_id());
    return product != shop_.products_.end() && shop_.clients_.contains(order.client_id())
        && std::isfinite(order.total(product->second.price)) && order.total(product->second.price) >= 0;
}

bool ShopCommands::add_order(std::unique_ptr<Order> order) {
    if (!order || !valid_order(*order)) {
        return false;
    }
    const int id = order->id();
    return shop_.orders_.emplace(id, std::move(order)).second;
}

bool ShopCommands::update_order(std::unique_ptr<Order> order) {
    if (!order || !valid_order(*order) || !shop_.orders_.contains(order->id())) {
        return false;
    }
    const int id = order->id();
    shop_.orders_.at(id) = std::move(order);
    return true;
}

bool ShopCommands::remove_order(int id) {
    return shop_.orders_.erase(id) != 0;
}

std::size_t ShopCommands::remove_orders(const Criterion& criterion) {
    return std::erase_if(shop_.orders_, [&](const auto& entry) {
        const Order& order = *entry.second;
        return criterion.matches(order, shop_.products_.at(order.product_id()));
    });
}

ShopQueries::ShopQueries(const Shop& shop) : shop_(shop) {}

const Product* ShopQueries::find_product(int id) const {
    const auto it = shop_.products_.find(id);
    return it == shop_.products_.end() ? nullptr : &it->second;
}

const Client* ShopQueries::find_client(int id) const {
    const auto it = shop_.clients_.find(id);
    return it == shop_.clients_.end() ? nullptr : &it->second;
}

const Order* ShopQueries::find_order(int id) const {
    const auto it = shop_.orders_.find(id);
    return it == shop_.orders_.end() ? nullptr : it->second.get();
}

std::vector<const Product*> ShopQueries::products() const {
    std::vector<const Product*> result;
    std::transform(shop_.products_.begin(), shop_.products_.end(), std::back_inserter(result),
                   [](const auto& entry) { return &entry.second; });
    return result;
}

std::vector<const Client*> ShopQueries::clients() const {
    std::vector<const Client*> result;
    std::transform(shop_.clients_.begin(), shop_.clients_.end(), std::back_inserter(result),
                   [](const auto& entry) { return &entry.second; });
    return result;
}

std::vector<const Order*> ShopQueries::orders() const {
    std::vector<const Order*> result;
    std::transform(shop_.orders_.begin(), shop_.orders_.end(), std::back_inserter(result),
                   [](const auto& entry) { return entry.second.get(); });
    return result;
}

std::vector<const Order*> ShopQueries::select(const Criterion& criterion) const {
    const auto all = orders();
    std::vector<const Order*> result;
    std::copy_if(all.begin(), all.end(), std::back_inserter(result), [&](const Order* order) {
        return criterion.matches(*order, shop_.products_.at(order->product_id()));
    });
    return result;
}

std::size_t ShopQueries::count(const Criterion& criterion) const {
    return std::count_if(shop_.orders_.begin(), shop_.orders_.end(), [&](const auto& entry) {
        const Order& order = *entry.second;
        return criterion.matches(order, shop_.products_.at(order.product_id()));
    });
}

double ShopQueries::total(const Order& order) const {
    return order.total(shop_.products_.at(order.product_id()).price);
}

double ShopQueries::sum() const {
    return std::accumulate(shop_.orders_.begin(), shop_.orders_.end(), 0.0,
                           [this](double sum, const auto& entry) { return sum + total(*entry.second); });
}

std::vector<const Order*> ShopQueries::top(std::size_t n) const {
    auto result = orders();
    std::sort(result.begin(), result.end(), [this](const Order* a, const Order* b) {
        const double left = total(*a);
        const double right = total(*b);
        return left == right ? a->id() < b->id() : left > right;
    });
    if (n < result.size()) {
        result.resize(n);
    }
    return result;
}
