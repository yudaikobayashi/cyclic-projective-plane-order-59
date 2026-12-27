cd "$(dirname "$0")/../.."   # was: an absolute path to the gpu59 folder on the author's PC
./lock.sh get 5
SEL=rand:1500:9 TLIM=270 ITEMBUDGET=2000000 ./gpu59.exe cfg_n59.cfg e59 2>&1 | grep -vE "^\[|^hist"
./lock.sh put
python check.py e59
