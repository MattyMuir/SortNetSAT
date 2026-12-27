#include "Expression.h"

#include <print>
#include <charconv>
#include <format>
#include <unordered_set>
#include <algorithm>

Literal Expression::NextVar()
{
	return nextVar++;
}

void Expression::AddClause(const Clause& clause)
{
	clauses.push_back(clause);
}

void Expression::AddEquals(Literal v, const Clause& clause)
{
	// Add v -> (clause[0] or clause[1] or ...)
	Clause ps{ clause };
	ps.push_back(-v);
	AddClause(ps);

	// Add (!v -> !clause[0]) and (!v -> !clause[1]) and ...
	for (Literal lit : clause)
		AddClause({ v, -lit });
}

void Expression::AddComment(const std::string& comment)
{
	comments.push_back(comment);
}

size_t Expression::NumVars() const
{
	return (size_t)(nextVar - 1);
}

size_t Expression::NumClauses() const
{
	return clauses.size();
}

const Clause& Expression::GetClause(size_t idx) const
{
	return clauses[idx];
}

const std::vector<Clause>& Expression::GetClauses() const
{
	return clauses;
}

void Expression::SaveToFile(const std::string& filepath) const
{
	Serializer serializer{ filepath };
	serializer.Serialize(*this);
}

void Expression::LogStats() const
{
	// Duplicate clauses
	size_t numDuplicate = 0;
	std::unordered_set<Clause, ClauseHasher> allClauses;
	for (const Clause& clause : clauses)
	{
		Clause sorted{ clause };
		std::sort(sorted.begin(), sorted.end());

		if (allClauses.contains(sorted)) numDuplicate++;
		else allClauses.insert(sorted);
	}

	// Unused variables
	std::vector<bool> isUsed(nextVar, false);
	for (const Clause& clause : clauses)
		for (Literal l : clause)
			isUsed[std::abs(l)] = true;
	size_t numUnused = 0;
	for (Literal v = 1; v < nextVar; v++)
		if (!isUsed[v])
			numUnused++;

	// Empty clauses
	size_t numEmpty = 0;
	for (const Clause& clause : clauses)
		numEmpty += clause.empty();

	// Unit clauses
	size_t numUnit = 0;
	for (const Clause& clause : clauses)
		numUnit += (clause.size() == 1);

	// Clauses with duplicate literals
	size_t numDuplicateLiteral = 0;
	for (const Clause& clause : clauses)
	{
		std::unordered_set<Literal> vars;
		for (Literal l : clause) vars.insert(std::abs(l));

		numDuplicateLiteral += (vars.size() != clause.size());
	}

	std::println("Variables:     : {}", nextVar - 1);
	std::println("Clauses:       : {}", clauses.size());
	std::println("True clauses   : {}", allClauses.size());
	std::println("Num duplicate  : {}", numDuplicate);
	std::println("Num unused     : {}", numUnused);
	std::println("Num empty      : {}", numEmpty);
	std::println("Num unit       : {}", numUnit);
	std::println("Num dup lit    : {}", numDuplicateLiteral);
}

Expression::Serializer::Serializer(const std::string& filepath)
	: file(filepath) {}

void Expression::Serializer::Serialize(const Expression& expr)
{
	for (const std::string& comment : expr.comments)
		file << comment << '\n';

	file << std::format("p cnf {} {}\n", expr.nextVar - 1, expr.clauses.size());

	for (const Clause& clause : expr.clauses)
		WriteClause(clause);

	if (writeIdx) FlushBuffer();
}

void Expression::Serializer::WriteInt(int64_t x)
{
	if (writeIdx + 20 >= BufSize) FlushBuffer();
	auto [ptr, _] = std::to_chars(buf + writeIdx, buf + BufSize, x);
	writeIdx = ptr - buf;
}

void Expression::Serializer::WriteChar(char c)
{
	if (writeIdx == BufSize) FlushBuffer();
	buf[writeIdx++] = c;
}

void Expression::Serializer::WriteClause(const Clause& clause)
{
	for (size_t i = 0; i < clause.size(); i++)
	{
		WriteInt(clause[i]);
		WriteChar(' ');
	}
	WriteChar('0');
	WriteChar('\n');
}

void Expression::Serializer::FlushBuffer()
{
	file.write(buf, writeIdx);
	writeIdx = 0;
}