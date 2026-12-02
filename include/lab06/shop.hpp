#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <vector>

#include "lab06/order.hpp"

namespace lab06 {

using OrderFactory = std::function<std::unique_ptr<Order>(OrderData)>;

class ShopData {
private:
    friend class ShopCommands;
    friend class ShopQueries;

    std::map<int, Product> products_;
    std::map<int, Customer> customers_;
    std::map<int, std::unique_ptr<Order>> orders_;
};

class ShopCommands {
public:
    explicit ShopCommands(ShopData& data);

    bool SaveProduct(int id, Product product, bool update);
    bool SaveCustomer(int id, Customer customer, bool update);
    bool SaveOrder(
        int id,
        int customer_id,
        int product_id,
        std::int32_t quantity,
        const OrderFactory& make,
        bool update
    );

    bool RemoveProduct(int id);
    bool RemoveCustomer(int id);
    bool RemoveOrder(int id);
    std::size_t RemoveOrders(const OrderCriterion& criterion);

private:
    ShopData& data_;
};

struct OrderView {
    int id;
    const Order* order;
};

class ShopQueries {
public:
    explicit ShopQueries(const ShopData& data);

    const Product* FindProduct(int id) const;
    const Customer* FindCustomer(int id) const;
    const Order* FindOrder(int id) const;

    std::vector<OrderView> SelectOrders(const OrderCriterion& criterion) const;
    std::size_t CountOrders(const OrderCriterion& criterion) const;
    double AverageTotal() const;
    std::vector<OrderView> TopOrders(std::size_t limit) const;

private:
    const ShopData& data_;
};

}
