#include "lab06/order.hpp"

#include <stdexcept>
#include <utility>

namespace lab06 {

Order::Order(OrderData data) : data_(std::move(data)) {
    if (data_.customer_id <= 0 || data_.product_id <= 0 || data_.quantity <= 0 || data_.product.price < 0 ||
        data_.product.name.empty() || data_.product.category.empty())
    {
        throw std::invalid_argument("Недопустимые данные заказа");
    }
}

const OrderData& Order::data() const noexcept {
    return data_;
}

std::int64_t Order::total() const noexcept {
    return static_cast<std::int64_t>(data_.product.price) * data_.quantity + DeliveryFee();
}

std::string_view OnlineOrder::type() const noexcept {
    return "онлайн";
}

std::int64_t OnlineOrder::DeliveryFee() const noexcept {
    return 300;
}

std::string_view OfflineOrder::type() const noexcept {
    return "офлайн";
}

std::int64_t OfflineOrder::DeliveryFee() const noexcept {
    return 0;
}

MaxPriceCriterion::MaxPriceCriterion(std::int64_t max_price) : max_price_(max_price) {
    if (max_price < 0) {
        throw std::invalid_argument("Предел цены должен быть неотрицательным");
    }
}

bool MaxPriceCriterion::Matches(const Order& order) const noexcept {
    return order.total() <= max_price_;
}

CategoryCriterion::CategoryCriterion(std::string category) : category_(std::move(category)) {
    if (category_.empty()) {
        throw std::invalid_argument("Укажите категорию");
    }
}

bool CategoryCriterion::Matches(const Order& order) const noexcept {
    return order.data().product.category == category_;
}

}
