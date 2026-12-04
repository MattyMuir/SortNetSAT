#include <iostream>
#include <print>

#include "BuilderTester.h"

int main()
{
	// Load prefixes
	PrefixSet allPrefixes{ "C:\\Users\\matty\\source\\repos\\SortNetSAT\\prefixes\\16_3_sym.txt" };
	std::println("Loaded {} prefixes", allPrefixes.Size());
	std::cout.flush();

	// Initialize tester object
	uint8_t n = 16;
	uint8_t d = 5;
	bool symmetric = true;
	BuilderTester tester{ n, d, symmetric, allPrefixes };

	// Launch test
	TesterParams params{
		.totalMoieties = 1000,
		.sampleSetSize = 5000
	};
	tester.Test(params);
}