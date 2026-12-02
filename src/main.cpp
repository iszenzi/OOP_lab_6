#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "lab06/order.hpp"
#include "lab06/shop.hpp"

namespace lab06 {

struct OrderOption {
    std::string_view label;
    OrderFactory create;
};

struct CriterionOption {
    std::string_view label;
    std::string_view prompt;
    std::function<std::unique_ptr<OrderCriterion>(std::string)> create;
};

template <typename Number>
static Number ParseInteger(std::string_view input) {
    Number value{};
    const auto* end = input.data() + input.size();
    const auto [last, error] = std::from_chars(input.data(), end, value);
    if (error != std::errc{} || last != end) {
        throw std::invalid_argument("Введите целое число в допустимом диапазоне");
    }
    return value;
}

class Menu {
public:
    Menu(
        ShopCommands& commands,
        const ShopQueries& queries,
        const std::vector<OrderOption>& order_types,
        const std::vector<CriterionOption>& criteria
    )
        : commands_(commands), queries_(queries), order_types_(order_types), criteria_(criteria) {}

    void Run() {
        std::cout << "Лабораторная работа 6. Вариант 1. Интернет-магазин\n";
        while (true) {
            std::cout
                << "\n1. Товары\n2. Клиенты\n3. Заказы\n4. Выбрать заказы\n"
                   "5. Посчитать заказы по условию\n6. Средняя стоимость заказа\n"
                   "7. Топ заказов\n8. Удалить заказы по условию\n0. Выход\n";
            try {
                switch (ReadNumber<int>("Действие: ")) {
                    case 0:
                        return;
                    case 1:
                        Products();
                        break;
                    case 2:
                        Customers();
                        break;
                    case 3:
                        Orders();
                        break;
                    case 4:
                        PrintOrders(queries_.SelectOrders(*ReadCriterion()));
                        break;
                    case 5: {
                        const auto criterion = ReadCriterion();
                        std::cout << "Подходящих заказов: " << queries_.CountOrders(*criterion) << '\n';
                        break;
                    }
                    case 6:
                        std::cout
                            << "Средняя стоимость: " << std::fixed << std::setprecision(2) << queries_.AverageTotal()
                            << " руб.\n";
                        break;
                    case 7:
                        PrintOrders(queries_.TopOrders(ReadNumber<std::size_t>("Сколько заказов показать: ")));
                        break;
                    case 8: {
                        const auto criterion = ReadCriterion();
                        std::cout << "Удалено заказов: " << commands_.RemoveOrders(*criterion) << '\n';
                        break;
                    }
                    default:
                        std::cout << "Неизвестное действие\n";
                }
            } catch (const std::invalid_argument& error) {
                std::cout << "Ошибка: " << error.what() << '\n';
            }
        }
    }

private:
    static std::string ReadLine(std::string_view prompt) {
        std::cout << prompt;
        std::string value;
        if (!std::getline(std::cin, value)) {
            throw std::ios_base::failure("Ввод завершён");
        }
        return value;
    }

    template <typename Number>
    static Number ReadNumber(std::string_view prompt) {
        return ParseInteger<Number>(ReadLine(prompt));
    }

    static int ReadTableAction() {
        std::cout << "1. Добавить\n2. Найти по номеру\n3. Изменить\n4. Удалить\n0. Назад\n";
        const int action = ReadNumber<int>("Действие с записью: ");
        if (action < 0 || action > 4) {
            throw std::invalid_argument("Неизвестное действие");
        }
        return action;
    }

    template <typename Option>
    static const Option& Choose(const std::vector<Option>& options, std::string_view prompt) {
        for (std::size_t i = 0; i < options.size(); ++i) {
            std::cout << i + 1 << ". " << options[i].label << '\n';
        }
        const auto choice = ReadNumber<std::size_t>(prompt);
        if (choice == 0 || choice > options.size()) {
            throw std::invalid_argument("Выберите пункт из списка");
        }
        return options[choice - 1];
    }

    std::unique_ptr<OrderCriterion> ReadCriterion() const {
        const auto& option = Choose(criteria_, "Критерий: ");
        return option.create(ReadLine(option.prompt));
    }

    static void PrintSaved(bool saved, bool update) {
        if (saved) {
            std::cout << "Запись сохранена\n";
        } else {
            std::cout << (update ? "Запись не найдена\n" : "Такой номер уже есть\n");
        }
    }

    static void PrintRemoved(bool removed) {
        std::cout << (removed ? "Запись удалена\n" : "Запись не найдена или участвует в заказе\n");
    }

    static void PrintOrder(int id, const Order& order) {
        const OrderData& data = order.data();
        std::cout
            << "Заказ " << id << " (" << order.type() << "): клиент " << data.customer_id << ", товар "
            << data.product_id << " «" << data.product.name << "», категория " << data.product.category
            << ", количество " << data.quantity << ", итог " << order.total() << " руб.\n";
    }

    static void PrintOrders(const std::vector<OrderView>& orders) {
        if (orders.empty()) {
            std::cout << "Заказов нет\n";
        }
        std::ranges::for_each(orders, [](const OrderView& entry) {
            PrintOrder(entry.id, *entry.order);
        });
    }

    void Products() const {
        const int action = ReadTableAction();
        if (action == 0) {
            return;
        }
        const int id = ReadNumber<int>("Номер товара: ");
        if (action == 2) {
            if (const auto* product = queries_.FindProduct(id)) {
                std::cout
                    << "Товар " << id << ": " << product->name << ", категория " << product->category << ", цена "
                    << product->price << " руб.\n";
            } else {
                std::cout << "Товар не найден\n";
            }
        } else if (action == 4) {
            PrintRemoved(commands_.RemoveProduct(id));
        } else {
            Product
                product{ReadLine("Название: "), ReadLine("Категория: "), ReadNumber<std::int32_t>("Цена в рублях: ")};
            PrintSaved(commands_.SaveProduct(id, std::move(product), action == 3), action == 3);
        }
    }

    void Customers() const {
        const int action = ReadTableAction();
        if (action == 0) {
            return;
        }
        const int id = ReadNumber<int>("Номер клиента: ");
        if (action == 2) {
            if (const auto* customer = queries_.FindCustomer(id)) {
                std::cout << "Клиент " << id << ": " << customer->name << '\n';
            } else {
                std::cout << "Клиент не найден\n";
            }
        } else if (action == 4) {
            PrintRemoved(commands_.RemoveCustomer(id));
        } else {
            const Customer customer{ReadLine("Имя: ")};
            PrintSaved(commands_.SaveCustomer(id, customer, action == 3), action == 3);
        }
    }

    void Orders() const {
        const int action = ReadTableAction();
        if (action == 0) {
            return;
        }
        const int id = ReadNumber<int>("Номер заказа: ");
        if (action == 2) {
            if (const auto* order = queries_.FindOrder(id)) {
                PrintOrder(id, *order);
            } else {
                std::cout << "Заказ не найден\n";
            }
        } else if (action == 4) {
            std::cout << (commands_.RemoveOrder(id) ? "Запись удалена\n" : "Заказ не найден\n");
        } else {
            const auto& option = Choose(order_types_, "Вид заказа: ");
            const int customer_id = ReadNumber<int>("Номер клиента: ");
            const int product_id = ReadNumber<int>("Номер товара: ");
            const auto quantity = ReadNumber<std::int32_t>("Количество: ");
            PrintSaved(
                commands_.SaveOrder(id, customer_id, product_id, quantity, option.create, action == 3),
                action == 3
            );
        }
    }

    ShopCommands& commands_;
    const ShopQueries& queries_;
    const std::vector<OrderOption>& order_types_;
    const std::vector<CriterionOption>& criteria_;
};

}

int main() {
    lab06::ShopData data;
    lab06::ShopCommands commands(data);
    const lab06::ShopQueries queries(data);

    const std::vector<lab06::OrderOption> order_types{
        {"Онлайн с доставкой",
         [](lab06::OrderData order) {
             return std::make_unique<lab06::OnlineOrder>(std::move(order));
         }},
        {"Офлайн с самовывозом", [](lab06::OrderData order) {
             return std::make_unique<lab06::OfflineOrder>(std::move(order));
         }}
    };
    const std::vector<lab06::CriterionOption> criteria{
        {"По цене заказа",
         "Максимум в рублях: ",
         [](std::string value) {
             return std::make_unique<lab06::MaxPriceCriterion>(lab06::ParseInteger<std::int64_t>(value));
         }},
        {"По категории товара", "Категория: ", [](std::string value) {
             return std::make_unique<lab06::CategoryCriterion>(std::move(value));
         }}
    };

    try {
        lab06::Menu menu(commands, queries, order_types, criteria);
        menu.Run();
    } catch (const std::ios_base::failure& error) {
        if (!std::cin.eof()) {
            std::cerr << "Ошибка ввода: " << error.what() << '\n';
            return 1;
        }
    }
}
