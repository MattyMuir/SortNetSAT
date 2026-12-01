#include "PairfulBuilder.h"

#include <print>
#include <random>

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
		std::println("SAT: |X| = {}", X.size());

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

std::optional<uint64_t> PairfulBuilder::ChooseNewInput() const
{
	struct InputCost
	{
		uint64_t windowWidth, similarity;
		auto operator<=>(const InputCost& other) const = default;
	};
	auto scoreInput = [&, this](uint64_t x) {
		static std::mt19937_64 gen{ 0 };

		uint64_t pairsViolated = NumViolatedOpairs(x);
		uint64_t similarity = ComputeSimilarity(x);
		uint64_t windowWidth = WindowWidth(n, x);
		uint64_t random = gen();
		return InputCost{ windowWidth, similarity };
		};

	Network postfix = ReconstructPostfix();
	std::optional<uint64_t> bestElement = std::nullopt;
	InputCost bestCost{ UINT64_MAX, UINT64_MAX };
	for (uint64_t x = 0; x < (1ULL << n); x++)
	{
		InputCost cost = scoreInput(x);
		if (cost > bestCost) continue;
		if (IsSorted(n, postfix(x))) continue;

		bestElement = x;
		bestCost = cost;
	}

	std::println("Adding {:0>{}b}   width: {}   violated: {} pairs",
		*bestElement,
		n,
		bestCost.windowWidth,
		"?");

	return bestElement;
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