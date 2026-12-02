#include <iostream>

#include "BitcoinExchange.hpp"

int main(int ac, char** av) {
	try {
		if (ac != 2)
			throw std::invalid_argument("could not open file.");

		const BitcoinExchange btc;
		btc.Compute(av[1]);
		return 0;
	} catch (std::exception& e) {
		std::cout << "Error: " << e.what() << std::endl;
		return 1;
	}
}
