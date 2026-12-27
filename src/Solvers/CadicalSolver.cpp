#if HAS_CADICAL
#include "CadicalSolver.h"

CadicalSolver::CadicalSolver(const Expression& expr_)
	: SatSolver(expr_)
{
	SetVerbosity(Verbosity::Silent);
}

void CadicalSolver::SetVerbosity(Verbosity level)
{
	solver.set("quiet", level == Verbosity::Silent);
	solver.set("report", level != Verbosity::Silent);
	solver.set("verbose", level == Verbosity::Debug ? 1 : 0);
}

bool CadicalSolver::ModelValue(Literal var) const
{
	return solver.val((int)var) > 0;
}

void CadicalSolver::InitializeVarsTo(Literal maxVar)
{
	int newVars = (int)maxVar - solver.vars();
	if (newVars > 0)
		solver.declare_more_variables(newVars);
}

void CadicalSolver::AddClause(const Clause& clause)
{
	for (Literal lit : clause)
		solver.add((int)lit);
	solver.add(0);
}

SatResult CadicalSolver::Solve()
{
	switch (solver.solve())
	{
	case CaDiCaL::SATISFIABLE:		return SatResult::Sat;
	case CaDiCaL::UNSATISFIABLE:	return SatResult::Unsat;
	default:						return SatResult::Unknown;
	}
}
#endif