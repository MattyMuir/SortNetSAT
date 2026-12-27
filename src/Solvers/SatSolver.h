#pragma once
#include "Expression.h"

enum class SatResult { Sat, Unsat, Unknown };
enum class Verbosity { Silent, Progress, Debug };

class SatSolver
{
public:
	explicit SatSolver(const Expression& expr_);
	virtual ~SatSolver() = default;
	SatSolver(const SatSolver&) = delete;
	SatSolver& operator=(const SatSolver&) = delete;

	// Settings
	virtual void SetVerbosity(Verbosity level) = 0;

	// Solving
	SatResult SyncSolve();
	virtual bool ModelValue(Literal var) const = 0;

	// Returns model values for the range [vMin, vMax] inclusive
	std::vector<bool> ModelValues(Literal vMin, Literal vMax) const;

protected:
	const Expression& expr;
	size_t numClauses = 0;
	Literal numVars = 0;

	void Sync();
	virtual void InitializeVarsTo(Literal maxVar) = 0;
	virtual void AddClause(const Clause& clause) = 0;
	virtual SatResult Solve() = 0;
};