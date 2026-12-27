#include <iostream>
#include <print>
#include <random>
#include <algorithm>
#include <numeric>

#include "BuilderTester.h"
#include "MoietyBuilder.h"
#include "Prefixes/PrefixGenerator.h"
#include "Prefixes/prefixes.h"
#include "Timer.h"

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
		.sampleSetSize = 100
	};
	tester.Test(params);
}

void Unsym18()
{
	uint8_t n = 12;
	uint8_t d = 3;
	bool symmetric = false;

	PrefixGenerator generator{ n, d, symmetric };
	generator.LoadPrevious(1, { PrefixBZ(n) });

	TIMER(t);
	auto allPrefixes = generator.GeneratePrefixes();
	STOP_LOG(t);
}