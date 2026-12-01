#include <fstream>
#include <print>
#include <random>
#include <numeric>
#include <algorithm>

#include <subsumption.h>

#include "PairfulBuilder.h"
#include "PrefixSet.h"
#include "UnextendableSetBuilder.h"

void SaveSet(const std::string& filepath, const std::vector<uint64_t>& X)
{
	std::ofstream file{ filepath };
	for (uint64_t x : X)
		file << x << '\n';
}

std::vector<uint64_t> LoadSet(const std::string& filepath)
{
	std::ifstream file{ filepath };

	std::string line;
	std::vector<uint64_t> X;
	while (std::getline(file, line))
		X.push_back(std::stoull(line));

	return X;
}

void PropagateMoiety(PrefixSet& prefixes, const std::vector<uint64_t>& moiety, uint8_t n, bool symmetric)
{
	SubsumptionSolver solver{ n, symmetric };

	size_t numSubsumed = 0;
	for (size_t prefixIdx = 0; prefixIdx < prefixes.Size(); prefixIdx++)
	{
		// Skip already-unextendable prefixes
		if (prefixes.State(prefixIdx) != PrefixSet::Unknown) continue;

		// Get outputs of other prefix
		const Network& otherPrefix = prefixes[prefixIdx];
		std::vector<uint64_t> otherOutputs = FactoredOutputSet{ otherPrefix, n }.ToVector();

		// Check for subsumption
		auto result = solver.Solve(moiety, otherOutputs, 1, otherPrefix);
		if (result == DoesSubsume)
		{
			prefixes.SetStatus(prefixIdx, false);
			numSubsumed++;
		}
		std::print("{}/{}\r", numSubsumed, prefixIdx + 1);
	}
	std::println();
}

size_t NumOPairs(const std::vector<uint64_t>& X, uint8_t n)
{
	// Initialize ordered-pair masks
	// Bit j in opairs[i] indicates if (i, j) is an ordered pair
	std::vector<uint64_t> opairs(n);
	for (uint8_t i = 0; i < n; i++)
		opairs[i] = (((uint64_t)-1) << (i + 1)) & ((1ULL << n) - 1);

	// Update opairs for each element in X
	for (uint64_t x : X)
	{
		uint64_t bits = x;
		while (bits)
		{
			int i = std::countr_zero(bits);
			bits &= bits - 1;
			opairs[i] &= x;
		}
	}

	size_t numOpairs = 0;
	for (uint64_t mask : opairs)
		numOpairs += std::popcount(mask);
	return numOpairs;
}

std::vector<const Network*> RandomSubset(const PrefixSet& prefixes, size_t size)
{
	static std::mt19937_64 gen{ 123456 };
	std::vector<size_t> idxs(prefixes.Size());
	std::iota(idxs.begin(), idxs.end(), 0);
	std::shuffle(idxs.begin(), idxs.end(), gen);

	idxs.resize(size);
	std::vector<const Network*> subset;
	for (size_t idx : idxs)
		subset.emplace_back(&prefixes[idx]);

	return subset;
}

std::vector<std::vector<size_t>> NumViolations(const std::vector<uint64_t>& X, uint8_t n)
{
	std::vector<std::vector<size_t>> numViolations(n, std::vector<size_t>(n));
	for (uint64_t x : X)
	{
		for (uint8_t i = 0; i < n; i++)
		{
			for (uint8_t j = 0; j < n; j++)
			{
				bool xi = (x >> i) & 1ULL;
				bool xj = (x >> j) & 1ULL;
				if (xi && !xj) numViolations[i][j]++;
			}
		}
	}

	return numViolations;
}

void LogViolations(const std::vector<uint64_t>& X, uint8_t n)
{
	struct Pair { uint8_t i, j; };

	auto numViolations = NumViolations(X, n);

	std::vector<std::pair<Pair, size_t>> labelled;
	for (uint8_t i = 0; i < n; i++)
		for (uint8_t j = i + 1; j < n; j++)
			labelled.emplace_back(Pair{ i, j }, numViolations[i][j]);

	std::ranges::sort(labelled, {}, [](const auto& x) { return x.second; });
	for (const auto& [pair, count] : labelled)
		std::println("({:<3}, {:>3}): {}", pair.i, pair.j, count);
}

int main()
{
	PairfulBuilder builder{ 18, 7, true };
	auto X = builder.Build();
	SaveSet("moiety_plain_window.txt", X);

	/*
	PrefixSet prefixes{ "C:\\Users\\matty\\source\\repos\\SortNetSAT\\prefixes\\18_3_sym.txt" };
	auto subset = RandomSubset(prefixes, 5'000);
	UnextendableSetBuilder builder{ 18, 7, true, subset, true };
	auto X = builder.Build();
	SaveSet("moiety2.txt", X);
	*/

	/*
	auto X = LoadSet("moiety2.txt");
	std::println("|X| = {}", X.size());
	std::println("Num Opairs = {}", NumOPairs(X, 18));
	PrefixSet prefixes{ "C:\\Users\\matty\\source\\repos\\SortNetSAT\\prefixes\\18_3_sym.txt" };
	PropagateMoiety(prefixes, X, 18, true);
	*/
}