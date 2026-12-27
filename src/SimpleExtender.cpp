#include "SimpleExtender.h"

#include "Prefixes/prefixes.h"
#include "FormulaGenerator.h"

SimpleExtender::SimpleExtender(uint8_t n_, uint8_t d_, bool symmetric_, const Network& prefix)
	: Extender(n_, symmetric_, prefix), generator(n, d_, symmetric), solver(generator.GetExpression())
{
	solver.SetVerbosity(Verbosity::Silent);
}

bool SimpleExtender::Extend()
{
	generator.Generate(prefixOutputs);
	return solver.SyncSolve() == SatResult::Sat;
}

Network SimpleExtender::GetNetwork() const
{
	// Convert witness to postfix
	auto [compMin, compMax] = generator.CompVarRange();
	auto assignment = solver.ModelValues(compMin, compMax);
	Network postfix = generator.ParseAssignment(assignment);

	// Append postfix to prefix
	return optimizedPrefix + postfix;
}