# SortNetSAT TODO

## Working
- Break ties in MoietyBuilder by opair count
- Compute accurate scores for the highest scoring elements in MoietyBuilder
- Initialize witness permutations to encourage low window-width elements
- Better inversion count in incremental solver
- Permuting a moiety, preserves subsumptions but changes extendability?
- Revisit multiple witness perms in moiety builder
- Profile on Hamilton
- Window width minimization optimizing *squared* window width
- Interface for SAT solvers
- Incorporate cleaner FormulaGenerator code from FormulaGenerator2
- Does transposing make FactoredOutputSet faster?
- Better organisation of code into folders
- Proof saving
- 

## Complete
- Optimize prefix output generation
- Add expression sanity checking (dual/empty clauses, unused variables)
- phi and psi constraints
- Add an option to force network vertical symmetry
- Window size minimization
- Optimize window size minimization by permuting outputs not networks
- Optimize formula generator (remove strings, add variable families/tensors)
- Allow multiple symbolic variables to map to the same SAT variable
- Add fixed `true` and `false` variables
- Break ties in MoietyBuilder by window width/opair count