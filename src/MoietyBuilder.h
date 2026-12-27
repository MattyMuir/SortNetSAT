#include <optional>

#include <sortnetutils.h>
#include <subsumption.h>

#include "Solvers/solverconfig.h"
#include "FormulaGenerator.h"

class MoietyBuilder
{
public:
	MoietyBuilder(uint8_t n_, uint8_t d_, bool symmetric_, const std::vector<const Network*>& prefixes, bool logging_);

	std::vector<uint64_t> Build();
	double GetTotalSATTime() const;
	double GetTotalScoreTime() const;

protected:
	// Parameters
	uint8_t n, d;
	bool symmetric, logging;

	// Global state
	std::vector<std::vector<uint64_t>> prefixOutputs;
	std::vector<bool> subsumed;
	size_t numSubsumed;
	std::vector<Permutation> witnessPerms;
	FormulaGenerator generator;
	double lastSatTime, totalSatTime = 0.0, totalScoreTime = 0.0;
	DefaultSatSolver satSolver;
	SubsumptionSolver subSolver;
	std::vector<uint64_t> X;

	void InitializeWitnesses(const std::vector<const Network*>& prefixes);
	bool IsSAT();
	bool SubsumedTrivially(size_t prefixIdx, uint64_t lastAdded) const;
	void UpdateWitnesses(uint64_t lastAdded);
	size_t AccurateScore(uint64_t newInput);
	std::vector<size_t> ScoreElements();
	Network ReconstructPostfix() const;
	std::optional<uint64_t> ChooseNewInput(const std::vector<size_t>& subScores);
	void AddNewInput(uint64_t x);
};