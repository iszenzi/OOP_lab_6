#include "lab06/shop.hpp"

#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "lab06/order.hpp"

namespace lab06 {

class ShopTest : public testing::Test {
protected:
    void SeedCatalog() {
        ASSERT_TRUE(commands_.SaveProduct(1, {"Книга", "Книги", 200}, false));
        ASSERT_TRUE(commands_.SaveProduct(2, {"Чай", "Продукты", 100}, false));
        ASSERT_TRUE(commands_.SaveCustomer(1, {"Анна"}, false));
    }

    ShopData data_;
    ShopCommands commands_{data_};
    const ShopQueries queries_{data_};
    const OrderFactory online_ = [](OrderData order) {
        return std::make_unique<OnlineOrder>(std::move(order));
    };
    const OrderFactory offline_ = [](OrderData order) {
        return std::make_unique<OfflineOrder>(std::move(order));
    };
};

class ShopTest_Fail : public ShopTest {};
class ShopTest_Throw : public ShopTest {};

TEST_F(ShopTest, CreatesFindsUpdatesAndRemovesProduct) {
    ASSERT_TRUE(commands_.SaveProduct(1, {"Чай", "Продукты", 100}, false));
    ASSERT_NE(queries_.FindProduct(1), nullptr);
    EXPECT_EQ(queries_.FindProduct(1)->name, "Чай");

    ASSERT_TRUE(commands_.SaveProduct(1, {"Кофе", "Напитки", 350}, true));
    ASSERT_NE(queries_.FindProduct(1), nullptr);
    EXPECT_EQ(queries_.FindProduct(1)->category, "Напитки");
    EXPECT_EQ(queries_.FindProduct(1)->price, 350);

    EXPECT_TRUE(commands_.RemoveProduct(1));
    EXPECT_EQ(queries_.FindProduct(1), nullptr);
}

TEST_F(ShopTest, CreatesFindsUpdatesAndRemovesCustomer) {
    ASSERT_TRUE(commands_.SaveCustomer(1, {"Анна"}, false));
    ASSERT_NE(queries_.FindCustomer(1), nullptr);
    EXPECT_EQ(queries_.FindCustomer(1)->name, "Анна");

    ASSERT_TRUE(commands_.SaveCustomer(1, {"Ольга"}, true));
    ASSERT_NE(queries_.FindCustomer(1), nullptr);
    EXPECT_EQ(queries_.FindCustomer(1)->name, "Ольга");

    EXPECT_TRUE(commands_.RemoveCustomer(1));
    EXPECT_EQ(queries_.FindCustomer(1), nullptr);
}

TEST_F(ShopTest, OrderUsesSnapshotUntilItIsEdited) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(9, 1, 1, 2, online_, false));
    ASSERT_NE(queries_.FindOrder(9), nullptr);
    EXPECT_EQ(queries_.FindOrder(9)->total(), 700);

    ASSERT_TRUE(commands_.SaveProduct(1, {"Альбом", "Канцтовары", 500}, true));
    EXPECT_EQ(queries_.FindOrder(9)->data().product.name, "Книга");
    EXPECT_EQ(queries_.FindOrder(9)->data().product.category, "Книги");
    EXPECT_EQ(queries_.FindOrder(9)->total(), 700);

    ASSERT_TRUE(commands_.SaveOrder(9, 1, 1, 3, offline_, true));
    ASSERT_NE(queries_.FindOrder(9), nullptr);
    EXPECT_EQ(queries_.FindOrder(9)->data().product.name, "Альбом");
    EXPECT_EQ(queries_.FindOrder(9)->data().quantity, 3);
    EXPECT_EQ(queries_.FindOrder(9)->total(), 1500);

    EXPECT_TRUE(commands_.RemoveOrder(9));
    EXPECT_EQ(queries_.FindOrder(9), nullptr);
}

TEST_F(ShopTest, OrderTypesCalculateDifferentTotals) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 2, online_, false));
    ASSERT_TRUE(commands_.SaveOrder(2, 1, 1, 2, offline_, false));

    const Order* online = queries_.FindOrder(1);
    const Order* offline = queries_.FindOrder(2);
    ASSERT_NE(online, nullptr);
    ASSERT_NE(offline, nullptr);
    EXPECT_EQ(online->type(), "онлайн");
    EXPECT_EQ(offline->type(), "офлайн");
    EXPECT_EQ(online->total(), 700);
    EXPECT_EQ(offline->total(), 400);
}

TEST_F(ShopTest_Throw, InvalidDataLeavesExistingRecordsIntact) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 2, offline_, false));

    EXPECT_THROW(commands_.SaveProduct(1, {"Книга", "Книги", -1}, true), std::invalid_argument);
    EXPECT_THROW(commands_.SaveCustomer(1, {""}, true), std::invalid_argument);
    EXPECT_THROW(commands_.SaveOrder(1, 1, 1, 0, online_, true), std::invalid_argument);
    EXPECT_THROW(commands_.SaveOrder(1, 5, 1, 1, online_, true), std::invalid_argument);
    EXPECT_THROW(commands_.SaveOrder(1, 1, 5, 1, online_, true), std::invalid_argument);

    EXPECT_EQ(queries_.FindProduct(1)->price, 200);
    EXPECT_EQ(queries_.FindCustomer(1)->name, "Анна");
    ASSERT_NE(queries_.FindOrder(1), nullptr);
    EXPECT_EQ(queries_.FindOrder(1)->total(), 400);
}

TEST_F(ShopTest_Fail, RejectsDuplicateIdsAndMissingRecords) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 1, offline_, false));

    EXPECT_FALSE(commands_.SaveProduct(1, {"Другая книга", "Книги", 50}, false));
    EXPECT_FALSE(commands_.SaveCustomer(1, {"Ольга"}, false));
    EXPECT_FALSE(commands_.SaveOrder(1, 1, 2, 2, online_, false));
    EXPECT_FALSE(commands_.SaveProduct(9, {"Книга", "Книги", 200}, true));
    EXPECT_FALSE(commands_.SaveCustomer(9, {"Ольга"}, true));
    EXPECT_FALSE(commands_.SaveOrder(9, 1, 2, 2, online_, true));
    EXPECT_FALSE(commands_.RemoveProduct(9));
    EXPECT_FALSE(commands_.RemoveCustomer(9));
    EXPECT_FALSE(commands_.RemoveOrder(9));

    EXPECT_EQ(queries_.FindProduct(9), nullptr);
    EXPECT_EQ(queries_.FindCustomer(9), nullptr);
    EXPECT_EQ(queries_.FindOrder(9), nullptr);
    ASSERT_NE(queries_.FindOrder(1), nullptr);
    EXPECT_EQ(queries_.FindOrder(1)->total(), 200);
}

TEST_F(ShopTest, SelectsByTotalWithInclusiveUpperBound) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(3, 1, 1, 1, online_, false));
    ASSERT_TRUE(commands_.SaveOrder(2, 1, 1, 1, offline_, false));
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 2, 1, offline_, false));

    const auto selected = queries_.SelectOrders(MaxPriceCriterion(200));
    ASSERT_EQ(selected.size(), 2);
    EXPECT_EQ(selected[0].id, 1);
    EXPECT_EQ(selected[1].id, 2);
    EXPECT_EQ(selected[1].order->total(), 200);
    EXPECT_TRUE(queries_.SelectOrders(MaxPriceCriterion(99)).empty());
    EXPECT_NE(queries_.FindOrder(3), nullptr);
}

TEST_F(ShopTest, SelectsAndCountsByExactCategory) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 1, online_, false));
    ASSERT_TRUE(commands_.SaveOrder(2, 1, 2, 1, offline_, false));
    ASSERT_TRUE(commands_.SaveOrder(3, 1, 1, 1, offline_, false));

    const CategoryCriterion books("Книги");
    const auto selected = queries_.SelectOrders(books);
    ASSERT_EQ(selected.size(), 2);
    EXPECT_EQ(selected[0].id, 1);
    EXPECT_EQ(selected[1].id, 3);
    EXPECT_EQ(queries_.CountOrders(books), 2);
    EXPECT_EQ(queries_.CountOrders(CategoryCriterion("книги")), 0);
}

TEST_F(ShopTest, RemovesOnlyOrdersMatchingCriterion) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 1, online_, false));
    ASSERT_TRUE(commands_.SaveOrder(2, 1, 2, 1, offline_, false));
    ASSERT_TRUE(commands_.SaveOrder(3, 1, 1, 1, offline_, false));

    const CategoryCriterion books("Книги");
    EXPECT_EQ(commands_.RemoveOrders(books), 2);
    EXPECT_EQ(commands_.RemoveOrders(books), 0);
    EXPECT_EQ(queries_.FindOrder(1), nullptr);
    EXPECT_NE(queries_.FindOrder(2), nullptr);
    EXPECT_EQ(queries_.FindOrder(3), nullptr);
    EXPECT_NE(queries_.FindProduct(1), nullptr);
}

TEST_F(ShopTest_Fail, CannotRemoveProductOrCustomerWhileOrderReferencesThem) {
    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 1, online_, false));

    EXPECT_FALSE(commands_.RemoveProduct(1));
    EXPECT_FALSE(commands_.RemoveCustomer(1));
    EXPECT_NE(queries_.FindOrder(1), nullptr);
    ASSERT_TRUE(commands_.RemoveOrder(1));
    EXPECT_TRUE(commands_.RemoveProduct(1));
    EXPECT_TRUE(commands_.RemoveCustomer(1));
}

TEST_F(ShopTest, ComputesAverageAndRanksTopOrders) {
    EXPECT_DOUBLE_EQ(queries_.AverageTotal(), 0.0);
    EXPECT_TRUE(queries_.TopOrders(2).empty());

    SeedCatalog();
    ASSERT_TRUE(commands_.SaveOrder(4, 1, 1, 2, offline_, false));
    ASSERT_TRUE(commands_.SaveOrder(3, 1, 2, 1, offline_, false));
    ASSERT_TRUE(commands_.SaveOrder(2, 1, 1, 2, offline_, false));
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 1, online_, false));

    EXPECT_DOUBLE_EQ(queries_.AverageTotal(), 350.0);
    EXPECT_TRUE(queries_.TopOrders(0).empty());
    const auto top = queries_.TopOrders(3);
    ASSERT_EQ(top.size(), 3);
    EXPECT_EQ(top[0].id, 1);
    EXPECT_EQ(top[1].id, 2);
    EXPECT_EQ(top[2].id, 4);
    EXPECT_EQ(queries_.TopOrders(20).size(), 4);
}

TEST_F(ShopTest, ServicesAcceptNewOrderTypeAndCriterion) {
    class TestOrder final : public Order {
    public:
        using Order::Order;

        std::string_view type() const noexcept override {
            return "тест";
        }

    private:
        std::int64_t DeliveryFee() const noexcept override {
            return 15;
        }
    };

    class ExactTotalCriterion final : public OrderCriterion {
    public:
        bool Matches(const Order& order) const noexcept override {
            return order.total() == 215;
        }
    };

    SeedCatalog();
    const OrderFactory factory = [](OrderData data) {
        return std::make_unique<TestOrder>(std::move(data));
    };
    ASSERT_TRUE(commands_.SaveOrder(1, 1, 1, 1, factory, false));
    ASSERT_TRUE(commands_.SaveOrder(2, 1, 1, 1, offline_, false));

    const ExactTotalCriterion criterion;
    const auto selected = queries_.SelectOrders(criterion);
    ASSERT_EQ(selected.size(), 1);
    EXPECT_EQ(selected[0].order->type(), "тест");
    EXPECT_EQ(selected[0].order->total(), 215);
}

}
