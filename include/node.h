#pragma once
#include <memory>
#include <stdexcept>
#include <string>

class MathError : public std::runtime_error
{
public:
	explicit MathError(const std::string& message) : std::runtime_error(message) {}
};

using UnaryFunction = double (*)(double);

enum class NodeType
{
	CONSTANT,
	VARIABLE,
	ADD,         // l + r
	SUBTRACT,    // l - r
	MULTIPLY,    // l * r
	DIVIDE,      // l / r
	POWER,       // l ^ r
	NEGATE,      // -l
	FUNCTION     // function(l)
};

struct Node;
using NodePtr = std::unique_ptr<Node>;

struct Node
{
	NodeType      type;
	double        value    = 0;
	UnaryFunction function = nullptr;
	NodePtr       l, r;

	explicit Node(NodeType t, NodePtr left = nullptr, NodePtr right = nullptr)
		: type(t), l(std::move(left)), r(std::move(right)) {
	}

	double eval(double x) const;

private:
	double compute(double x) const;
};

NodePtr makeConstant(double value);
NodePtr makeVariable();
NodePtr makeNegate(NodePtr operand);
NodePtr makeFunction(UnaryFunction function, NodePtr argument);
NodePtr makeBinary(NodeType type, NodePtr left, NodePtr right);
