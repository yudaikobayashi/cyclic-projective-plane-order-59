cd "$(dirname "$0")/../.."   # was: an absolute path to the gpu59 folder on the author's PC
./lock.sh get 3
rm -rf t37r; for k in 1 2 3 4 5 6; do echo "-- run $k"; SEL=all TLIM=0.12 ITEMBUDGET=200 NSLOT=256 ./gpu59.exe cfg_n37.cfg t37r 2>&1 | grep -E "STOPPED|FINISHED|items done|journal|nothing"; done
python check.py t37r
rm -rf t41s; SEL=all ITEMBUDGET=5000 ./gpu59.exe cfg_n41.cfg t41s 2>&1 | grep -E "STOPPED|FINISHED|items done|hist"
python check.py t41s
./lock.sh put
