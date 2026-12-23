#include "menu.h"

#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>

std::string read_text(std::istream& in, std::ostream& out, const char* prompt) {
    out << prompt;
    std::string line;
    if (!std::getline(in, line)) {
        throw std::runtime_error("Ввод завершён");
    }
    return line;
}

namespace {

template <class T>
T read_number(std::istream& in, std::ostream& out, const char* prompt) {
    std::istringstream input(read_text(in, out, prompt));
    T value{};
    char extra;
    if (!(input >> value) || (input >> extra)) {
        throw std::invalid_argument("Введите число");
    }
    return value;
}

}

int read_int(std::istream& in, std::ostream& out, const char* prompt) {
    return read_number<int>(in, out, prompt);
}

double read_double(std::istream& in, std::ostream& out, const char* prompt) {
    return read_number<double>(in, out, prompt);
}

namespace {

void print_result(std::ostream& out, bool success) {
    out << (success ? "Готово\n" : "Операция невозможна: проверьте данные и ID\n");
}

void print_product(std::ostream& out, const Product& product) {
    out << product.id << ": " << product.name << ", " << product.category
        << ", цена " << product.price << '\n';
}

void print_client(std::ostream& out, const Client& client) {
    out << client.id << ": " << client.name << '\n';
}

void print_order(std::ostream& out, const ShopQueries& queries, const Order& order) {
    const Product* product = queries.find_product(order.product_id());
    const Client* client = queries.find_client(order.client_id());
    out << order.id() << ": " << order.type() << ", клиент " << client->name
        << ", товар " << product->name << ", количество " << order.quantity()
        << ", скидка " << order.discount() << "%\n"
        << "  Сумма: " << std::fixed << std::setprecision(2) << queries.total(order)
        << std::defaultfloat << std::setprecision(6) << '\n';
}

void print_orders(std::ostream& out, const ShopQueries& queries, const std::vector<const Order*>& orders) {
    if (orders.empty()) {
        out << "Нет заказов\n";
    }
    for (const Order* order : orders) {
        print_order(out, queries, *order);
    }
}

int table_menu(const char* table, std::istream& in, std::ostream& out) {
    out << '\n' << table << '\n'
        << "1. Добавить\n2. Найти по ID\n3. Изменить\n4. Удалить\n5. Вывести все\n0. Назад\n";
    return read_int(in, out, "Ваш выбор: ");
}

Product read_product(std::istream& in, std::ostream& out) {
    return {
        read_int(in, out, "ID товара: "),
        read_text(in, out, "Название: "),
        read_text(in, out, "Категория: "),
        read_double(in, out, "Цена: ")
    };
}

Client read_client(std::istream& in, std::ostream& out) {
    return {
        read_int(in, out, "ID клиента: "),
        read_text(in, out, "Имя: ")
    };
}

template <class Option>
const Option& choose_option(const std::vector<Option>& options, std::istream& in, std::ostream& out) {
    for (std::size_t i = 0; i < options.size(); ++i) {
        out << i + 1 << ". " << options[i].name << '\n';
    }
    const int choice = read_int(in, out, "Ваш выбор: ");
    if (choice < 1 || static_cast<std::size_t>(choice) > options.size()) {
        throw std::invalid_argument("Такого пункта нет");
    }
    return options[static_cast<std::size_t>(choice - 1)];
}

std::unique_ptr<Order> read_order(const std::vector<OrderOption>& types, std::istream& in, std::ostream& out) {
    OrderInput input{
        read_int(in, out, "ID заказа: "),
        read_int(in, out, "ID клиента: "),
        read_int(in, out, "ID товара: "),
        read_int(in, out, "Количество: ")
    };
    out << "Вид заказа:\n";
    return choose_option(types, in, out).create(input, in, out);
}

std::unique_ptr<Criterion> read_criterion(const std::vector<CriterionOption>& criteria,
                                          std::istream& in, std::ostream& out) {
    out << "Критерий:\n";
    return choose_option(criteria, in, out).create(in, out);
}

void product_menu(ShopCommands& commands, const ShopQueries& queries, std::istream& in, std::ostream& out) {
    while (in) {
        switch (table_menu("Товары", in, out)) {
            case 0: return;
            case 1: print_result(out, commands.add_product(read_product(in, out))); break;
            case 2: {
                const Product* product = queries.find_product(read_int(in, out, "ID товара: "));
                if (product) print_product(out, *product);
                else out << "Товар не найден\n";
                break;
            }
            case 3: print_result(out, commands.update_product(read_product(in, out))); break;
            case 4: print_result(out, commands.remove_product(read_int(in, out, "ID товара: "))); break;
            case 5:
                for (const Product* product : queries.products()) {
                    print_product(out, *product);
                }
                break;
            default: out << "Такого пункта нет\n";
        }
    }
}

void client_menu(ShopCommands& commands, const ShopQueries& queries, std::istream& in, std::ostream& out) {
    while (in) {
        switch (table_menu("Клиенты", in, out)) {
            case 0: return;
            case 1: print_result(out, commands.add_client(read_client(in, out))); break;
            case 2: {
                const Client* client = queries.find_client(read_int(in, out, "ID клиента: "));
                if (client) print_client(out, *client);
                else out << "Клиент не найден\n";
                break;
            }
            case 3: print_result(out, commands.update_client(read_client(in, out))); break;
            case 4: print_result(out, commands.remove_client(read_int(in, out, "ID клиента: "))); break;
            case 5:
                for (const Client* client : queries.clients()) {
                    print_client(out, *client);
                }
                break;
            default: out << "Такого пункта нет\n";
        }
    }
}

void order_menu(ShopCommands& commands, const ShopQueries& queries, const std::vector<OrderOption>& types,
                std::istream& in, std::ostream& out) {
    while (in) {
        switch (table_menu("Заказы", in, out)) {
            case 0: return;
            case 1: print_result(out, commands.add_order(read_order(types, in, out))); break;
            case 2: {
                const Order* order = queries.find_order(read_int(in, out, "ID заказа: "));
                if (order) print_order(out, queries, *order);
                else out << "Заказ не найден\n";
                break;
            }
            case 3: print_result(out, commands.update_order(read_order(types, in, out))); break;
            case 4: print_result(out, commands.remove_order(read_int(in, out, "ID заказа: "))); break;
            case 5: print_orders(out, queries, queries.orders()); break;
            default: out << "Такого пункта нет\n";
        }
    }
}

}

void run_menu(ShopCommands& commands, const ShopQueries& queries,
              const std::vector<OrderOption>& order_types,
              const std::vector<CriterionOption>& criteria,
              std::istream& in, std::ostream& out) {
    while (in) {
        out << "\nМагазин Уценка\n"
            << "1. Товары\n2. Клиенты\n3. Заказы\n4. Поиск заказов\n5. Подсчёт заказов по критерию\n"
            << "6. Общая сумма заказов\n7. Топ-N заказов\n8. Удаление заказов по критерию\n0. Выход\n";
        try {
            switch (read_int(in, out, "Ваш выбор: ")) {
                case 0: return;
                case 1: product_menu(commands, queries, in, out); break;
                case 2: client_menu(commands, queries, in, out); break;
                case 3: order_menu(commands, queries, order_types, in, out); break;
                case 4: {
                    const auto criterion = read_criterion(criteria, in, out);
                    print_orders(out, queries, queries.select(*criterion));
                    break;
                }
                case 5: {
                    const auto criterion = read_criterion(criteria, in, out);
                    out << "Количество: " << queries.count(*criterion) << '\n';
                    break;
                }
                case 6: out << "Общая сумма: " << queries.sum() << '\n'; break;
                case 7: {
                    const int n = read_int(in, out, "N: ");
                    if (n < 0) throw std::invalid_argument("N не может быть отрицательным");
                    print_orders(out, queries, queries.top(static_cast<std::size_t>(n)));
                    break;
                }
                case 8: {
                    const auto criterion = read_criterion(criteria, in, out);
                    out << "Удалено: " << commands.remove_orders(*criterion) << '\n';
                    break;
                }
                default: out << "Такого пункта нет\n";
            }
        } catch (const std::exception& error) {
            if (!in) return;
            out << "Ошибка: " << error.what() << '\n';
        }
    }
}
