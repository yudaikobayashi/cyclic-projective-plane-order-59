cd "$(dirname "$0")/../.."   # was: an absolute path to the gpu59 folder on the author's PC
./lock.sh get 5
rm -rf c59; mkdir -p c59; cp r59/roots.txt c59/
SEL=rand:2000:3 TLIM=50 ITEMBUDGET=20000 ./gpu59.exe cfg_n59.cfg c59 2>&1 | grep -E "STOPPED|FINISHED|items done"
python pick.py c59/journal.txt 300 7 cmp/items59.txt
rm -rf i59; mkdir -p i59; cp r59/roots.txt i59/
SEL=items:cmp/items59.txt TLIM=150 ITEMBUDGET=0 ./gpu59.exe cfg_n59.cfg i59 2>&1 | grep -E "STOPPED|FINISHED|items done|hist"
./lock.sh put
