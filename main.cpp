#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

using Number = long double;

constexpr int max_sample_size = 100000;
constexpr Number max_abs_value = 1e150L;
constexpr Number test_tolerance = 1e-13L;

struct Statistics {
    std::size_t count;
    Number sum, mean, minimum, maximum, range, median;
    std::vector<Number> modes;
    Number variance, stddev;
};

template <typename T>
bool parse_value(const std::string& line, T& value) {
    std::istringstream parser(line);
    parser.imbue(std::locale::classic());
    T parsed{};
    if (!(parser >> parsed)) {
        return false;
    }
    parser >> std::ws;
    if (!parser.eof()) {
        return false;
    }
    value = parsed;
    return true;
}

bool valid_observation(Number value) {
    return std::isfinite(value) && std::abs(value) <= max_abs_value;
}

void show_menu() {
    std::cout << "\n========================================\n"
              << " МОДУЛЬ СТАТИСТИЧЕСКОГО АНАЛИЗА\n"
              << "========================================\n\n"
              << "1. Выполнить статистический анализ\n"
              << "2. Запустить автоматическое тестирование\n"
              << "3. Выход\n\n"
              << "Выберите действие: ";
}

bool input_number(const std::string& prompt, Number& value) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        // Запятая допустима только как десятичный разделитель.
        if (std::count(line.begin(), line.end(), ',') == 1
            && line.find('.') == std::string::npos) {
            std::replace(line.begin(), line.end(), ',', '.');
        }
        Number parsed{};
        if (parse_value(line, parsed) && valid_observation(parsed)) {
            value = (parsed == 0) ? 0 : parsed;
            return true;
        }
        std::cout << "Ошибка: введите одно конечное число по модулю не более 1e150.\n";
    }
}

bool input_sample(std::vector<Number>& sample) {
    int count{};
    std::string line;
    while (true) {
        std::cout << "Введите количество элементов (1-100000): ";
        if (!std::getline(std::cin, line)) {
            return false;
        }
        if (parse_value(line, count) && count >= 1 && count <= max_sample_size) {
            break;
        }
        std::cout << "Ошибка: требуется целое число от 1 до 100000.\n";
    }

    std::vector<Number> entered;
    entered.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        Number value{};
        const std::string prompt = "Введите элемент " + std::to_string(i + 1) + ": ";
        if (!input_number(prompt, value)) {
            return false;
        }
        entered.push_back(value);
    }
    sample.swap(entered);
    return true;
}

Number calculate_sum(const std::vector<Number>& sample) {
    Number sum = 0;
    Number correction = 0;
    for (Number value : sample) {
        const Number next = sum + value;
        // Поправка возвращает вклад, потерянный при округлении суммы.
        if (std::abs(sum) >= std::abs(value)) {
            correction += (sum - next) + value;
        } else {
            correction += (value - next) + sum;
        }
        sum = next;
    }
    return sum + correction;
}

Number calculate_mean(Number sum, std::size_t count) {
    return sum / static_cast<Number>(count);
}

Number calculate_median(const std::vector<Number>& sorted) {
    const std::size_t middle = sorted.size() / 2;
    if (sorted.size() % 2 != 0) {
        return sorted[middle];
    }
    return (sorted[middle - 1] + sorted[middle]) / 2;
}

std::vector<Number> calculate_mode(const std::vector<Number>& sorted) {
    std::vector<Number> modes;
    std::size_t best_frequency = 1;
    std::size_t begin = 0;
    while (begin < sorted.size()) {
        std::size_t end = begin + 1;
        while (end < sorted.size() && sorted[end] == sorted[begin]) {
            ++end;
        }
        const std::size_t frequency = end - begin;
        if (frequency > best_frequency) {
            best_frequency = frequency;
            modes.clear();
        }
        if (frequency == best_frequency && frequency > 1) {
            modes.push_back(sorted[begin]);
        }
        begin = end;
    }
    return modes;
}

Number calculate_variance(const std::vector<Number>& sample, Number mean) {
    Number squares = 0;
    for (Number value : sample) {
        const Number deviation = value - mean;
        squares += deviation * deviation;
    }
    return squares / static_cast<Number>(sample.size());
}

Number calculate_stddev(Number variance) {
    return std::sqrt(variance);
}

Statistics calculate_statistics(const std::vector<Number>& sample) {
    if (sample.empty() || sample.size() > static_cast<std::size_t>(max_sample_size)) {
        throw std::invalid_argument("Размер выборки вне допустимого диапазона");
    }
    if (!std::all_of(sample.begin(), sample.end(), valid_observation)) {
        throw std::invalid_argument("Модуль наблюдения превышает предел или число неконечно");
    }

    std::vector<Number> sorted = sample;
    std::sort(sorted.begin(), sorted.end());
    const Number sum = calculate_sum(sample);
    const Number mean = (sorted.front() == sorted.back())
        ? sorted.front() : calculate_mean(sum, sample.size());
    const Number variance = calculate_variance(sample, mean);

    return {sample.size(), sum, mean, sorted.front(), sorted.back(),
            sorted.back() - sorted.front(), calculate_median(sorted),
            calculate_mode(sorted), variance, calculate_stddev(variance)};
}

std::string format_number(Number value) {
    if (value == 0) {
        return "0";
    }
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    const Number magnitude = std::abs(value);
    if (magnitude < 0.0001L || magnitude >= 1e10L) {
        stream << std::scientific << std::setprecision(7) << value;
        return stream.str();
    }
    stream << std::fixed << std::setprecision(4) << value;
    std::string text = stream.str();
    while (text.back() == '0') {
        text.pop_back();
    }
    if (text.back() == '.') {
        text.pop_back();
    }
    return text;
}

std::string format_observation(Number value) {
    if (value == 0) {
        return "0";
    }
    char buffer[128];
    const auto converted = std::to_chars(buffer, buffer + sizeof(buffer), value);
    return std::string(buffer, converted.ptr);
}

void print_results(const Statistics& result) {
    std::cout << "\nРЕЗУЛЬТАТЫ СТАТИСТИЧЕСКОГО АНАЛИЗА\n\n"
              << "Количество элементов: " << result.count << '\n'
              << "Сумма элементов: " << format_number(result.sum) << '\n'
              << "Среднее арифметическое: " << format_number(result.mean) << '\n'
              << "Минимальное значение: " << format_observation(result.minimum) << '\n'
              << "Максимальное значение: " << format_observation(result.maximum) << '\n'
              << "Размах выборки: " << format_number(result.range) << '\n'
              << "Медиана: " << format_number(result.median) << '\n'
              << "Мода: ";
    if (result.modes.empty()) {
        std::cout << "отсутствует";
    } else {
        for (std::size_t i = 0; i < result.modes.size(); ++i) {
            if (i != 0) {
                std::cout << "; ";
            }
            std::cout << format_observation(result.modes[i]);
        }
    }
    std::cout << "\nДисперсия: " << format_number(result.variance)
              << "\nСреднеквадратическое отклонение: " << format_number(result.stddev)
              << "\n\nРасчет успешно выполнен.\n";
}

struct TestCase {
    const char* name;
    std::vector<Number> sample;
    Statistics expected;
};

bool close_to(Number actual, Number expected) {
    if (expected == 0) {
        return actual == 0;
    }
    return std::abs(actual - expected) <= test_tolerance * std::abs(expected);
}

bool matches(const Statistics& actual, const Statistics& expected) {
    return actual.count == expected.count
        && close_to(actual.sum, expected.sum)
        && close_to(actual.mean, expected.mean)
        && actual.minimum == expected.minimum && actual.maximum == expected.maximum
        && close_to(actual.range, expected.range)
        && close_to(actual.median, expected.median)
        && actual.modes == expected.modes
        && close_to(actual.variance, expected.variance)
        && close_to(actual.stddev, expected.stddev);
}

bool rejects_sample(const std::vector<Number>& sample) {
    try {
        calculate_statistics(sample);
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}

void run_tests() {
    const std::vector<TestCase> cases{
        {"Контрольная выборка", {2, 4, 4, 6, 9},
         {5, 25, 5, 2, 9, 7, 4, {4}, 5.6L, 2.366431913239847L}},
        {"Четное число элементов", {4, 1, 3, 2},
         {4, 10, 2.5L, 1, 4, 3, 2.5L, {}, 1.25L, 1.118033988749895L}},
        {"Нечетное число элементов", {3, 5, 1, 4, 2},
         {5, 15, 3, 1, 5, 4, 3, {}, 2, 1.414213562373095L}},
        {"Отрицательные числа", {-5, -3, -1},
         {3, -9, -3, -5, -1, 4, -3, {}, 8.0L / 3, 1.632993161855452L}},
        {"Дробные числа", {1.5L, 2.5L, 3.5L},
         {3, 7.5L, 2.5L, 1.5L, 3.5L, 2, 2.5L, {}, 2.0L / 3, 0.816496580927726L}},
        {"Одинаковые элементы", {5, 5, 5, 5},
         {4, 20, 5, 5, 5, 0, 5, {5}, 0, 0}},
        {"Одинаковые дробные числа", {0.1L, 0.1L, 0.1L},
         {3, 0.3L, 0.1L, 0.1L, 0.1L, 0, 0.1L, {0.1L}, 0, 0}},
        {"Один элемент", {10},
         {1, 10, 10, 10, 10, 0, 10, {}, 0, 0}},
        {"Несколько мод", {2, 1, 3, 2, 1},
         {5, 9, 1.8L, 1, 3, 2, 2, {1, 2}, 0.56L, 0.7483314773547883L}},
        {"Дробные числа разных знаков", {-2.5L, -0.5L, 1.5L, 1.5L},
         {4, 0, 0, -2.5L, 1.5L, 4, 0.5L, {1.5L}, 2.75L, 1.6583123951777L}},
        {"Большие близкие числа", {1000000000001.L, 1000000000002.L, 1000000000003.L},
         {3, 3000000000006.L, 1000000000002.L, 1000000000001.L, 1000000000003.L,
          2, 1000000000002.L, {}, 2.0L / 3, 0.816496580927726L}},
        {"Взаимное погашение", {1e16L, 1, -1e16L},
         {3, 1, 1.0L / 3, -1e16L, 1e16L, 2e16L, 1, {}, 2e32L / 3, 8.16496580927726e15L}},
        {"Граничные значения", {1e150L, -1e150L},
         {2, 0, 0, -1e150L, 1e150L, 2e150L, 0, {}, 1e300L, 1e150L}}
    };
    const std::vector<TestCase> invalid_cases{
        {"Пустая выборка", {}, {}},
        {"Неконечное наблюдение", {std::numeric_limits<Number>::quiet_NaN()}, {}},
        {"Наблюдение за пределом", {1e151L}, {}},
        {"Превышен размер выборки", std::vector<Number>(max_sample_size + 1, 1), {}}
    };

    std::size_t passed = 0;
    std::cout << "\nАВТОМАТИЧЕСКОЕ ТЕСТИРОВАНИЕ\n";
    for (const TestCase& test : cases) {
        const Statistics actual = calculate_statistics(test.sample);
        const bool ok = matches(actual, test.expected);
        std::cout << (ok ? "[OK] " : "[СБОЙ] ") << test.name << '\n';
        if (!ok) {
            print_results(actual);
        }
        passed += ok ? 1 : 0;
    }
    for (const TestCase& test : invalid_cases) {
        const bool ok = rejects_sample(test.sample);
        std::cout << (ok ? "[OK] " : "[СБОЙ] ") << test.name << '\n';
        passed += ok ? 1 : 0;
    }
    std::cout << "Пройдено тестов: " << passed << " из "
              << cases.size() + invalid_cases.size() << ".\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::string line;
    while (true) {
        show_menu();
        if (!std::getline(std::cin, line)) {
            break;
        }

        int choice{};
        if (!parse_value(line, choice) || choice < 1 || choice > 3) {
            std::cout << "Ошибка: выберите пункт 1, 2 или 3.\n";
            continue;
        }
        if (choice == 3) {
            break;
        }
        if (choice == 2) {
            run_tests();
            continue;
        }

        std::vector<Number> sample;
        if (!input_sample(sample)) {
            break;
        }
        print_results(calculate_statistics(sample));
    }
    std::cout << "\nРабота программы завершена.\n";
    return 0;
}
