#include "RPN.hpp"

#include <cctype>
#include <climits>
#include <exception>
#include <iostream>

RPN::RPN() {}

RPN::RPN(const RPN& other) : _stack(other._stack) {}

RPN& RPN::operator=(const RPN& other) {
	if (&other != this)
		_stack = other._stack;
	return *this;
}

RPN::~RPN() {}

static bool is_operand(char c) {
	return c == '*' || c == '/' || c == '+' || c == '-';
}

RPN::RPN(const char* str) {
	while (*str) {
		if (std::isspace(static_cast<unsigned char>(*str))) {
			str++;
			continue;
		}
		if (str[1] && !std::isspace(static_cast<unsigned char>(str[1])))
			throw std::exception();
		if (std::isdigit(static_cast<unsigned char>(*str)))
			_stack.push_back(*str - '0');
		else if (is_operand(*str))
			Process(*str);
		else
			throw std::exception();
		str++;
	}
	if (_stack.size() != 1)
		throw std::exception();
	std::cout << _stack.front() << std::endl;
}

void RPN::Process(char c) {
	if (_stack.size() < 2)
		throw std::exception();

	const long right = _stack.back();
	_stack.pop_back();
	const long left = _stack.back();
	_stack.pop_back();
	long result;

	switch (c) {
		case '*':
			result = left * right;
			break;
		case '/':
			if (right == 0)
				throw std::exception();
			result = left / right;
			break;
		case '-':
			result = left - right;
			break;
		case '+':
			result = left + right;
			break;
		default:
			throw std::exception();
	}
	if (result < INT_MIN || result > INT_MAX)
		throw std::exception();
	_stack.push_back(static_cast<int>(result));
}

int RPN::Result() const {
	if (_stack.size() != 1)
		throw std::exception();
	return _stack.front();
}