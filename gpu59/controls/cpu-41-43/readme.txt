CPU node counts for the controls n = 41 and n = 43, computed on 2026-12-28 with cycd.exe (cycd.cpp), two parts each:
  cycd.exe ../cfg_n41.cfg list > list41.txt      (root tasks "task j R")
  p41_0.tasks, p41_1.tasks: the tasks "j 0 R" with R > 0, alternately
  cycd.exe ../cfg_n41.cfg batch p41_0.tasks p41_0.sol > p41_0.log     (same for p41_1, p43_0, p43_1)
summary.txt is the output of sum.py. Depth 0 counts the outer branches j that have root options (209 for n = 41,
101 for n = 43); the GPU host counts all outer branches that pass the first test as "root nodes" (283, 101).
Compare the counts below the root options and the per-depth counts with ../logs/sess2.txt (GPU):
  n = 41: 52,132,591   n = 43: 72,653,733   and equal at every depth >= 1.
The sets found (p*.sol) are the sets of ../t41/sols.txt and ../t43/sols.txt.
