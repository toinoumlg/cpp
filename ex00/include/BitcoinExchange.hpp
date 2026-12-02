#ifndef BITCOIN_EXCHANGE_HPP
#define BITCOIN_EXCHANGE_HPP

#include <map>
#include <ostream>
#include <stdexcept>
#include <string>

class BitcoinExchange {
   public:
	class Date {
	   public:
		Date();
		Date(const Date&);
		Date(const std::string&);
		Date& operator=(const Date&);
		~Date();

		bool IsValid() const;
		bool operator==(const Date&) const;
		bool operator!=(const Date&) const;
		bool operator<(const Date&) const;

		std::string ToString() const;

	   private:
		short _year;
		short _month;
		short _day;
	};

	BitcoinExchange();
	BitcoinExchange(const BitcoinExchange&);
	BitcoinExchange& operator=(const BitcoinExchange&);
	~BitcoinExchange();

	void Compute(const char*) const;

   private:
	double GetClosest(const Date&) const;

	std::map<Date, double> _dates;
};

std::ostream& operator<<(std::ostream&, const BitcoinExchange::Date&);

#endif
