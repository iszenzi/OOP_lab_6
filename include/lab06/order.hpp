#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace lab06 {

struct Product {
    std::string name;
    std::string category;
    std::int32_t price;
};

struct Customer {
    std::string name;
};

struct OrderData {
    int customer_id;
    int product_id;
    std::int32_t quantity;
    Product product;
};

class Order {
public:
    explicit Order(OrderData data);
    virtual ~Order() = default;

    const OrderData& data() const noexcept;
    std::int64_t total() const noexcept;
    virtual std::string_view type() const noexcept = 0;

private:
    virtual std::int64_t DeliveryFee() const noexcept = 0;

    OrderData data_;
};

class OnlineOrder final : public Order {
public:
    using Order::Order;

    std::string_view type() const noexcept override;

private:
    std::int64_t DeliveryFee() const noexcept override;
};

class OfflineOrder final : public Order {
public:
    using Order::Order;

    std::string_view type() const noexcept override;

private:
    std::int64_t DeliveryFee() const noexcept override;
};

class OrderCriterion {
public:
    virtual ~OrderCriterion() = default;
    virtual bool Matches(const Order& order) const noexcept = 0;
};

class MaxPriceCriterion final : public OrderCriterion {
public:
    explicit MaxPriceCriterion(std::int64_t max_price);
    bool Matches(const Order& order) const noexcept override;

private:
    std::int64_t max_price_;
};

class CategoryCriterion final : public OrderCriterion {
public:
    explicit CategoryCriterion(std::string category);
    bool Matches(const Order& order) const noexcept override;

private:
    std::string category_;
};

}
