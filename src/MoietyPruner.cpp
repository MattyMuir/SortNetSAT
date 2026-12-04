#include "MoietyPruner.h"

#include <iostream>
#include <print>
#include <random>
#include <numeric>
#include <algorithm>

#include "Prefixes/prefixes.h"
#include "MoietyBuilder.h"

MoietyPruner::MoietyPruner(PrefixSet& prefixes, uint8_t n_, uint8_t d_, bool symmetric_, size_t desiredSize_)
	: globalPrefixes(prefixes), n(n_), d(d_), symmetric(symmetric_), desiredSize(desiredSize_) {}

void MoietyPruner::Prune()
{
	size_t numThreads = std::thread::hardware_concurrency() - 1;
	std::vector<std::thread> workers;
	for (size_t threadIdx = 0; threadIdx < numThreads; threadIdx++)
		workers.emplace_back([this]() { CheckWorker(); });

	std::jthread logger{ [this](std::stop_token st) { Logger(st); } };

	for (std::thread& worker : workers)
		worker.join();
}

std::vector<const Network*> MoietyPruner::GetRandomSubset(size_t maxSize) const
{
	// Produce a list of all prefix indices in a random order
	thread_local std::mt19937_64 gen{ std::random_device{}() };
	std::vector<size_t> idxs(globalPrefixes.Size());
	std::iota(idxs.begin(), idxs.end(), 0);
	std::shuffle(idxs.begin(), idxs.end(), gen);

	size_t otherSize = (globalPrefixes.NumRemaining() + 1) / 2;
	maxSize = std::min(maxSize, otherSize);

	// Select the first 'maxSize' prefixes which are not already unextendable
	std::vector<const Network*> prefixes;
	for (size_t prefixIdx : idxs)
	{
		if (globalPrefixes.State(prefixIdx) != PrefixSet::Unknown) continue;
		prefixes.push_back(&globalPrefixes[prefixIdx]);
		if (prefixes.size() == maxSize) break;
	}

	return prefixes;
}

void MoietyPruner::CheckWorker()
{
	while (globalPrefixes.NumRemaining() > desiredSize)
	{
		// Get a random subset and build an unextendable set
		auto prefixSubset = GetRandomSubset(5000);
		MoietyBuilder builder{ n, d, symmetric, prefixSubset, false };
		auto moiety = builder.Build();

		// Log result
		double satTime = builder.GetTotalSATTime();
		double scoreTime = builder.GetTotalScoreTime();
		if (moiety.empty())
			std::println("\nBuild failed   SAT/Score: {:.2f}/{:.2f}", satTime, scoreTime);
		else
			std::println("\nFound unextendable: |X| = {}   SAT/Score: {:.2f}/{:.2f}", moiety.size(), satTime, scoreTime);
		std::cout.flush();
		if (moiety.empty()) continue;

		SubsumptionSolver solver{ n, symmetric };
		for (size_t prefixIdx = 0; prefixIdx < globalPrefixes.Size(); prefixIdx++)
		{
			// Skip already-unextendable prefixes
			if (globalPrefixes.State(prefixIdx) != PrefixSet::Unknown) continue;

			// Get outputs of other prefix
			const Network& otherPrefix = globalPrefixes[prefixIdx];
			std::vector<uint64_t> otherOutputs = FactoredOutputSet{ otherPrefix, n }.ToVector();

			// Check for subsumption
			auto result = solver.Solve(moiety, otherOutputs, 1, otherPrefix);
			if (result == DoesSubsume)
				globalPrefixes.SetStatus(prefixIdx, false);
		}
	}
}

void MoietyPruner::Logger(std::stop_token st)
{
	while (!st.stop_requested())
	{
		std::print("Remaining: {}     \r", globalPrefixes.NumRemaining());
		std::cout.flush();
		std::this_thread::sleep_for(std::chrono::milliseconds{ 5000 });
	}
}