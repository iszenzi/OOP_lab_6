#include "lab06/shop.hpp"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace lab06 {

ShopCommands::ShopCommands(ShopData& data) : data_(data) {}

bool ShopCommands::SaveProduct(int id, Product product, bool update) {
    if (id <= 0 || product.name.empty() || product.category.empty() || product.price < 0) {
        throw std::invalid_argument("Недопустимые данные товара");
    }
    if (data_.products_.contains(id) != update) {
        return false;
    }
    data_.products_.insert_or_assign(id, std::move(product));
    return true;
}

bool ShopCommands::SaveCustomer(int id, Customer customer, bool update) {
    if (id <= 0 || customer.name.empty()) {
        throw std::invalid_argument("Недопустимые данные клиента");
    }
    if (data_.customers_.contains(id) != update) {
        return false;
    }
    data_.customers_.insert_or_assign(id, std::move(customer));
    return true;
}

bool ShopCommands::SaveOrder(
    int id,
    int customer_id,
    int product_id,
    std::int32_t quantity,
    const OrderFactory& make,
    bool update
) {
    if (id <= 0 || quantity <= 0) {
        throw std::invalid_argument("Номер заказа и количество должны быть положительными");
    }
    if (data_.orders_.contains(id) != update) {
        return false;
    }
    const auto product = data_.products_.find(product_id);
    if (product == data_.products_.end() || !data_.customers_.contains(customer_id)) {
        throw std::invalid_argument("Укажите существующего клиента и товар");
    }
    auto order = make(OrderData{customer_id, product_id, quantity, product->second});
    if (!order) {
        throw std::invalid_argument("Вид заказа должен создать запись");
    }
    data_.orders_.insert_or_assign(id, std::move(order));
    return true;
}

bool ShopCommands::RemoveProduct(int id) {
    const bool used = std::ranges::any_of(data_.orders_, [id](const auto& entry) {
        return entry.second->data().product_id == id;
    });
    return !used && data_.products_.erase(id) != 0;
}

bool ShopCommands::RemoveCustomer(int id) {
    const bool used = std::ranges::any_of(data_.orders_, [id](const auto& entry) {
        return entry.second->data().customer_id == id;
    });
    return !used && data_.customers_.erase(id) != 0;
}

bool ShopCommands::RemoveOrder(int id) {
    return data_.orders_.erase(id) != 0;
}

std::size_t ShopCommands::RemoveOrders(const OrderCriterion& criterion) {
    return std::erase_if(data_.orders_, [&criterion](const auto& entry) {
        return criterion.Matches(*entry.second);
    });
}

ShopQueries::ShopQueries(const ShopData& data) : data_(data) {}

const Product* ShopQueries::FindProduct(int id) const {
    const auto product = data_.products_.find(id);
    return product == data_.products_.end() ? nullptr : &product->second;
}

const Customer* ShopQueries::FindCustomer(int id) const {
    const auto customer = data_.customers_.find(id);
    return customer == data_.customers_.end() ? nullptr : &customer->second;
}

const Order* ShopQueries::FindOrder(int id) const {
    const auto order = data_.orders_.find(id);
    return order == data_.orders_.end() ? nullptr : order->second.get();
}

std::vector<OrderView> ShopQueries::SelectOrders(const OrderCriterion& criterion) const {
    std::vector<OrderView> result;
    std::ranges::for_each(data_.orders_, [&criterion, &result](const auto& entry) {
        if (criterion.Matches(*entry.second)) {
            result.push_back(OrderView{entry.first, entry.second.get()});
        }
    });
    return result;
}

std::size_t ShopQueries::CountOrders(const OrderCriterion& criterion) const {
    return static_cast<std::size_t>(std::ranges::count_if(data_.orders_, [&criterion](const auto& entry) {
        return criterion.Matches(*entry.second);
    }));
}

double ShopQueries::AverageTotal() const {
    if (data_.orders_.empty()) {
        return 0.0;
    }
    const double
        sum = std::accumulate(data_.orders_.begin(), data_.orders_.end(), 0.0, [](double total, const auto& entry) {
            return total + static_cast<double>(entry.second->total());
        });
    return sum / static_cast<double>(data_.orders_.size());
}

std::vector<OrderView> ShopQueries::TopOrders(std::size_t limit) const {
    std::vector<OrderView> result;
    if (limit == 0) {
        return result;
    }
    result.reserve(data_.orders_.size());
    std::ranges::transform(data_.orders_, std::back_inserter(result), [](const auto& entry) {
        return OrderView{entry.first, entry.second.get()};
    });
    std::ranges::sort(result, [](const OrderView& left, const OrderView& right) {
        const auto left_total = left.order->total();
        const auto right_total = right.order->total();
        return left_total == right_total ? left.id < right.id : left_total > right_total;
    });
    result.resize(std::min(limit, result.size()));
    return result;
}

}
