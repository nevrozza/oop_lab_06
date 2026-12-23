#pragma once

#include "shop.h"
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

struct OrderInput {
    int id;
    int client_id;
    int product_id;
    int quantity;
};

struct OrderOption {
    std::string name;
    std::function<std::unique_ptr<Order>(const OrderInput&, std::istream&, std::ostream&)> create;
};

struct CriterionOption {
    std::string name;
    std::function<std::unique_ptr<Criterion>(std::istream&, std::ostream&)> create;
};

int read_int(std::istream& in, std::ostream& out, const char* prompt);
double read_double(std::istream& in, std::ostream& out, const char* prompt);
std::string read_text(std::istream& in, std::ostream& out, const char* prompt);

void run_menu(ShopCommands& commands, const ShopQueries& queries,
              const std::vector<OrderOption>& order_types,
              const std::vector<CriterionOption>& criteria,
              std::istream& in, std::ostream& out);
