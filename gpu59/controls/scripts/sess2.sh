cd "$(dirname "$0")/../.."   # was: an absolute path to the gpu59 folder on the author's PC
./lock.sh get 5
for n in 41 43; do rm -rf t$n; echo "== n=$n"; SEL=all ./gpu59.exe cfg_n$n.cfg t$n 2>&1 | grep -E "FINISHED|STOPPED|items done|hist|error|BUG|root items"; done
mkdir -p s59; cp r59/roots.txt s59/; echo "== n=59 sample journal"; SEL=rand:3000:2 TLIM=90 ./gpu59.exe cfg_n59.cfg s59 2>&1 | grep -E "STOPPED|FINISHED|items done"
echo "== NSLOT 1408"; SEL=rand:3000:1 JOURNAL=0 TLIM=40 NSLOT=1408 ./gpu59.exe cfg_n59.cfg r59 2>&1 | grep -E "STOPPED|FINISHED"
./lock.sh put
