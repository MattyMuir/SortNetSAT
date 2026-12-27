#include "MinisatSolver.h"

MinisatSolver::MinisatSolver(const Expression& expr_)
	: SatSolver(expr_) {}

void MinisatSolver::SetVerbosity(Verbosity level)
{
	solver.verbosity = (int)level;
}

bool MinisatSolver::ModelValue(Literal var) const
{
	return (solver.model[var - 1] == Minisat::l_True);
}

void MinisatSolver::InitializeVarsTo(Literal maxVar)
{
	while (solver.nVars() < maxVar)
		solver.newVar();
}

void MinisatSolver::AddClause(const Clause& clause)
{
	Minisat::vec<Minisat::Lit> mClause;
	for (Literal lit : clause)
	{
		Literal var = std::abs(lit) - 1;
		Minisat::Lit mVar = Minisat::mkLit(var);
		mClause.push((lit > 0) ? mVar : ~mVar);
	}
	solver.addClause(mClause);
}

SatResult MinisatSolver::Solve()
{
	Minisat::vec<Minisat::Lit> dummy;
	Minisat::lbool ret = solver.solveLimited(dummy);

	if (ret == Minisat::l_True) return SatResult::Sat;
	if (ret == Minisat::l_False) return SatResult::Unsat;
	return SatResult::Unknown;
}