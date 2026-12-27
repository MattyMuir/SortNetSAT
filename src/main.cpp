#include <iostream>
#include <print>

#include "BuilderTester.h"
#include "SimpleExtender.h"
#include "IncrementalExtender.h"

void MoietyTest()
{
	// Load prefixes
	//PrefixSet allPrefixes{ "./prefixes/18_3_sym.txt" };
	PrefixSet allPrefixes{ "C:\\Users\\matty\\source\\repos\\SortNetSAT\\prefixes\\18_3_sym.txt" };
	std::println("Loaded {} prefixes", allPrefixes.Size());
	std::cout.flush();

	// Initialize tester object
	uint8_t n = 18;
	uint8_t d = 7;
	bool symmetric = true;
	BuilderTester tester{ n, d, symmetric, allPrefixes };

	// Launch test
	TesterParams params{
		.totalMoieties = 1000,
		.sampleSetSize = 1000
	};
	tester.Test(params);
}

int main()
{
	uint8_t n = 16;
	uint8_t d = 7;
	bool symmetric = true;
	Network prefix = ParseNetwork(R"(
		[(0,5),(1,4),(2,12),(3,13),(6,7),(8,9),(10,15),(11,14)]
		[(0,2),(1,10),(3,6),(4,7),(5,14),(8,11),(9,12),(13,15)]
		)");

	IncrementalExtender extender{ n, d, symmetric, prefix, true };
	bool extendable = extender.Extend();
	std::println("\n{}", extendable ? "SAT" : "UNSAT");

	if (extendable)
	{
		Network network = extender.GetNetwork();
		std::println("{:l}", network);
		std::println("Num outputs: {}", FactoredOutputSet{ network, n }.Size());
	}
}