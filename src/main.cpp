#include <iostream>
#include <print>
#include <random>
#include <algorithm>
#include <numeric>

#include "BuilderTester.h"
#include "MoietyBuilder.h"

void MoietyTest()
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

int main()
{
	// Parameters
	uint8_t n = 18;
	uint8_t d = 7;
	bool symmetric = true;
	PrefixSet allPrefixes{ "C:\\Users\\matty\\source\\repos\\SortNetSAT\\prefixes\\18_3_sym.txt" };

	// Choose random subset of prefixes
	static std::mt19937_64 gen{ 0 };
	std::vector<size_t> idxs(allPrefixes.Size());
	std::iota(idxs.begin(), idxs.end(), 0);
	std::shuffle(idxs.begin(), idxs.end(), gen);
	idxs.resize(5000);
	std::vector<const Network*> sampleSet;
	for (size_t idx : idxs)
		sampleSet.push_back(&allPrefixes[idx]);

	MoietyBuilder builder{ n, d, symmetric, sampleSet, true };
	auto moiety = builder.Build();
}