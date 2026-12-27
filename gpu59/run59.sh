#!/bin/bash
# 本番: 位数 59 の巡回平面の全探索(GPU、再開可能)。統括が起動する(各担当は起動しない)。
#   起動:   nohup bash run59.sh > run59.out 2>&1 &
#   一時停止: touch run59/PAUSE(dispatch の合間で止まる。GPU 上の途中状態は保持)  再開: rm run59/PAUSE
#   中止:   taskkill //F //IM gpu59.exe(同じコマンドで再起動すると journal から続きをやる。途中の項目は最初からやり直し)
#   環境変数: DUTY(既定 0.5 = GPU を使う時間の割合)、TARGETMS(1 dispatch の目安 ms、既定 30)、PLAN_MIN(ロックに書く予定分、既定 3000)
#   z19*.exe(位数19 三角形型の z19n など)が動いていれば起動しない(FORCE=1 で無視)。
cd "$(dirname "$0")"
if [ -z "$FORCE" ] && tasklist 2>/dev/null | grep -qiE "^z19[a-z0-9_]*\.exe"; then echo "z19*.exe が動作中なので本番は起動しない(FORCE=1 で無視)"; exit 1; fi
./lock.sh get "${PLAN_MIN:-3000}"
trap './lock.sh put' EXIT
mkdir -p run59
[ -f run59/roots.txt ] || cp r59/roots.txt run59/ 2>/dev/null
echo "start $(date '+%F %T') DUTY=${DUTY:-0.5}" >> run59/run.log
SEL=all DUTY="${DUTY:-0.5}" TARGETMS="${TARGETMS:-30}" ITEMBUDGET="${ITEMBUDGET:-10000000}" nice -n 19 ./gpu59.exe cfg_n59.cfg run59 >> run59/run.log 2>&1
rc=$?
echo "exit $rc $(date '+%F %T')" >> run59/run.log
python check.py run59 > run59/check.txt 2>&1
if grep -q COMPLETE run59/check.txt && ! grep -q "NOT COMPLETE" run59/check.txt; then
  python ../classify.py 3541 59 run59/sols.txt > run59/result.txt 2>&1
  echo "完了: run59/result.txt" >> run59/run.log
fi
