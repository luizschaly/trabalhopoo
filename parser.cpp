#include "include/parser.h"
#include <cmath>
#include <numbers>
namespace
	{
	bool isDigit(char c)
	{
		if (c >= '0' && c <= '9')
			return true;
		return false;
	}
	bool isAlpha(char c)
	{
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))
			return true;
		return false;
	}
	bool isSpace(char c)
	{
		if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
			return true;
		return false;
	}
	bool isOpen(char c)
	{
		if (c == '(' || c == '[' || c == '{')
			return true;
		return false;
	}
	char closingFor(char open)
	{
		if (open == '(')
			return ')';
		if (open == '[')
			return ']';
		if (open == '{')
			return '}';
		return '\0';
	}
	enum class SymbolKind { VARIABLE, CONSTANT, FUNCTION };

	struct Symbol
	{
		std::string      name;
		SymbolKind       kind;
		double           value    = 0;        
		UnaryFunction    function = nullptr;   
	};

	Symbol variable(const std::string& name)                   { return { name, SymbolKind::VARIABLE }; }
	Symbol constant(const std::string& name, double value)     { return { name, SymbolKind::CONSTANT, value }; }
	Symbol function(const std::string& name, UnaryFunction f)  { return { name, SymbolKind::FUNCTION, 0, f }; }

	constexpr double DEG_TO_RAD = std::numbers::pi / 180.0;

	double normalizeDegrees(double v)
	{
		double angle = std::fmod(v, 360.0);
		if (angle < 0) angle += 360.0;
		return angle;
	}

	double sinDegrees(double v)
	{
		const double angle = normalizeDegrees(v);
		if (angle == 0 || angle == 180) return 0;
		if (angle == 90)  return 1;
		if (angle == 270) return -1;
		return std::sin(angle * DEG_TO_RAD);
	}

	double cosDegrees(double v)
	{
		const double angle = normalizeDegrees(v);
		if (angle == 90 || angle == 270) return 0;
		if (angle == 0)   return 1;
		if (angle == 180) return -1;
		return std::cos(angle * DEG_TO_RAD);
	}

	double tanDegrees(double v)
	{
		const double angle = normalizeDegrees(v);
		if (angle == 90 || angle == 270) return std::nan("");
		if (angle == 0 || angle == 180)  return 0;
		return std::tan(angle * DEG_TO_RAD);
	}

	const Symbol symbols[] =
	{
		variable("x"),

		constant("pi", std::numbers::pi),
		constant("e",  std::numbers::e),

		function("sin",    sinDegrees),
		function("cos",    cosDegrees),
		function("tan",    tanDegrees),

		function("arcsin", [](double v) { return std::asin(v) / DEG_TO_RAD; }),
		function("arccos", [](double v) { return std::acos(v) / DEG_TO_RAD; }),
		function("arctan", [](double v) { return std::atan(v) / DEG_TO_RAD; }),

		function("sqrt",   [](double v) { return std::sqrt(v); }),
		function("abs",    [](double v) { return std::fabs(v); }),
		function("exp",    [](double v) { return std::exp(v); }),
		function("ln",     [](double v) { return std::log(v); }),
		function("log",    [](double v) { return std::log10(v); }),
	};

	class Parser
	{
		std::string_view src;
		std::size_t pos = 0;

	public:
		explicit Parser(std::string_view source) : src(source) {}

		NodePtr parse()
		{
			NodePtr root = parseExpression();
			skipSpaces();
			if (pos != src.size()) failUnexpected(); 
			return root;
		}

	private:

		char current() const { return pos < src.size() ? src[pos] : '\0'; }

		void skipSpaces()
		{
			while (isSpace(current())) ++pos;
		}
		char peek()
		{
			skipSpaces();
			return current();
		}

		const Symbol* findSymbol() const
		{
			const Symbol* longest = nullptr;
			for (const Symbol& symbol : symbols)
			{
				const bool matches = src.substr(pos, symbol.name.size()) == symbol.name;
				const bool isLonger = !longest || symbol.name.size() > longest->name.size();
				if (matches && isLonger) longest = &symbol;
			}
			return longest;
		}

		[[noreturn]] void fail(const std::string& message) const
		{
			throw ParseError(message, pos);
		}

		[[noreturn]] void failUnexpected() const
		{
			if (pos >= src.size()) fail("unexpected end of expression");
			fail(std::string("unexpected '") + src[pos] + "'");
		}

		NodePtr parseExpression()
		{
			NodePtr left = parseTerm();
			for (char c = peek(); c == '+' || c == '-'; c = peek())
			{
				++pos;
				left = makeBinary(c == '+' ? NodeType::ADD : NodeType::SUBTRACT, std::move(left), parseTerm());
			}
			return left;
		}

		NodePtr parseTerm()
		{
			NodePtr left = parseUnary();
			while(true)
			{
				const char c = peek();
				if (c == '*' || c == '/')
				{
					++pos;
					left = makeBinary(c == '*' ? NodeType::MULTIPLY : NodeType::DIVIDE, std::move(left), parseUnary());
				}
				else if (isAlpha(c) || isOpen(c))   // 2x ou 2(x)
					left = makeBinary(NodeType::MULTIPLY, std::move(left), parsePower());
				else
					return left;
			}
		}

		NodePtr parseUnary()
		{
			const char c = peek();
			if (c != '-' && c != '+') return parsePower();

			++pos;
			NodePtr operand = parseUnary();
			return c == '-' ? makeNegate(std::move(operand)) : std::move(operand);
		}

		NodePtr parsePower()
		{
			NodePtr base = parsePrimary();
			if (peek() != '^') return base;

			++pos;

			return makeBinary(NodeType::POWER, std::move(base), parseUnary());
		}

		NodePtr parsePrimary()
		{
			const char c = peek();
			if (isDigit(c) || c == '.') return makeConstant(parseNumber());
			if (isOpen(c))              return parseGroup();
			if (isAlpha(c))             return parseName();
			failUnexpected();
		}

		double parseNumber()
		{
			double digits = 0;
			double scale  = 1;
			int    count  = 0;

			while (isDigit(current())) {
				char c = current();
				digits = digits * 10 + (c - '0'); // c-'0' converte str p int
				++pos;
				++count;
			}

			if (current() == '.')
				for (++pos; isDigit(current()); ++pos, ++count)
				{
					digits = digits * 10 + (current() - '0');
					scale *= 10;
				}

			if (count == 0) fail("expected a digit");  
			return digits / scale;
		}

		//()
		NodePtr parseGroup()
		{
			const char close = closingFor(src[pos]);
			++pos;
			NodePtr inner = parseExpression();
			if (peek() != close) fail(std::string("expected '") + close + "'");
			++pos;
			return inner;
		}

		//x, sin, pi, etc
		NodePtr parseName()
		{
			const Symbol* symbol = findSymbol();
			if (!symbol)
			{
				std::size_t end = pos;
				while (end < src.size() && isAlpha(src[end])) ++end;
				fail("unknown name '" + std::string(src.substr(pos, end - pos)) + "'");
			}
			pos += symbol->name.size();

			if (symbol->kind == SymbolKind::VARIABLE) return makeVariable();
			if (symbol->kind == SymbolKind::CONSTANT) return makeConstant(symbol->value);

			const char next = peek();
			if (symbol->name == "log" && (isDigit(next) || next == '.'))
				return parseLogWithBase();

			return makeFunction(symbol->function, parseArgument(symbol->name));
		}

		NodePtr parseLogWithBase()
		{
			const std::size_t basePosition = pos;
			const double base = parseNumber();
			if (base == 0 || base == 1)
			{
				pos = basePosition;
				fail("log base must be positive and different from 1");
			}
			NodePtr argument = parseArgument("log");

			if (base == 2)  return makeFunction([](double v) { return std::log2(v); },  std::move(argument));
			if (base == 10) return makeFunction([](double v) { return std::log10(v); }, std::move(argument));
			// logb(x) = ln(x) / ln(b)
			NodePtr lnArgument = makeFunction([](double v) { return std::log(v); }, std::move(argument));
			return makeBinary(NodeType::DIVIDE, std::move(lnArgument), makeConstant(std::log(base)));
		}

		NodePtr parseArgument(std::string_view functionName)
		{
			if (!isOpen(peek())) fail("expected '(' after " + std::string(functionName));
			return parseGroup();
		}
	};
}

NodePtr parse(std::string_view expression)
{
	return Parser(expression).parse();
}
