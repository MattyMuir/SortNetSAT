#pragma once
#include <minisat.h>

#include "SatSolver.h"

class MinisatSolver : public SatSolver
{
public:
	MinisatSolver(const Expression& expr_);

	void SetVerbosity(Verbosity level) override;
	bool ModelValue(Literal var) const override;

protected:
	Minisat::Solver solver;

	void InitializeVarsTo(Literal maxVar) override;
	void AddClause(const Clause& clause) override;
	SatResult Solve() override;
};