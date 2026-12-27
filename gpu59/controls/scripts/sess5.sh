cd "$(dirname "$0")/../.."   # was: an absolute path to the gpu59 folder on the author's PC
./lock.sh get 4
rm -rf t37r; for k in 1 2 3 4 5 6; do echo "-- run $k"; SEL=all TLIM=0.12 ITEMBUDGET=200 NSLOT=256 ./gpu59.exe cfg_n37.cfg t37r 2>&1 | grep -E "STOPPED|FINISHED|items done|journal|nothing|root items"; done
python check.py t37r; python ../classify.py 1407 37 t37r/sols.txt
echo "== DUTY 0.5 n=59"; rm -rf d59; mkdir d59; cp r59/roots.txt d59/; SEL=rand:3000:5 DUTY=0.5 TLIM=100 JOURNAL=0 ./gpu59.exe cfg_n59.cfg d59 2>&1 | grep -E "STOPPED|FINISHED|root items"
./lock.sh put
