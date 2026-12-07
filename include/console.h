#pragma once

#include "extree.h"
#include <string>

class Console
{
public:
    void run();

private:
    void clear();
    bool readLine(std::string& out);
    void evaluateWithVariable(ExpressionTree& tree);
    bool parseNumber(const std::string& text, double& out);
    void showResult(double value);
    void showError(const std::string& message);
    void showParseError(const std::string& input, const ParseError& error);
    void waitForEnter();
};