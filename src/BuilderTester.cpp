#include "BuilderTester.h"

#include <iostream>
#include <print>
#include <thread>
#include <random>
#include <numeric>
#include <algorithm>

#include "MoietyBuilder.h"
#include "Timer.h"

BuilderTester::BuilderTester(uint8_t n_, uint8_t d_, bool symmetric_, const PrefixSet& prefixes)
	: n(n_), d(d_), symmetric(symmetric_), globalPrefixes(prefixes) {}

void BuilderTester::Test(const TesterParams& params_)
{
	// Update state
	params = params_;
	numBuildsStarted = 0;

	// Log header
	std::println("|X|,numSubsumed,scoreTime,satTime,buildTime,propagateTime");
	std::cout.flush();

	// Launch tester threads
	std::vector<std::thread> threads;
	size_t numThreads = std::thread::hardware_concurrency();
	for (size_t threadIdx = 0; threadIdx < numThreads; threadIdx++)
		threads.emplace_back([this]() { TestThread(); });

	// Join tester threads
	for (auto& thread : threads) thread.join();
}

std::vector<const Network*> BuilderTester::RandomPrefixSubset()
{
	// Generate a randomly shuffled list of prefix indices
	thread_local std::mt19937_64 gen{ std::random_device{}() };
	std::vector<size_t> idxs(globalPrefixes.Size());
	std::iota(idxs.begin(), idxs.end(), 0);
	std::shuffle(idxs.begin(), idxs.end(), gen);

	// Extract the first `sampleSetSize` prefixes
	idxs.resize(params.sampleSetSize);
	std::vector<const Network*> subset;
	for (size_t idx : idxs)
		subset.emplace_back(&globalPrefixes[idx]);

	return subset;
}

size_t BuilderTester::ComputeNumSubsumed(const std::vector<uint64_t>& moiety)
{
	SubsumptionSolver solver{ n, symmetric };

	size_t numSubsumed = 0;
	for (size_t prefixIdx = 0; prefixIdx < globalPrefixes.Size(); prefixIdx++)
	{
		// Get outputs of other prefix
		const Network& otherPrefix = globalPrefixes[prefixIdx];
		std::vector<uint64_t> otherOutputs = FactoredOutputSet{ otherPrefix, n }.ToVector();

		// Check for subsumption
		auto result = solver.Solve(moiety, otherOutputs, 1, otherPrefix);
		if (result == DoesSubsume)
			numSubsumed++;
	}

	return numSubsumed;
}

void BuilderTester::TestThread()
{
	for (;;)
	{
		// Check if the desired number of moieties have already been built
		size_t moietyIdx = numBuildsStarted.fetch_add(1, std::memory_order_relaxed);
		if (moietyIdx >= params.totalMoieties) break;

		// Build a moiety
		auto sampleSet = RandomPrefixSubset();
		MoietyBuilder builder{ n, d, symmetric, sampleSet, false };
		Timer buildTimer;
		auto moiety = builder.Build();
		buildTimer.Stop();

		// Test the moiety
		Timer propagateTimer;
		size_t numSubsumed = ComputeNumSubsumed(moiety);
		propagateTimer.Stop();

		// Log result
		double scoreTime = builder.GetTotalScoreTime();
		double satTime = builder.GetTotalSATTime();
		double buildTime = buildTimer.GetSeconds();
		double propagateTime = propagateTimer.GetSeconds();
		std::println("{},{},{},{},{},{}",
			moiety.size(),
			numSubsumed,
			scoreTime,
			satTime,
			buildTime,
			propagateTime);
		std::cout.flush();
	}
}