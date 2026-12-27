#include <iostream>
#include <print>
#include <random>
#include <algorithm>
#include <numeric>

#include "BuilderTester.h"
#include "MoietyBuilder.h"
#include "Prefixes/prefixes.h"
#include "IncrementalExtender.h"
#include "SimpleExtender.h"
#include "Timer.h"
#include "Prefixes/PrefixGenerator.h"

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
	uint8_t n = 18;
	auto allPrefixes = ParsePrefixFile("C:\\Users\\matty\\source\\repos\\SortNetSAT\\prefixes\\BZ_18.txt");

	std::ranges::sort(allPrefixes, {}, [n](const Network& prefix) { return FactoredOutputSet{ prefix, n }.Size(); });

	Network bestPrefix = allPrefixes[1];
	FactoredOutputSet bestOutputs{ bestPrefix, n };

#if 0
	size_t fewestOutputs = SIZE_MAX;
	Network bestLayer{};
	size_t numVisited = 0;
	ForEachLayer(n, [&](const Network& layer) {
		if (layer.size() != (n / 2)) return;

		FactoredOutputSet newOutputs{ bestOutputs };
		newOutputs.ApplyCEs(layer);
		size_t numOutputs = newOutputs.Size();

		if (numOutputs < fewestOutputs)
		{
			fewestOutputs = numOutputs;
			bestLayer = layer;
			std::println("\n{}: {}", fewestOutputs, layer);
		}

		numVisited++;
		if (numVisited % 1000 == 0)
			std::print("Progress: {:.5f}%\r", (double)numVisited / 34'459'425 * 100.0);
		});
#endif

	bestPrefix += ParseNetwork("[(0,2),(1,3),(4,13),(5,12),(6,8),(7,9),(10,11),(14,16),(15,17)]");
	IncrementalExtender extender{ n, 7, false, bestPrefix, true };

	TIMER(t);
	bool extendable = extender.Extend();
	STOP_LOG(t);

	std::println("{}", extendable ? "SAT" : "UNSAT");

	if (extendable)
		std::println("{:l}", extender.GetNetwork());
}

int main()
{
	Expression expr;
	Literal v = expr.NextVar();
	expr.AddClause({ v });

	auto numVars = expr.NumVars();
}