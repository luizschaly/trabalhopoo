#include "include/console.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace C
{
    constexpr const char* RESET = "\033[0m";
    constexpr const char* BOLD = "\033[1m";
    constexpr const char* CYAN = "\033[36m";
    constexpr const char* GREEN = "\033[32m";
    constexpr const char* RED = "\033[31m";
    constexpr const char* GRAY = "\033[90m";
    constexpr const char* YELLOW = "\033[33m";
}

void Console::run()
{
    while (true)
    {
        clear();
        std::cout << C::BOLD << C::CYAN << "Type an expression (or 'exit' to quit):" << C::RESET << '\n';

        std::string input;
        if (!readLine(input) || input == "exit")
            return;

        try
        {
            ExpressionTree tree(input);

            if (tree.hasVariable())
            {
                evaluateWithVariable(tree);
            }
            else
            {
                showResult(tree.eval(0));
                waitForEnter();
            }
        }
        catch (const ParseError& e)
        {
            showParseError(input, e);
            waitForEnter();
        }
        catch (const std::exception& e)
        {
            showError(e.what());
            waitForEnter();
        }
    }
}

void Console::clear()
{
    std::cout << "\033[2J\033[H";
}

bool Console::readLine(std::string& out)
{
    if (!std::getline(std::cin, out))
        return false;

    const char* blanks = " \t\r\n";
    const std::size_t first = out.find_first_not_of(blanks);
    if (first == std::string::npos)
    {
        out.clear();
        return true;
    }
    out = out.substr(first, out.find_last_not_of(blanks) - first + 1);
    return true;
}

void Console::evaluateWithVariable(ExpressionTree& tree)
{
    while (true)
    {
        std::cout << C::BOLD << C::YELLOW << "Enter a value for x (or 'exit' for a new expression): " << C::RESET;

        std::string input;
        if (!readLine(input) || input == "exit")
            return;

        double x;
        if (!parseNumber(input, x))
        {
            showError("'" + input + "' is not a valid number.");
            continue;
        }

        try
        {
            showResult(tree.eval(x));
        }
        catch (const MathError& e)
        {
            showError(e.what());
        }
    }
}

bool Console::parseNumber(const std::string& text, double& out)
{
    const char* first = text.data();
    const char* last = first + text.size();
    if (first != last && *first == '+' && first + 1 != last && first[1] != '-')
        ++first;

    const auto [end, error] = std::from_chars(first, last, out, std::chars_format::general);
    return error == std::errc() && end == last && std::isfinite(out);
}

void Console::showResult(double value)
{
    if (value == 0) value = 0;
    std::cout << C::BOLD << C::GREEN << "Result: " << std::setprecision(12) << value << C::RESET << '\n';
}

void Console::showError(const std::string& message)
{
    std::cout << C::BOLD << C::RED << "Error: " << message << C::RESET << '\n';
}

void Console::showParseError(const std::string& input, const ParseError& error)
{
    if (input.size() <= 200)
    {
        std::cout << "  " << input << '\n';
        std::cout << "  " << std::string(std::min(error.position(), input.size()), ' ') << C::BOLD << C::RED << '^' << C::RESET << '\n';
    }
    showError(error.what());
}

void Console::waitForEnter()
{
    std::cout << C::BOLD << C::GRAY << "Press Enter to continue..." << C::RESET << '\n';
    std::string ignored;
    std::getline(std::cin, ignored);
}