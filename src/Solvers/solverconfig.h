#pragma once
#include "MinisatSolver.h"
#include "CadicalSolver.h"

#if HAS_CADICAL
using DefaultSatSolver = CadicalSolver;
#else
using DefaultSatSolver = MinisatSolver;
#endif