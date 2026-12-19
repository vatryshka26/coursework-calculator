#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <cmath>
#include <iomanip>
#include <windows.h>

const double PI = 3.14159265358979323846;

const std::string RESET = "\033[0m";
const std::string TITLE = "\033[96m";
const std::string MENU  = "\033[93m";
const std::string OK    = "\033[92m";
const std::string ERR   = "\033[91m";

void initColors() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}

void line(char c, int n) {
    std::cout << TITLE << std::string(n, c) << RESET << '\n';
}

bool readNumber(const std::string& prompt, double& value) {
    std::string lineStr;
    std::cout << MENU << prompt << RESET;
    if (!std::getline(std::cin, lineStr)) return false;
    std::stringstream stream(lineStr);
    char extra;
    if (!(stream >> value) || (stream >> extra)) {
        std::cout << ERR << "Ошибка: введите одно число.\n" << RESET;
        return false;
    }
    return true;
}

class History {
private:
    struct Node {
        std::string record;
        Node* next;
        Node(const std::string& text) : record(text), next(nullptr) {}
    };
    Node* head;
public:
    History() : head(nullptr) {}
    History(const History&) = delete;
    History& operator=(const History&) = delete;
    ~History() { clear(); }
    void add(const std::string& record) {
        Node* node = new Node(record);
        node->next = head;
        head = node;
    }
    void show() const {
        if (!head) {
            std::cout << MENU << "История пока пуста.\n" << RESET;
            return;
        }
        line('-', 40);
        std::cout << TITLE << "          ИСТОРИЯ ВЫЧИСЛЕНИЙ\n" << RESET;
        line('-', 40);
        const Node* current = head;
        while (current) {
            std::cout << "  " << current->record << '\n';
            current = current->next;
        }
        line('-', 40);
    }
    void save(const std::string& filename) const {
        std::ofstream file(filename.c_str());
        if (!file) {
            std::cout << ERR << "Не удалось сохранить историю.\n" << RESET;
            return;
        }
        const Node* current = head;
        while (current) {
            file << current->record << '\n';
            current = current->next;
        }
    }
    void load(const std::string& filename) {
        std::ifstream file(filename.c_str());
        if (!file) return;
        std::string lineStr;
        while (std::getline(file, lineStr)) {
            if (!lineStr.empty()) add(lineStr);
        }
    }
    void clear() {
        while (head) {
            Node* old = head;
            head = head->next;
            delete old;
        }
    }
};

class Calculator {
private:
    History history;
    void remember(const std::string& expression, double result) {
        std::ostringstream out;
        out << expression << " = " << std::setprecision(12) << result;
        history.add(out.str());
    }
    void binaryOperation(char op) {
        double a = 0.0, b = 0.0, result = 0.0;
        if (!readNumber("Введите первое число: ", a)) return;
        if (!readNumber("Введите второе число: ", b)) return;
        switch (op) {
            case '+': result = a + b; break;
            case '-': result = a - b; break;
            case '*': result = a * b; break;
            case '/':
                if (b == 0.0) {
                    std::cout << ERR << "Ошибка: деление на ноль невозможно.\n" << RESET;
                    return;
                }
                result = a / b;
                break;
            case '^': result = std::pow(a, b); break;
            default: return;
        }
        if (!std::isfinite(result)) {
            std::cout << ERR << "Ошибка: результат не является конечным числом.\n" << RESET;
            return;
        }
        std::ostringstream expression;
        expression << a << " " << op << " " << b;
        std::cout << OK << "Результат: " << std::setprecision(12) << result << '\n' << RESET;
        remember(expression.str(), result);
    }
    void unaryOperation(int choice) {
        double x = 0.0, result = 0.0;
        if (!readNumber("Введите число: ", x)) return;
        std::string expression;
        switch (choice) {
            case 6:
                if (x < 0.0) {
                    std::cout << ERR << "Ошибка: нельзя извлечь корень из отрицательного числа.\n" << RESET;
                    return;
                }
                result = std::sqrt(x);
                expression = "sqrt(" + std::to_string(x) + ")";
                break;
            case 7:
                result = std::sin(x * PI / 180.0);
                expression = "sin(" + std::to_string(x) + " deg)";
                break;
            case 8:
                result = std::cos(x * PI / 180.0);
                expression = "cos(" + std::to_string(x) + " deg)";
                break;
            case 9:
                if (std::fabs(std::cos(x * PI / 180.0)) < 1e-12) {
                    std::cout << ERR << "Ошибка: тангенс не определён.\n" << RESET;
                    return;
                }
                result = std::tan(x * PI / 180.0);
                expression = "tan(" + std::to_string(x) + " deg)";
                break;
            case 10:
                if (x <= 0.0) {
                    std::cout << ERR << "Ошибка: аргумент логарифма должен быть > 0.\n" << RESET;
                    return;
                }
                result = std::log10(x);
                expression = "log10(" + std::to_string(x) + ")";
                break;
            default: return;
        }
        if (!std::isfinite(result)) {
            std::cout << ERR << "Ошибка вычисления.\n" << RESET;
            return;
        }
        std::cout << OK << "Результат: " << std::setprecision(12) << result << '\n' << RESET;
        remember(expression, result);
    }
public:
    void run() {
        history.load("history.txt");
        bool running = true;
        while (running) {
            line('=', 42);
            std::cout << TITLE << "             КАЛЬКУЛЯТОР\n" << RESET;
            line('=', 42);
            std::cout << MENU
                      << "  1. Сложение\n"
                      << "  2. Вычитание\n"
                      << "  3. Умножение\n"
                      << "  4. Деление\n"
                      << "  5. Возведение в степень\n"
                      << "  6. Квадратный корень\n"
                      << "  7. Синус (градусы)\n"
                      << "  8. Косинус (градусы)\n"
                      << "  9. Тангенс (градусы)\n"
                      << " 10. Десятичный логарифм\n"
                      << " 11. Показать историю\n"
                      << "  0. Выход\n"
                      << RESET;
            line('-', 42);
            std::cout << "Выберите действие: ";
            std::string lineStr;
            if (!std::getline(std::cin, lineStr)) break;
            std::stringstream input(lineStr);
            int choice = -1;
            char extra;
            if (!(input >> choice) || (input >> extra)) {
                std::cout << ERR << "Ошибка: введите номер пункта меню.\n" << RESET;
                continue;
            }
            if (choice >= 1 && choice <= 5) {
                const char ops[] = {'+', '-', '*', '/', '^'};
                binaryOperation(ops[choice - 1]);
            } else if (choice >= 6 && choice <= 10) {
                unaryOperation(choice);
            } else if (choice == 11) {
                history.show();
            } else if (choice == 0) {
                history.save("history.txt");
                std::cout << OK << "История сохранена. До свидания!\n" << RESET;
                running = false;
            } else {
                std::cout << ERR << "Такого пункта меню нет.\n" << RESET;
            }
        }
    }
};

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    initColors();
    Calculator calculator;
    calculator.run();
    return 0;
}
