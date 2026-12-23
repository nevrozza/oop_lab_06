#pragma once

#include "order.h"
#include <cmath>
#include <stdexcept>
#include <utility>

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Order& order, const Product& product) const = 0;
};

class DiscountCriterion : public Criterion {
public:
    explicit DiscountCriterion(double min_discount) : min_discount_(min_discount) {
        if (!std::isfinite(min_discount) || min_discount < 0 || min_discount > 100) {
            throw std::invalid_argument("Недопустимый процент скидки");
        }
    }

    bool matches(const Order& order, const Product&) const override {
        return order.discount() >= min_discount_;
    }

private:
    double min_discount_;
};

class CategoryCriterion : public Criterion {
public:
    explicit CategoryCriterion(std::string category) : category_(std::move(category)) {}

    bool matches(const Order&, const Product& product) const override {
        return product.category == category_;
    }

private:
    std::string category_;
};
