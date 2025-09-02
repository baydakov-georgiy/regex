CXX=g++
CXXFLAGS=-Wall -Wextra --std=c++11 -pedantic

lexer: lexer.cpp
	$(CXX) $(CXXFLAGS) lexer.cpp -g -o lexer && ./lexer

abc: abc.cpp
	$(CXX) $(CXXFLAGS) abc.cpp -o abc && ./abc

turnstile: turnstile.cpp
	$(CXX) $(CXXFLAGS) turnstile.cpp -o turnstile && ./turnstile
