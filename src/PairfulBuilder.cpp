#include "PairfulBuilder.h"

#include <print>
#include <random>
#include <ranges>
#include <algorithm>

#include "Prefixes/prefixes.h"

PairfulBuilder::PairfulBuilder(uint8_t n_, uint8_t d_, bool symmetric_)
	: n(n_), d(d_), symmetric(symmetric_), opairs(n), generator(n_, d_, symmetric_)
{
	// Initialize ordered-pair masks
	// Bit j in opairs[i] indicates if (i, j) is an ordered pair
	for (uint8_t i = 0; i < n; i++)
		opairs[i] = (((uint64_t)-1) << (i + 1)) & ((1ULL << n) - 1);
}

std::vector<uint64_t> PairfulBuilder::Build()
{
	// Initialize formula generator and solver
	generator.Generate();
	LoadExpressionMinisat(solver, generator.GetExpression());

	for (;;)
	{
		// Solve the CNF formula
		if (!IsSAT())
		{
			std::println("UNSAT: |X| = {}", X.size());
			break;
		}
		std::println("SAT: |X| = {} cost = {}", X.size(), XCost());

		// Choose the highest scoring unsorted element
		auto newInput = ChooseNewInput();
		if (!newInput) return {};

		// Add element to X and the formula
		AddNewInput(*newInput);
	}

	return X;
}

bool PairfulBuilder::IsSAT()
{
	// Run the SAT solve
	Minisat::vec<Minisat::Lit> dummy;
	Minisat::lbool ret = solver.solveLimited(dummy);
	return ret == Minisat::l_True;
}

Network PairfulBuilder::ReconstructPostfix() const
{
	auto [compMin, compMax] = generator.CompVarRange();
	std::vector<bool> assignment(compMax - compMin + 1);
	for (Literal v = compMin; v <= compMax; v++)
		assignment[v - compMin] = (solver.model[v - 1] == Minisat::l_True);
	return generator.ParseAssignment(assignment);
}

size_t PairfulBuilder::NumViolatedOpairs(uint64_t x) const
{
	uint64_t bits = x;
	size_t numViolated = 0;
	while (bits)
	{
		int i = std::countr_zero(bits);
		bits &= bits - 1;

		uint64_t violatedMask = opairs[i] & ~x;
		numViolated += std::popcount(violatedMask);
	}

	return numViolated;
}

uint64_t PairfulBuilder::ComputeSimilarity(uint64_t x) const
{
	uint64_t similarity = 0;
	for (uint64_t other : X)
	{
		uint64_t matching = ~(x ^ other);
		similarity += std::popcount(matching);
	}
	return similarity;
}

uint64_t PairfulBuilder::XCost() const
{
	uint64_t cost = 0;
	for (uint64_t x : X)
	{
		uint64_t width = WindowWidth(n, x);
		cost += width * width;
	}
	return cost;
}

struct Candidate
{
	uint64_t x;
	double ranking = 0;
	uint64_t tmp;
};

void UpdateRanking(std::vector<Candidate>& candidates, double weight, const auto& proj)
{
	// Compute projections
	for (Candidate& candidate : candidates)
		candidate.tmp = proj(candidate.x);

	// Sort candidates
	std::ranges::sort(candidates, {}, [](const Candidate& c) { return c.tmp; });

	// Update rankings
	size_t rank = 0;
	for (size_t i = 1; i < candidates.size(); i++)
	{
		if (candidates[i].tmp > candidates[i - 1].tmp) rank = i;
		candidates[i].ranking += rank * weight;
	}
}

std::optional<uint64_t> PairfulBuilder::ChooseNewInput() const
{
	Network postfix = ReconstructPostfix();

	// Elements which are not sorted by the previous postfix are eligible candidates
	std::vector<Candidate> candidates;
	for (uint64_t x = 0; x < (1ULL << n); x++)
		if (!IsSorted(n, postfix(x)))
			candidates.emplace_back(x);
	if (candidates.empty()) return std::nullopt;

	// Update rankings
	UpdateRanking(candidates, 0.0, [this](uint64_t x) { return WindowWidth(n, x); });
	UpdateRanking(candidates, 1.0, [this](uint64_t x) { return NumViolatedOpairs(x); });
	UpdateRanking(candidates, 0.0, [this](uint64_t x) { return ComputeSimilarity(x); });

	static std::mt19937_64 gen{ 0 };
	std::ranges::shuffle(candidates, gen);

	// Get best candidate
	const Candidate& best = std::ranges::min(candidates, {}, [](const Candidate& c) { return c.ranking; });
	std::println("Adding {:0>{}b}", best.x, n);
	return best.x;
}

void PairfulBuilder::UpdateOpairs(uint64_t x)
{
	uint64_t bits = x;
	while (bits)
	{
		int i = std::countr_zero(bits);
		bits &= bits - 1;
		opairs[i] &= x;
	}
}

void PairfulBuilder::AddNewInput(uint64_t x)
{
	X.push_back(x);
	UpdateOpairs(x);

	// Add new input to the generator
	const Expression& expr = generator.GetExpression();
	size_t numClausesBefore = expr.NumClauses();
	size_t varsBefore = expr.NumVars();
	generator.AddInput(x);

	// Add new variables to the solver
	size_t numVarsAdded = expr.NumVars() - varsBefore;
	for (size_t i = 0; i < numVarsAdded; i++)
		solver.newVar();

	// Add new clauses to the solver
	const auto& allClauses = expr.GetClauses();
	for (size_t i = numClausesBefore; i < allClauses.size(); i++)
		solver.addClause(ConvertClause(allClauses[i]));
}