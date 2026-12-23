#include "shop/menu.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <string>

TEST(OrderTest, RegularTotal) {
    RegularOrder order(1, 1, 1, 3);
    EXPECT_DOUBLE_EQ(order.total(100), 300);
    EXPECT_DOUBLE_EQ(order.discount(), 0);
}

TEST(OrderTest, DiscountTotal) {
    DiscountOrder order(1, 1, 1, 3, 25);
    EXPECT_DOUBLE_EQ(order.total(100), 225);
    EXPECT_DOUBLE_EQ(order.discount(), 25);
    DiscountOrder free_order(2, 1, 1, 2, 100);
    EXPECT_DOUBLE_EQ(free_order.total(100), 0);
}

TEST(OrderTest, InvalidFields) {
    EXPECT_THROW(RegularOrder(0, 1, 1, 1), std::invalid_argument);
    EXPECT_THROW(RegularOrder(1, 1, 1, 0), std::invalid_argument);
    EXPECT_THROW(DiscountOrder(1, 1, 1, 1, -1), std::invalid_argument);
    EXPECT_THROW(DiscountOrder(1, 1, 1, 1, 101), std::invalid_argument);
    EXPECT_THROW(DiscountOrder(1, 1, 1, 1, std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
}

TEST(ShopTest, ProductCrud) {
    Shop shop;
    ShopCommands commands(shop);
    ShopQueries queries(shop);
    EXPECT_EQ(queries.find_product(1), nullptr);
    ASSERT_TRUE(commands.add_product({1, "Book", "books", 100}));
    EXPECT_FALSE(commands.add_product({1, "Pen", "office", 10}));
    EXPECT_FALSE(commands.add_product({2, "Pen", "office", -10}));
    ASSERT_TRUE(commands.update_product({1, "New Book", "books", 120}));
    EXPECT_EQ(queries.find_product(1)->name, "New Book");
    EXPECT_DOUBLE_EQ(queries.find_product(1)->price, 120);
    EXPECT_FALSE(commands.update_product({2, "Missing", "books", 100}));
    EXPECT_TRUE(commands.remove_product(1));
    EXPECT_FALSE(commands.remove_product(1));
    EXPECT_TRUE(queries.products().empty());
}

TEST(ShopTest, ClientCrud) {
    Shop shop;
    ShopCommands commands(shop);
    ShopQueries queries(shop);
    EXPECT_FALSE(commands.add_client({0, "Anya"}));
    ASSERT_TRUE(commands.add_client({1, "Anya"}));
    EXPECT_FALSE(commands.add_client({1, "Masha"}));
    EXPECT_TRUE(commands.update_client({1, "Masha"}));
    ASSERT_NE(queries.find_client(1), nullptr);
    EXPECT_EQ(queries.find_client(1)->name, "Masha");
    EXPECT_FALSE(commands.update_client({2, "Absent"}));
    EXPECT_TRUE(commands.remove_client(1));
    EXPECT_FALSE(commands.remove_client(1));
    EXPECT_TRUE(queries.clients().empty());
}

class OrderTableTest : public testing::Test {
protected:
    Shop shop;
    ShopCommands commands{shop};
    ShopQueries queries{shop};

    void SetUp() override {
        ASSERT_TRUE(commands.add_product({1, "Book", "books", 100}));
        ASSERT_TRUE(commands.add_product({2, "Pen", "office", 50}));
        ASSERT_TRUE(commands.add_client({1, "Masha"}));
        ASSERT_TRUE(commands.add_client({2, "Anya"}));
        ASSERT_TRUE(commands.add_order(std::make_unique<RegularOrder>(1, 1, 1, 2)));
        ASSERT_TRUE(commands.add_order(std::make_unique<DiscountOrder>(2, 2, 1, 3, 10)));
        ASSERT_TRUE(commands.add_order(std::make_unique<DiscountOrder>(3, 2, 2, 4, 25)));
    }
};

TEST_F(OrderTableTest, OrderCrud) {
    ASSERT_NE(queries.find_order(1), nullptr);
    EXPECT_DOUBLE_EQ(queries.total(*queries.find_order(1)), 200);
    EXPECT_FALSE(commands.add_order(std::make_unique<RegularOrder>(1, 1, 1, 1)));
    ASSERT_TRUE(commands.update_order(std::make_unique<DiscountOrder>(1, 2, 2, 2, 10)));
    EXPECT_DOUBLE_EQ(queries.total(*queries.find_order(1)), 90);
    EXPECT_EQ(queries.find_order(1)->client_id(), 2);
    EXPECT_FALSE(commands.update_order(std::make_unique<RegularOrder>(4, 1, 1, 1)));
    EXPECT_TRUE(commands.remove_order(1));
    EXPECT_FALSE(commands.remove_order(1));
    EXPECT_EQ(queries.find_order(1), nullptr);
}

TEST_F(OrderTableTest, MissingReferences) {
    EXPECT_FALSE(commands.add_order(nullptr));
    EXPECT_FALSE(commands.add_order(std::make_unique<RegularOrder>(4, 9, 1, 1)));
    EXPECT_FALSE(commands.add_order(std::make_unique<RegularOrder>(4, 1, 9, 1)));
    EXPECT_FALSE(commands.update_order(std::make_unique<RegularOrder>(1, 1, 9, 1)));
    EXPECT_EQ(queries.orders().size(), 3u);
    EXPECT_DOUBLE_EQ(queries.total(*queries.find_order(1)), 200);
}

TEST_F(OrderTableTest, ReferencedRowsCannotBeRemoved) {
    EXPECT_FALSE(commands.remove_client(2));
    EXPECT_FALSE(commands.remove_product(2));
    ASSERT_TRUE(commands.remove_order(3));
    EXPECT_TRUE(commands.remove_product(2));
    EXPECT_FALSE(commands.remove_client(2));
    ASSERT_TRUE(commands.remove_order(2));
    EXPECT_TRUE(commands.remove_client(2));
}

TEST_F(OrderTableTest, DiscountCriterion) {
    const auto selected = queries.select(DiscountCriterion(10));
    ASSERT_EQ(selected.size(), 2u);
    EXPECT_EQ(selected[0]->id(), 2);
    EXPECT_EQ(selected[1]->id(), 3);
    EXPECT_EQ(queries.select(DiscountCriterion(25)).size(), 1u);
}

TEST_F(OrderTableTest, CategoryCriterion) {
    const auto selected = queries.select(CategoryCriterion("books"));
    ASSERT_EQ(selected.size(), 2u);
    EXPECT_EQ(selected[0]->id(), 1);
    EXPECT_EQ(selected[1]->id(), 2);
    EXPECT_TRUE(queries.select(CategoryCriterion("food")).empty());
}

TEST_F(OrderTableTest, CountMatching) {
    EXPECT_EQ(queries.count(DiscountCriterion(20)), 1u);
    EXPECT_EQ(queries.count(CategoryCriterion("books")), 2u);
    EXPECT_EQ(queries.count(CategoryCriterion("food")), 0u);
}

TEST_F(OrderTableTest, Sum) {
    EXPECT_DOUBLE_EQ(queries.sum(), 620);
    ASSERT_TRUE(commands.remove_order(1));
    EXPECT_DOUBLE_EQ(queries.sum(), 420);
}

TEST_F(OrderTableTest, PriceUpdate) {
    ASSERT_TRUE(commands.update_product({1, "Book", "books", 200}));
    EXPECT_DOUBLE_EQ(queries.total(*queries.find_order(1)), 400);
    EXPECT_DOUBLE_EQ(queries.sum(), 1090);
}

TEST_F(OrderTableTest, TopN) {
    const auto result = queries.top(2);
    ASSERT_EQ(result.size(), 2u);
    EXPECT_EQ(result[0]->id(), 2);
    EXPECT_EQ(result[1]->id(), 1);
    EXPECT_EQ(queries.top(10).size(), 3u);
    EXPECT_TRUE(queries.top(0).empty());
    ASSERT_TRUE(commands.add_order(std::make_unique<RegularOrder>(4, 1, 1, 2)));
    const auto with_tie = queries.top(4);
    EXPECT_EQ(with_tie[1]->id(), 1);
    EXPECT_EQ(with_tie[2]->id(), 4);
}

TEST_F(OrderTableTest, RemoveMatching) {
    EXPECT_EQ(commands.remove_orders(CategoryCriterion("books")), 2u);
    ASSERT_EQ(queries.orders().size(), 1u);
    EXPECT_EQ(queries.orders()[0]->id(), 3);
    EXPECT_EQ(commands.remove_orders(CategoryCriterion("books")), 0u);
    EXPECT_EQ(commands.remove_orders(DiscountCriterion(25)), 1u);
    EXPECT_TRUE(queries.orders().empty());
    EXPECT_DOUBLE_EQ(queries.sum(), 0);
}

TEST(ShopTest, Empty) {
    Shop shop;
    ShopCommands commands(shop);
    ShopQueries queries(shop);
    EXPECT_DOUBLE_EQ(queries.sum(), 0);
    EXPECT_TRUE(queries.top(10).empty());
    EXPECT_EQ(queries.count(DiscountCriterion(0)), 0u);
    EXPECT_EQ(commands.remove_orders(DiscountCriterion(0)), 0u);
}

namespace {

class BonusOrder : public Order {
public:
    using Order::Order;
    const char* type() const override { return "Бонусный"; }
    double discount() const override { return 50; }
    double total(double price) const override { return price * quantity() / 2; }
};

class QuantityCriterion : public Criterion {
public:
    bool matches(const Order& order, const Product&) const override {
        return order.quantity() >= 3;
    }
};

}

TEST_F(OrderTableTest, NewTypeAndCriterion) {
    const std::vector<OrderOption> order_types{
        {"Бонусный", [](const OrderInput& data, std::istream&, std::ostream&) {
            return std::make_unique<BonusOrder>(data.id, data.client_id, data.product_id, data.quantity);
        }}
    };
    const std::vector<CriterionOption> criteria{
        {"По количеству", [](std::istream&, std::ostream&) { return std::make_unique<QuantityCriterion>(); }}
    };
    std::istringstream input("3\n1\n4\n1\n1\n3\n1\n0\n4\n1\n0\n");
    std::ostringstream output;
    run_menu(commands, queries, order_types, criteria, input, output);
    ASSERT_NE(queries.find_order(4), nullptr);
    EXPECT_DOUBLE_EQ(queries.total(*queries.find_order(4)), 150);
    EXPECT_EQ(queries.count(QuantityCriterion()), 3u);
    EXPECT_NE(output.str().find("По количеству"), std::string::npos);
    EXPECT_NE(output.str().find("4: Бонусный"), std::string::npos);
}

TEST(ShopTest, InvalidInputDoesNotBlockMenu) {
    Shop shop;
    ShopCommands commands(shop);
    ShopQueries queries(shop);
    std::istringstream input("bad\n6\n0\n");
    std::ostringstream output;
    run_menu(commands, queries, {}, {}, input, output);
    EXPECT_NE(output.str().find("Ошибка"), std::string::npos);
    EXPECT_NE(output.str().find("Общая сумма: 0"), std::string::npos);
}
