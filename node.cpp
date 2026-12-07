#include "include/node.h"
#include <cmath>

namespace
{
	// if it doesnt depend on x, eval now
	NodePtr fold(NodePtr node)
	{
		const bool leftIsConstant = node->l->type == NodeType::CONSTANT;
		const bool rightIsConstant = !node->r || node->r->type == NodeType::CONSTANT;
		if (leftIsConstant && rightIsConstant) return makeConstant(node->eval(0));

		return node;
	}
}

double Node::eval(double x) const
{
	const double result = compute(x);
	if (std::isnan(result)) throw MathError("undefined result");
	if (std::isinf(result)) throw MathError("result is infinite");
	return result;
}

double Node::compute(double x) const
{
	switch (type)
	{
	case NodeType::CONSTANT: return value;
	case NodeType::VARIABLE: return x;
	case NodeType::ADD:      return l->eval(x) + r->eval(x);
	case NodeType::SUBTRACT: return l->eval(x) - r->eval(x);
	case NodeType::MULTIPLY: return l->eval(x) * r->eval(x);
	case NodeType::DIVIDE:
	{
		const double dividend = l->eval(x);
		const double divisor  = r->eval(x);
		if (divisor == 0) throw MathError("division by zero");
		return dividend / divisor;
	}
	case NodeType::POWER:    return std::pow(l->eval(x), r->eval(x));
	case NodeType::NEGATE:   return -l->eval(x);
	case NodeType::FUNCTION: return function(l->eval(x));
	}
	return 0;   // compiler error
}

NodePtr makeConstant(double value)
{
	auto node = std::make_unique<Node>(NodeType::CONSTANT);
	node->value = value;
	return node;
}

NodePtr makeVariable()
{
	return std::make_unique<Node>(NodeType::VARIABLE);
}

NodePtr makeNegate(NodePtr operand)
{
	return fold(std::make_unique<Node>(NodeType::NEGATE, std::move(operand)));
}

NodePtr makeFunction(UnaryFunction function, NodePtr argument)
{
	auto node = std::make_unique<Node>(NodeType::FUNCTION, std::move(argument));
	node->function = function;
	return fold(std::move(node));
}

NodePtr makeBinary(NodeType type, NodePtr left, NodePtr right)
{
	return fold(std::make_unique<Node>(type, std::move(left), std::move(right)));
}
