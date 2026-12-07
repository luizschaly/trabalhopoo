#pragma once
#include <string_view>
#include "parser.h"


class ExpressionTree
{
	NodePtr root;

public:
	explicit ExpressionTree(std::string_view expression);
	double eval(double x) const { return root->eval(x); }
	bool hasVariable() const { return root->type != NodeType::CONSTANT; }
};
