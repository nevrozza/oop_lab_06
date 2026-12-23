#include "shop/menu.h"
#include <iostream>

using namespace std;

int main() {
    Shop shop;
    ShopCommands commands(shop);
    ShopQueries queries(shop);

    const vector<OrderOption> order_types{
        {"Обычный", [](const OrderInput& data, istream&, ostream&) {
            return make_unique<RegularOrder>(data.id, data.client_id, data.product_id, data.quantity);
        }},
        {"Со скидкой", [](const OrderInput& data, istream& in, ostream& out) {
            return make_unique<DiscountOrder>(data.id, data.client_id, data.product_id, data.quantity,
                                              read_double(in, out, "Скидка (%): "));
        }}
    };
    const vector<CriterionOption> criteria{
        {"По скидке", [](istream& in, ostream& out) {
            return make_unique<DiscountCriterion>(read_double(in, out, "Минимальная скидка (%): "));
        }},
        {"По категории", [](istream& in, ostream& out) {
            return make_unique<CategoryCriterion>(read_text(in, out, "Категория: "));
        }}
    };

    run_menu(commands, queries, order_types, criteria, cin, cout);
    return 0;
}
