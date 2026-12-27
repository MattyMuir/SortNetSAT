#pragma once
#include "Solvers/solverconfig.h"
#include "Extender.h"
#include "FormulaGenerator.h"

class IncrementalExtender : public Extender
{
protected:
	struct FailingInput
	{
		size_t idx;
		uint64_t output;
	};

public:
	IncrementalExtender(uint8_t n_, uint8_t d_, bool symmetric_, const Network& prefix, bool logging_ = false);

	void SetParameters(size_t maxAddNum_);
	bool Extend() override;
	Network GetNetwork() const override;
	std::vector<uint64_t> GetIncludedInputs() const;

protected:
	bool logging;
	size_t maxAddNum = 4;

	FormulaGenerator generator;
	DefaultSatSolver solver;

	std::vector<uint64_t> excludedInputs, includedInputs;

	Network ReconstructPostfix() const;
	std::vector<FailingInput> GetFailingInputs() const;
	void LogProgress(size_t numFailing) const;
	size_t ComputeSimilarity(uint64_t input) const;
	uint64_t CountInversions(uint64_t output) const;
	std::vector<size_t> ChooseNewTestors(const std::vector<FailingInput>& failing) const;
	void IncludeNewInputs(const std::vector<size_t>& newTestors);
};