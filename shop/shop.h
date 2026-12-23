#pragma once

#include "criterion.h"
#include <cstddef>
#include <map>
#include <memory>
#include <vector>

class Shop {
    friend class ShopCommands;
    friend class ShopQueries;

private:
    std::map<int, Product> products_;
    std::map<int, Client> clients_;
    std::map<int, std::unique_ptr<Order>> orders_;
};

class ShopCommands {
public:
    explicit ShopCommands(Shop& shop);

    bool add_product(Product product);
    bool update_product(Product product);
    bool remove_product(int id);

    bool add_client(Client client);
    bool update_client(Client client);
    bool remove_client(int id);

    bool add_order(std::unique_ptr<Order> order);
    bool update_order(std::unique_ptr<Order> order);
    bool remove_order(int id);
    std::size_t remove_orders(const Criterion& criterion);

private:
    bool valid_order(const Order& order) const;
    Shop& shop_;
};

class ShopQueries {
public:
    explicit ShopQueries(const Shop& shop);

    const Product* find_product(int id) const;
    const Client* find_client(int id) const;
    const Order* find_order(int id) const;

    std::vector<const Product*> products() const;
    std::vector<const Client*> clients() const;
    std::vector<const Order*> orders() const;
    std::vector<const Order*> select(const Criterion& criterion) const;
    std::size_t count(const Criterion& criterion) const;
    double total(const Order& order) const;
    double sum() const;
    std::vector<const Order*> top(std::size_t n) const;

private:
    const Shop& shop_;
};
