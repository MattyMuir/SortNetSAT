#pragma once
#include "Solvers/solverconfig.h"
#include "Extender.h"
#include "FormulaGenerator.h"

class SimpleExtender : public Extender
{
public:
	SimpleExtender(uint8_t n_, uint8_t d_, bool symmetric_, const Network& prefix);

	bool Extend() override;
	Network GetNetwork() const override;

protected:
	FormulaGenerator generator;
	DefaultSatSolver solver;
};