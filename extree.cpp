#include "include/extree.h"

ExpressionTree::ExpressionTree(std::string_view expression)
	: root(parse(expression))
{
}
