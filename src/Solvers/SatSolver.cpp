#include "SatSolver.h"

SatSolver::SatSolver(const Expression& expr_)
	: expr(expr_) {}

SatResult SatSolver::SyncSolve()
{
	Sync();
	return Solve();
}

std::vector<bool> SatSolver::ModelValues(Literal vMin, Literal vMax) const
{
	std::vector<bool> values;
	values.reserve(vMax - vMin + 1);
	for (Literal v = vMin; v <= vMax; v++)
		values.push_back(ModelValue(v));
	return values;
}

void SatSolver::Sync()
{
	if (expr.NumVars() > numVars)
	{
		numVars = expr.NumVars();
		InitializeVarsTo(numVars);
	}

	const auto& clauses = expr.GetClauses();
	for (; numClauses < clauses.size(); numClauses++)
		AddClause(clauses[numClauses]);
}