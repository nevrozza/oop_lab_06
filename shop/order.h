#pragma once

#include <string>

struct Product {
    int id;
    std::string name;
    std::string category;
    double price;
};

struct Client {
    int id;
    std::string name;
};

class Order {
public:
    Order(int id, int client_id, int product_id, int quantity);
    virtual ~Order() = default;

    int id() const;
    int client_id() const;
    int product_id() const;
    int quantity() const;

    virtual const char* type() const = 0;
    virtual double discount() const = 0;
    virtual double total(double price) const = 0;

private:
    int id_;
    int client_id_;
    int product_id_;
    int quantity_;
};

class RegularOrder : public Order {
public:
    using Order::Order;

    const char* type() const override;
    double discount() const override;
    double total(double price) const override;
};

class DiscountOrder : public Order {
public:
    DiscountOrder(int id, int client_id, int product_id, int quantity, double percent);

    const char* type() const override;
    double discount() const override;
    double total(double price) const override;

private:
    double percent_;
};
