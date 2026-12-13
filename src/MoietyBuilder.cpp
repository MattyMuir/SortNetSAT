#include "MoietyBuilder.h"

#include <print>
#include <iostream>
#include <random>
#include <algorithm>
#include <unordered_set>
#include <numeric>

#include "Timer.h"
#include "Prefixes/prefixes.h"

MoietyBuilder::MoietyBuilder(uint8_t n_, uint8_t d_, bool symmetric_, const std::vector<const Network*>& prefixes, bool logging_)
	: n(n_), d(d_), symmetric(symmetric_), logging(logging_),
	generator(n, d, symmetric), subSolver(n, symmetric)
{
	// Compute prefix outputs
	for (const Network* prefix : prefixes)
	{
		prefixOutputs.emplace_back(FactoredOutputSet{ *prefix, n}.ToVector());
		std::ranges::sort(prefixOutputs.back());
	}

	// Initialize global state
	subsumed.assign(prefixes.size(), true);
	numSubsumed = prefixes.size();
	InitializeWitnesses(prefixes);
}

std::vector<uint64_t> MoietyBuilder::Build()
{
	// Initialize formula generator and solver
	generator.Generate();
	LoadExpressionMinisat(satSolver, generator.GetExpression());

	for (;;)
	{
		// Solve the CNF formula
		if (!IsSAT())
		{
			if (logging) std::println("UNSAT: |X| = {} solve took {}s", X.size(), lastSatTime);
			return X;
		}

		// Score every element for inclusion
		Timer timer;
		auto scores = ScoreElements();
		timer.Stop();
		totalScoreTime += timer.GetSeconds();
		if (logging) std::println("SAT: |X| = {} subsumes {} solve took {}s", X.size(), numSubsumed, lastSatTime);

		// Choose the highest scoring unsorted element
		auto newInput = ChooseNewInput(scores);
		if (!newInput) return {};

		// Add element to X and the formula
		AddNewInput(*newInput);
		UpdateWitnesses(*newInput);
		if (!numSubsumed) return {};
	}

	return X;
}

double MoietyBuilder::GetTotalSATTime() const
{
	return totalSatTime;
}

double MoietyBuilder::GetTotalScoreTime() const
{
	return totalScoreTime;
}

void MoietyBuilder::InitializeWitnesses(const std::vector<const Network*>& prefixes)
{
	Permutation identity(n);
	std::iota(identity.begin(), identity.end(), 0);
	witnessPerms.assign(prefixes.size(), identity);
}

bool MoietyBuilder::IsSAT()
{
	// Run and time the SAT solve
	Minisat::vec<Minisat::Lit> dummy;
	Timer timer;
	Minisat::lbool ret = satSolver.solveLimited(dummy);
	timer.Stop();

	// Update global stats
	lastSatTime = timer.GetSeconds();
	totalSatTime += lastSatTime;

	return ret == Minisat::l_True;
}

bool MoietyBuilder::SubsumedTrivially(size_t prefixIdx, uint64_t lastAdded) const
{
	uint64_t permuted = witnessPerms[prefixIdx](lastAdded);
	return std::ranges::binary_search(prefixOutputs[prefixIdx], permuted);
}

void MoietyBuilder::UpdateWitnesses(uint64_t lastAdded)
{
	for (size_t localIdx = 0; localIdx < prefixOutputs.size(); localIdx++)
	{
		if (!subsumed[localIdx]) continue;

		// Check if the previous witness perm is still valid after the last addition
		if (SubsumedTrivially(localIdx, lastAdded)) continue;

		// Run a full subsumption test and update the witness perm
		if (subSolver.Solve(X, prefixOutputs[localIdx]) == DoesSubsume)
		{
			witnessPerms[localIdx] = subSolver.GetPerm();
		}
		else
		{
			subsumed[localIdx] = false;
			numSubsumed--;
		}
	}
}

size_t MoietyBuilder::AccurateScore(uint64_t newInput)
{
	size_t score = 0;
	for (size_t localIdx = 0; localIdx < prefixOutputs.size(); localIdx++)
	{
		if (!subsumed[localIdx]) continue;
		if (SubsumedTrivially(localIdx, newInput)) { score++; continue; }

		X.push_back(newInput);
		if (subSolver.Solve(X, prefixOutputs[localIdx]) == DoesSubsume) score++;
		X.pop_back();
	}
	return score;
}

std::vector<size_t> MoietyBuilder::ScoreElements(void)
{
	std::vector<size_t> scores(1ULL << n);
	for (size_t localIdx = 0; localIdx < prefixOutputs.size(); localIdx++)
	{
		if (!subsumed[localIdx]) continue;

		// Update counters
		Permutation invPerm{ witnessPerms[localIdx] };
		invPerm.Invert();
		for (uint64_t bx : prefixOutputs[localIdx])
			scores[invPerm(bx)]++;
	}
	return scores;
}

Network MoietyBuilder::ReconstructPostfix() const
{
	auto [compMin, compMax] = generator.CompVarRange();
	std::vector<bool> assignment(compMax - compMin + 1);
	for (Literal v = compMin; v <= compMax; v++)
		assignment[v - compMin] = (satSolver.model[v - 1] == Minisat::l_True);
	return generator.ParseAssignment(assignment);
}

std::optional<uint64_t> MoietyBuilder::ChooseNewInput(const std::vector<size_t>& subScores)
{
	struct InputScore
	{
		size_t subScore;
		uint64_t negWindowWidth;
		auto operator<=>(const InputScore& other) const = default;
	};

	// Score all unsorted elements
	Network postfix = ReconstructPostfix();
	std::vector<std::pair<uint64_t, InputScore>> allScores;
	for (uint64_t x = 0; x < (1ULL << n); x++)
	{
		if (IsSorted(n, postfix(x))) continue;
		
		// Score element
		size_t subScore = subScores[x];
		uint64_t negWindowWidth = n - WindowWidth(n, x);
		InputScore score{ subScore, negWindowWidth };
		allScores.emplace_back(x, score);
	}
	if (allScores.empty()) return {};

	// Sort elements by score and select the best few
	std::ranges::sort(allScores, std::greater{}, [](const auto& pair) { return pair.second; });
	size_t rescoreNum = 5;
	if (allScores.size() > rescoreNum) allScores.resize(rescoreNum);

	for (const auto& [x, score] : allScores)
		std::println("{:0>{}b}: approx score {} neg-width {}", x, n, score.subScore, score.negWindowWidth);

	// Rescore elements
	for (auto& [x, score] : allScores)
		score.subScore = AccurateScore(x);

	std::println("==========");
	for (const auto& [x, score] : allScores)
		std::println("{:0>{}b}: actual score {} neg-width {}", x, n, score.subScore, score.negWindowWidth);

	// Choose the highest after rescoring
	auto [bestElement, bestScore] = std::ranges::max(allScores, {}, [](const auto& pair) { return pair.second; });
	return bestElement;
}

void MoietyBuilder::AddNewInput(uint64_t x)
{
	X.push_back(x);

	// Add new input to the generator
	const Expression& expr = generator.GetExpression();
	size_t numClausesBefore = expr.NumClauses();
	size_t varsBefore = expr.NumVars();
	generator.AddInput(x);

	// Add new variables to the solver
	size_t numVarsAdded = expr.NumVars() - varsBefore;
	for (size_t i = 0; i < numVarsAdded; i++)
		satSolver.newVar();

	// Add new clauses to the solver
	const auto& allClauses = expr.GetClauses();
	for (size_t i = numClausesBefore; i < allClauses.size(); i++)
		satSolver.addClause(ConvertClause(allClauses[i]));
}