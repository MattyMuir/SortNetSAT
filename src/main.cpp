#include <fstream>
#include <print>
#include <random>
#include <numeric>
#include <algorithm>
#include <atomic>
#include <iostream>
#include <thread>

#include <subsumption.h>

#include "Timer.h"
#include "PrefixSet.h"
#include "UnextendableSetBuilder.h"
#include "IncrementalExtender.h"

// === Parameters ===
static PrefixSet allPrefixes{ "./prefixes/18_3_sym.txt" };
uint8_t globalN = 18;
uint8_t globalD = 7;
bool globalSymmetric = true;
size_t numMoieties = 1000;
size_t builderSetSize = 5000;
// ==================

size_t PropagateMoiety(const PrefixSet& prefixes, const std::vector<uint64_t>& moiety, uint8_t n, bool symmetric)
{
	SubsumptionSolver solver{ n, symmetric };

	size_t numSubsumed = 0;
	for (size_t prefixIdx = 0; prefixIdx < prefixes.Size(); prefixIdx++)
	{
		// Get outputs of other prefix
		const Network& otherPrefix = prefixes[prefixIdx];
		std::vector<uint64_t> otherOutputs = FactoredOutputSet{ otherPrefix, n }.ToVector();

		// Check for subsumption
		auto result = solver.Solve(moiety, otherOutputs, 1, otherPrefix);
		if (result == DoesSubsume)
			numSubsumed++;

		//std::print("{}/{}\r", numSubsumed, prefixIdx + 1);
	}

	return numSubsumed;
}

std::vector<const Network*> RandomSubset(const PrefixSet& prefixes, size_t size)
{
	thread_local std::mt19937_64 gen{ std::random_device{}() };
	std::vector<size_t> idxs(prefixes.Size());
	std::iota(idxs.begin(), idxs.end(), 0);
	std::shuffle(idxs.begin(), idxs.end(), gen);

	idxs.resize(size);
	std::vector<const Network*> subset;
	for (size_t idx : idxs)
		subset.emplace_back(&prefixes[idx]);

	return subset;
}

void BuildAndTestMoiety(const std::vector<const Network*>& prefixes)
{
	// Build moiety
	UnextendableSetBuilder builder{ globalN, globalD, globalSymmetric, prefixes, false };
	auto moiety = builder.Build();
	
	// Propagate moiety
	Timer propagateTimer;
	size_t numSubsumed = PropagateMoiety(allPrefixes, moiety, globalN, globalSymmetric);
	propagateTimer.Stop();

	// Log result
	double scoreTime = builder.GetTotalScoreTime();
	double satTime = builder.GetTotalSATTime();
	double propagateTime = propagateTimer.GetSeconds();
	std::println("{},{},{},{},{}",
		moiety.size(),
		numSubsumed,
		scoreTime,
		satTime,
		propagateTime);
	std::cout.flush();
}

void BuildAndTestMoietyIncr(const Network& prefix)
{
	// Build moiety
	IncrementalExtender extender{ globalN, globalD, globalSymmetric, prefix, false };
	Timer satTimer;
	extender.Extend();
	satTimer.Stop();
	auto moiety = extender.GetIncludedInputs();

	// Propagate moiety
	Timer propagateTimer;
	size_t numSubsumed = PropagateMoiety(allPrefixes, moiety, globalN, globalSymmetric);
	propagateTimer.Stop();

	// Log result
	double satTime = satTimer.GetSeconds();
	double propagateTime = propagateTimer.GetSeconds();
	std::println("{},{},{},{},{}",
		moiety.size(),
		numSubsumed,
		"",
		satTime,
		propagateTime);
	std::cout.flush();
}

std::atomic<size_t> numStarted = 0;
void BuilderThread()
{
	thread_local std::mt19937_64 gen{ std::random_device{}() };
	std::uniform_int_distribution<size_t> dist{ 0, allPrefixes.Size() - 1 };

	for (;;)
	{
		size_t moietyIdx = numStarted.fetch_add(1, std::memory_order_relaxed);
		if (moietyIdx >= numMoieties) break;

		const Network& prefix = allPrefixes[dist(gen)];
		BuildAndTestMoietyIncr(prefix);
	}
}

int main()
{
	std::println("Loaded {} prefixes", allPrefixes.Size());
	std::println("|X|,numSubsumed,scoreTime,satTime,propagateTime");
	std::cout.flush();

	std::vector<std::thread> threads;
	size_t numThreads = std::thread::hardware_concurrency();
	for (size_t threadIdx = 0; threadIdx < numThreads; threadIdx++)
		threads.emplace_back(BuilderThread);

	for (auto& thread : threads) thread.join();
}