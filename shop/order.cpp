#include "order.h"

#include <cmath>
#include <stdexcept>

Order::Order(int id, int client_id, int product_id, int quantity)
    : id_(id), client_id_(client_id), product_id_(product_id), quantity_(quantity) {
    if (id <= 0 || client_id <= 0 || product_id <= 0 || quantity <= 0) {
        throw std::invalid_argument("ID и количество должны быть положительными");
    }
}

int Order::id() const { return id_; }
int Order::client_id() const { return client_id_; }
int Order::product_id() const { return product_id_; }
int Order::quantity() const { return quantity_; }

const char* RegularOrder::type() const { return "Обычный"; }
double RegularOrder::discount() const { return 0.0; }

double RegularOrder::total(double price) const {
    return price * quantity();
}

DiscountOrder::DiscountOrder(int id, int client_id, int product_id, int quantity, double percent)
    : Order(id, client_id, product_id, quantity), percent_(percent) {
    if (!std::isfinite(percent) || percent <= 0.0 || percent > 100.0) {
        throw std::invalid_argument("Скидка должна быть больше 0 и не больше 100 процентов");
    }
}

const char* DiscountOrder::type() const { return "Со скидкой"; }
double DiscountOrder::discount() const { return percent_; }

double DiscountOrder::total(double price) const {
    return price * (1.0 - percent_ / 100.0) * quantity();
}
