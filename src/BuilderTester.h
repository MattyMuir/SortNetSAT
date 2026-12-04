#pragma once
#include <atomic>

#include "PrefixSet.h"

struct TesterParams
{
	size_t totalMoieties;
	size_t sampleSetSize;
};

class BuilderTester
{
public:
	BuilderTester(uint8_t n_, uint8_t d_, bool symmetric_, const PrefixSet& prefixes);

	void Test(const TesterParams& params_);

protected:
	uint8_t n, d;
	bool symmetric;
	const PrefixSet& globalPrefixes;

	TesterParams params;
	std::atomic<size_t> numBuildsStarted;

	std::vector<const Network*> RandomPrefixSubset();
	size_t ComputeNumSubsumed(const std::vector<uint64_t>& moiety);
	void TestThread();
};