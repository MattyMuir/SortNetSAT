#pragma once
#if HAS_CADICAL
#include <cadical.hpp>

#include "SatSolver.h"

class CadicalSolver : public SatSolver
{
public:
	explicit CadicalSolver(const Expression& expr_);

	void SetVerbosity(Verbosity level) override;
	bool ModelValue(Literal var) const override;

protected:
	mutable CaDiCaL::Solver solver;

	void InitializeVarsTo(Literal maxVar) override;
	void AddClause(const Clause& clause) override;
	SatResult Solve() override;
};
#endif