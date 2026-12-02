#ifndef RPN_H
#define RPN_H

#include <list>

class RPN {
   public:
	RPN();
	RPN(const RPN&);
	RPN& operator=(const RPN&);
	~RPN();

	RPN(const char*);
	int Result() const;

   private:
	void Process(char c);
	std::list<int> _stack;
};

#endif
