#include "BitcoinExchange.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

BitcoinExchange::Date::Date() : _year(0), _month(0), _day(0) {}

BitcoinExchange::Date::Date(const Date& other)
    : _year(other._year), _month(other._month), _day(other._day) {}

BitcoinExchange::Date::Date(const std::string& date) {
	if (date.size() != 10 || date[4] != '-' || date[7] != '-')
		throw std::invalid_argument("invalid date format.");

	for (std::size_t i = 0; i < 10; ++i) {
		if (i == 4 || i == 7)
			continue;
		if (!std::isdigit(static_cast<unsigned char>(date[i])))
			throw std::invalid_argument("invalid date format.");
	}

	_year = static_cast<short>(std::strtol(date.c_str(), NULL, 10));
	_month = static_cast<short>(std::strtol(date.c_str() + 5, NULL, 10));
	_day = static_cast<short>(std::strtol(date.c_str() + 8, NULL, 10));

	if (!IsValid())
		throw std::invalid_argument("invalid date format.");
}
BitcoinExchange::Date& BitcoinExchange::Date::operator=(const Date& other) {
	if (this != &other) {
		_year = other._year;
		_month = other._month;
		_day = other._day;
	}
	return *this;
}

bool BitcoinExchange::Date::operator==(const Date& other) const {
	return _year == other._year && _month == other._month && _day == other._day;
}

bool BitcoinExchange::Date::operator!=(const Date& other) const {
	return !(*this == other);
}

// https://www.reddit.com/r/cpp_questions/comments/17wt3et/date_comparison_using_numbers/
bool BitcoinExchange::Date::operator<(const Date& other) const {
	if (_year != other._year)
		return _year < other._year;
	if (_month != other._month)
		return _month < other._month;
	return _day < other._day;
}

//  https://stackoverflow.com/questions/530614/print-leading-zeros-with-c-output-operator
std::string BitcoinExchange::Date::ToString() const {
	std::stringstream str;
	str << std::setw(4) << std::setfill('0') << _year << "-" << std::setw(2)
	    << std::setfill('0') << _month << "-" << std::setw(2)
	    << std::setfill('0') << _day;
	return str.str();
}

bool BitcoinExchange::Date::IsValid() const {
	const bool leap = _year % 400 == 0 || (_year % 4 == 0 && _year % 100 != 0);
	static const short days[] = {0,  31, 28, 31, 30, 31, 30,
	                             31, 31, 30, 31, 30, 31};

	if (_year < 1 || _month < 1 || _month > 12 || _day < 1)
		return false;
	if (_day > (_month == 2 && leap ? 29 : days[_month]))
		return false;

	return true;
}

BitcoinExchange::Date::~Date() {}

std::ostream& operator<<(std::ostream& s, const BitcoinExchange::Date& date) {
	return s << date.ToString();
}

static bool IsValidNumber(const std::string& str, bool allow_negative) {
	if (str.empty())
		return false;

	std::size_t i = 0;
	if (allow_negative && str[i] == '-')
		++i;

	bool has_digit = false;
	bool has_dot = false;

	for (; i < str.size(); ++i) {
		if (std::isdigit(static_cast<unsigned char>(str[i]))) {
			has_digit = true;
		} else if (str[i] == '.' && !has_dot) {
			has_dot = true;
		} else {
			return false;
		}
	}
	return has_digit;
}

BitcoinExchange::BitcoinExchange() {
	std::string buff;
	std::ifstream csv("data.csv", std::ios::in);
	if (!csv)
		throw std::runtime_error("could not open file.");
	if (!std::getline(csv, buff) || buff != "date,exchange_rate")
		throw std::runtime_error("invalid csv header.");

	while (std::getline(csv, buff)) {
		const std::size_t coma = buff.find(',');
		if (coma == std::string::npos)
			throw std::runtime_error("missing separator.");

		const Date date(buff.substr(0, coma));

		const std::string val_str = buff.substr(coma + 1);

		if (!IsValidNumber(val_str, false))
			throw std::runtime_error("invalid exchange value.");
		char* end = NULL;
		errno = 0;
		const double value = std::strtod(val_str.c_str(), &end);
		if (*end != 0 || errno == ERANGE || value < 0.0)
			throw std::runtime_error("invalid exchange value.");

		_dates[date] = value;
	}
	if (_dates.empty())
		throw std::runtime_error("empty database.");
}

BitcoinExchange::BitcoinExchange(const BitcoinExchange& other)
    : _dates(other._dates) {}

BitcoinExchange& BitcoinExchange::operator=(const BitcoinExchange& other) {
	if (&other != this)
		_dates = other._dates;
	return *this;
}

static std::runtime_error BadInput(const std::string& what) {
	std::stringstream ss;
	ss << "bad input => " << what;
	return std::runtime_error(ss.str());
}

static double CheckValue(const std::string& buff, const std::size_t sep) {
	std::string sub = buff.substr(sep);
	if (!IsValidNumber(sub, true))
		throw BadInput(buff);

	char* end = NULL;
	errno = 0;
	const double value = std::strtod(sub.c_str(), &end);
	if (*end != 0)
		throw BadInput(buff);
	if (sub[0] == '-' || value < 0.0)
		throw std::runtime_error("not a positive number.");
	if (errno == ERANGE || value > 1000.0)
		throw std::runtime_error("too large a number.");
	return value;
}

void BitcoinExchange::Compute(const char* file_path) const {
	std::string buff;
	std::ifstream input(file_path, std::ios::in);
	if (!input)
		throw std::runtime_error("could not open file.");

	if (!std::getline(input, buff) || buff != "date | value")
		throw std::runtime_error("invalid input header.");

	while (std::getline(input, buff)) {
		try {
			const std::size_t sep = buff.find(" | ");
			if (sep == std::string::npos)
				throw BadInput(buff);
			const Date date(buff.substr(0, sep));
			const double value = CheckValue(buff, sep + 3);
			const double real = GetClosest(date) * value;
			std::cout << std::setprecision(10) << date << " => " << value
			          << " = " << real << std::endl;
		} catch (const std::exception& e) {
			std::cout << "Error: " << e.what() << std::endl;
		}
	}
}

double BitcoinExchange::GetClosest(const Date& input) const {
	std::map<Date, double>::const_iterator it = _dates.lower_bound(input);
	if (it != _dates.end() && it->first == input)
		return it->second;
	if (it == _dates.begin())
		throw std::runtime_error("date too early.");
	return (--it)->second;
}

BitcoinExchange::~BitcoinExchange() {}
