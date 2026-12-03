#pragma once
#include "minisatutil.h"
#include "FormulaGenerator.h"

class PairfulBuilder
{
public:
	PairfulBuilder(uint8_t n_, uint8_t d_, bool symmetric_);

	std::vector<uint64_t> Build();

protected:
	uint8_t n, d;
	bool symmetric;

	std::vector<uint64_t> X;
	std::vector<uint64_t> opairs;

	FormulaGenerator generator;
	Minisat::Solver solver;

	bool IsSAT();
	Network ReconstructPostfix() const;
	size_t NumViolatedOpairs(uint64_t x) const;
	uint64_t ComputeSimilarity(uint64_t x) const;
	uint64_t XCost() const;
	std::optional<uint64_t> ChooseNewInput() const;
	void UpdateOpairs(uint64_t x);
	void AddNewInput(uint64_t x);
};