// gpu59.cpp : host for cyc59.comp (GPU version of ../cyc.cpp). Uses cyc.cpp itself for the tables and the root expansion.
// usage: gpu59 cfg rundir
// env: SEL=all | j:J:LO:HI (root options LO..HI-1 of outer branch J, CPU order) | rand:N:SEED
//      TLIM=seconds (stop, unfinished work is lost)   DUTY=0..1 (GPU busy fraction)   TARGETMS=30 (ms per dispatch)
//      NSLOT=704  ITEMBUDGET=nodes before an item is split into its unexplored children (0 = never)  OPTCAP=4096  BATCH=32768
//      SPV=path to cyc59.spv   JOURNAL=0 (do not read/write rundir/journal.txt)
// Files in rundir: roots.txt (root options, cache), journal.txt (D/S lines, resumable), sols.txt, progress.txt
// PAUSE: create rundir/PAUSE to pause between dispatches; delete to resume.
#define main cyc_main_unused
#include "../cyc.cpp"
#undef main
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "vkc.h"
#include <chrono>
#include <deque>
#include <set>
#include <map>
#include <sstream>

static const uint32_t MAXS_ = 32, ITEMW = 4 + MAXS_, H_LV = 48;
static const uint32_t C_ITEM = 0, C_DONE = 1, C_CHILD = 2, C_SOL = 3, C_ERR = 4, C_ERRINFO = 5, C_ACTIVE = 6, C_HIST = 8, C_DONEREC = 72;
struct Item { int minId; int depth; vector<uint16_t> S; };
struct PCs { uint32_t v, q, M, d, nW, useRatio, nForced, nItems, budget, itemBudget, optCap, LV, slotW, lvW, WV, WM, modTot, doneCap, childCap, solCap; };
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static long long envll(const char* k, long long d) { const char* s = getenv(k); return s ? atoll(s) : d; }
static double envd(const char* k, double d) { const char* s = getenv(k); return s ? atof(s) : d; }
static bool fileExists(const string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

static Vkc vk;
static VkBuf devUpload(const vector<uint32_t>& a) {
    size_t n = max<size_t>(a.size(), 4) * 4; VkBuf st = vk.buf(n, true); memcpy(st.map, a.data(), a.size() * 4);
    VkBuf d = vk.buf(n, false); vk.copy(st, d, n); vk.freeBuf(st); return d;
}
static void fillZero(VkBuf& b) { vk.begin(); vkCmdFillBuffer(vk.cb, b.b, 0, VK_WHOLE_SIZE, 0); vk.submit(); }
static void copyRange(VkBuf& src, size_t so, VkBuf& dst, size_t dO, size_t n) { if (!n) return; vk.begin(); VkBufferCopy r{so, dO, n}; vkCmdCopyBuffer(vk.cb, src.b, dst.b, 1, &r); vk.submit(); }

int main(int argc, char** argv) {
    // ホストのスレッドだけ Idle クラス内の HIGHEST(CPU が Idle ジョブで埋まると GPU への投入が止まるため、2026-12-24 統括)。HOSTPRIO=0 で無効。
    if (envll("HOSTPRIO", 1) != 0) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    if (argc < 3) { printf("usage: gpu59 cfg rundir\n"); return 1; }
    string rd = argv[2]; CreateDirectoryA(rd.c_str(), NULL);
    setup(argv[1]); cnt.assign(M, 0); candMark.assign(M, 0);
    // candidates for S = {} (as filterC with nothing chosen)
    vector<uint32_t> initC; { vector<int> buf; for (int X = 0; X < M; X++) if (sideOK(X) && newClasses(X, buf)) initC.push_back(X); }
    if (!initBase()) { printf("forced set infeasible\n"); return 0; }
    int nForced = (int)S.size();
    if (useRatio) { int e0 = -1; for (int X : S) if (widx[X] >= 0) { if (e0 >= 0) die("two W orbits forced"); e0 = X; } if (e0 < 0) die("no W orbit forced");
        for (int X : wlist) if (X != e0) outerList.push_back(X); }
    else outerList.push_back(-1);
    printf("v=%d q=%d d=%d orbits=%d nW=%d mods=%d init cands %zu forced orbits %d outer %zu\n", v, q, d, M, nW, (int)mods.size(), initC.size(), nForced, outerList.size()); fflush(stdout);
    // ---- root options (CPU, same code as cyc.cpp), cached
    vector<Item> items; vector<pair<int,int>> rootJI; long long rootNodes = 0;
    string rootsF = rd + "/roots.txt";
    if (fileExists(rootsF)) {
        FILE* f = fopen(rootsF.c_str(), "r"); char tag[32];
        while (fscanf(f, "%31s", tag) == 1) { string t = tag;
            if (t == "rootnodes") { fscanf(f, "%lld", &rootNodes); continue; }
            int j, i, mn, ns; fscanf(f, "%d %d %d %d", &j, &i, &mn, &ns); Item it; it.minId = mn; it.depth = 1; it.S.resize(ns); for (int k = 0; k < ns; k++) { int s; fscanf(f, "%d", &s); it.S[k] = (uint16_t)s; }
            items.push_back(it); rootJI.push_back({j, i}); }
        fclose(f);
    } else {
        double t0 = now(); FILE* f = fopen((rootsF + ".tmp").c_str(), "w");
        for (int j = 0; j < (int)outerList.size(); j++) {
            if (enterJ(j)) { rootNodes++; Cands C; rootCands(C);
                if (elems == d) printf("root %d is a solution (not expected)\n", j);
                else if (!C.X.empty()) { vector<Opt> o; if (chooseAndOptions(C, o) >= 0) for (int i = 0; i < (int)o.size(); i++) {
                    Item it; it.minId = minId; it.depth = 1; for (int s : S) it.S.push_back((uint16_t)s); it.S.push_back((uint16_t)o[i].a); if (o[i].b >= 0) it.S.push_back((uint16_t)o[i].b);
                    fprintf(f, "r %d %d %d %d", j, i, it.minId, (int)it.S.size()); for (int s : it.S) fprintf(f, " %d", s); fprintf(f, "\n");
                    items.push_back(it); rootJI.push_back({j, i}); } } }
            leaveJ(); }
        fprintf(f, "rootnodes %lld\n", rootNodes); fclose(f); MoveFileExA((rootsF + ".tmp").c_str(), rootsF.c_str(), MOVEFILE_REPLACE_EXISTING);
        printf("root expansion %.1f s\n", now() - t0);
    }
    size_t nRoot = items.size(); (void)nRoot;
    printf("root items %zu (root nodes %lld)\n", nRoot, rootNodes); fflush(stdout);
    // ---- selection
    string sel = getenv("SEL") ? getenv("SEL") : "all";
    vector<char> selected(nRoot, 0);
    if (sel == "all") fill(selected.begin(), selected.end(), 1);
    else if (sel.rfind("j:", 0) == 0) { int J, lo, hi; sscanf(sel.c_str(), "j:%d:%d:%d", &J, &lo, &hi); for (size_t k = 0; k < nRoot; k++) if (rootJI[k].first == J && rootJI[k].second >= lo && rootJI[k].second < hi) selected[k] = 1; }
    else if (sel.rfind("rand:", 0) == 0) { long long N, seed; sscanf(sel.c_str(), "rand:%lld:%lld", &N, &seed); std::mt19937_64 g(seed); for (long long k = 0; k < N; k++) selected[g() % nRoot] = 1; }
    else if (sel.rfind("items:", 0) == 0) { // explicit items "minId depth nS s1..sn", appended after the root items
        FILE* f = fopen(sel.c_str() + 6, "r"); if (!f) die("items file"); int mn, dep, ns;
        while (fscanf(f, "%d %d %d", &mn, &dep, &ns) == 3) { Item it; it.minId = mn; it.depth = dep; it.S.resize(ns); for (int k = 0; k < ns; k++) { int x; fscanf(f, "%d", &x); it.S[k] = (uint16_t)x; } items.push_back(it); rootJI.push_back({-1, -1}); selected.push_back(1); }
        fclose(f); nRoot = items.size(); }
    else die("SEL");
    // ---- journal
    bool useJ = envll("JOURNAL", 1) != 0;
    vector<char> done(items.size(), 0); vector<long long> itemNodes; long long doneNodes = 0, nDone = 0, nSplit = 0, nDead = 0;
    string jf = rd + "/journal.txt";
    vector<int> parentOf(items.size(), -1);
    if (useJ && fileExists(jf)) {
        FILE* f = fopen(jf.c_str(), "r"); static char line[1 << 20];
        while (fgets(line, sizeof line, f)) {
            size_t L = strlen(line); if (L < 3 || line[L - 1] != '\n' || line[L - 3] != ' ' || line[L - 2] != 'E') continue; // incomplete line
            std::istringstream is(line); string t; is >> t; long long id, nn; is >> id >> nn;
            if (t == "D") { int kind; is >> kind; if (id < (long long)done.size() && !done[id]) { done[id] = 1; doneNodes += nn; nDone++; if (kind == 0) nDead++; } }
            else if (t == "S") { int ng; is >> ng; if (id < (long long)done.size() && !done[id]) { done[id] = 1; doneNodes += nn; nSplit++; }
                for (int gi = 0; gi < ng; gi++) { string G; int mn, dep, np, k; is >> G >> mn >> dep >> np; vector<uint16_t> pre(np); for (int s = 0; s < np; s++) { int x; is >> x; pre[s] = (uint16_t)x; }
                    is >> k; for (int c = 0; c < k; c++) { unsigned o; is >> o; Item it; it.minId = mn; it.depth = dep; it.S = pre; it.S.push_back((uint16_t)(o & 0xFFFF)); if ((o >> 16) != 0xFFFF) it.S.push_back((uint16_t)(o >> 16));
                        items.push_back(it); done.push_back(0); parentOf.push_back((int)id); selected.push_back(1); } } }
        }
        fclose(f);
        printf("journal: %lld done (%lld dead), %lld split, nodes in done items %lld, items now %zu\n", nDone, nDead, nSplit, doneNodes, items.size());
    }
    FILE* jout = useJ ? fopen(jf.c_str(), "a") : nullptr;
    FILE* sout = fopen((rd + "/sols.txt").c_str(), "a");
    std::deque<int> queue; for (size_t k = 0; k < items.size(); k++) if (selected[k] && !done[k]) queue.push_back((int)k);
    printf("queue %zu items\n", queue.size()); fflush(stdout);
    if (queue.empty()) { printf("nothing to do\n"); return 0; }
    // ---- GPU tables
    vk.init();
    { VkPhysicalDeviceSubgroupProperties sp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES}; VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2}; p2.pNext = &sp; vkGetPhysicalDeviceProperties2(vk.pd, &p2);
      if (sp.subgroupSize != 32) die("subgroup size is not 32"); }
    uint32_t WV = (v + 31) / 32, WM = (M + 31) / 32;
    if (M > 1184 || v > 3552) die("MAXM/MAXV too small for this shader");
    vector<uint32_t> orbT(v), mqT(v), oinfo(3 * M), pcT((size_t)M * M * 4), rtT, modT, initT;
    for (int e = 0; e < v; e++) { orbT[e] = orb[e]; mqT[e] = (uint32_t)((ll)e * q % v); }
    for (int X = 0; X < M; X++) { oinfo[X] = rep[X]; oinfo[M + X] = osz[X]; oinfo[2 * M + X] = (useRatio && widx[X] >= 0) ? (uint32_t)widx[X] : 0xFFFFFFFFu; }
    for (size_t idx = 0; idx < (size_t)M * M; idx++) { int n = pcn[idx]; pcT[idx * 4] = (uint32_t)n; if (n != 255) for (int t = 0; t < n; t++) pcT[idx * 4 + 1 + t / 2] |= (uint32_t)pc[idx * K + t] << (16 * (t & 1)); }
    if (useRatio) { rtT.resize((size_t)nW * nW); for (size_t i = 0; i < rtT.size(); i++) rtT[i] = (uint32_t)rt[i]; } else rtT.assign(4, 0);
    uint32_t modTot = 0; { modT.push_back((uint32_t)mods.size()); for (size_t m = 0; m < mods.size(); m++) { modT.push_back(0); modT.push_back(0); modT.push_back(0); modT.push_back(0); }
        for (size_t m = 0; m < mods.size(); m++) { modT[1 + 4 * m] = mods[m].r; modT[2 + 4 * m] = (uint32_t)mods[m].A.size(); modT[3 + 4 * m] = (uint32_t)modT.size(); modT[4 + 4 * m] = modTot; modTot += mods[m].r;
            for (auto& a : mods[m].A) for (int x : a) modT.push_back((uint32_t)x); } }
    if (modTot > 64) die("modTot > 64");
    initT.push_back((uint32_t)initC.size()); for (auto x : initC) initT.push_back(x);
    VkBuf bOrb = devUpload(orbT), bMq = devUpload(mqT), bOi = devUpload(oinfo), bPc = devUpload(pcT), bRt = devUpload(rtT), bMod = devUpload(modT), bInit = devUpload(initT);
    uint32_t NSLOT = (uint32_t)envll("NSLOT", 704), OPTCAP = (uint32_t)envll("OPTCAP", 4096), LV = 24, BATCH = (uint32_t)envll("BATCH", 32768);
    uint32_t lvW = 8 + modTot + 2 * WV + WM + M + OPTCAP, slotW = H_LV + LV * lvW;
    uint32_t doneCap = BATCH + NSLOT + 16, childCap = 1u << 18, solCap = 4096;
    size_t ctlWords = C_DONEREC + (size_t)doneCap * 4 + (size_t)childCap * ITEMW + (size_t)solCap * (MAXS_ + 2);
    VkBuf bItems = vk.buf((size_t)BATCH * ITEMW * 4, false), stItems = vk.buf((size_t)BATCH * ITEMW * 4, true);
    VkBuf bSlots = vk.buf((size_t)NSLOT * slotW * 4, false); fillZero(bSlots);
    VkBuf bCtl = vk.buf(ctlWords * 4, false), stCtl = vk.buf(ctlWords * 4, true); fillZero(bCtl);
    printf("slots %u x %.0f KB, ctl %.1f MB\n", NSLOT, slotW * 4 / 1024.0, ctlWords * 4 / 1e6); fflush(stdout);
    string spv = getenv("SPV") ? getenv("SPV") : "cyc59.spv";
    VkPipe P = vk.pipe(spv.c_str(), 10, sizeof(PCs));
    PCs pcs{}; pcs.v = v; pcs.q = q; pcs.M = M; pcs.d = d; pcs.nW = useRatio ? nW : 1; pcs.useRatio = useRatio; pcs.nForced = nForced; pcs.nItems = 0; pcs.budget = 64; pcs.itemBudget = 0;
    pcs.optCap = OPTCAP; pcs.LV = LV; pcs.slotW = slotW; pcs.lvW = lvW; pcs.WV = WV; pcs.WM = WM; pcs.modTot = modTot; pcs.doneCap = doneCap; pcs.childCap = childCap; pcs.solCap = solCap;
    long long ITEMBUDGET = envll("ITEMBUDGET", 50000000); double DUTY = envd("DUTY", 1.0), TARGET = envd("TARGETMS", 30), TLIM = envd("TLIM", 1e18);
    uint32_t* H = (uint32_t*)stCtl.map;
    vector<int> bufIds; uint32_t nInBuf = 0, itemCtr = 0;
    double t0 = now(), gpuMs = 0, lastPrint = t0; long long hist[64] = {0}; long long runNodes = 0, nsol = 0, dispatches = 0, activeSlots = 0;
    double budgetD = 64;
    auto writeHdr = [&]() { copyRange(stCtl, 0, bCtl, 0, C_DONEREC * 4); };
    memset(H, 0, C_DONEREC * 4); writeHdr();
    bool finished = false;
    while (true) {
        if (now() - t0 > TLIM) break;
        while (fileExists(rd + "/PAUSE")) Sleep(5000);
        if (itemCtr >= nInBuf && !queue.empty()) {
            uint32_t k = 0; uint32_t* it = (uint32_t*)stItems.map; bufIds.clear();
            while (k < BATCH && !queue.empty()) { int id = queue.front(); queue.pop_front(); const Item& I = items[id]; uint32_t* r = it + (size_t)k * ITEMW;
                memset(r, 0, ITEMW * 4); r[0] = (uint32_t)I.minId; r[1] = I.depth; r[2] = (uint32_t)I.S.size(); r[3] = (uint32_t)id; for (size_t s = 0; s < I.S.size(); s++) r[4 + s] = I.S[s]; k++; }
            copyRange(stItems, 0, bItems, 0, (size_t)k * ITEMW * 4); nInBuf = k; itemCtr = 0; H[C_ITEM] = 0; writeHdr();
        }
        if (queue.empty() && itemCtr >= nInBuf && dispatches > 0 && activeSlots == 0) { finished = true; break; }
        pcs.nItems = nInBuf; pcs.budget = (uint32_t)budgetD;
        pcs.itemBudget = (uint32_t)min<long long>(ITEMBUDGET, 4000000000LL);
        if (ITEMBUDGET > 0 && queue.empty() && itemCtr >= nInBuf && activeSlots < NSLOT / 2) pcs.itemBudget = (uint32_t)min<long long>(ITEMBUDGET, 200000);   // tail: split sooner
        double gt = vk.run(P, {&bOrb, &bMq, &bOi, &bPc, &bRt, &bMod, &bInit, &bItems, &bSlots, &bCtl}, &pcs, NSLOT);
        gpuMs += gt; dispatches++;
        copyRange(bCtl, 0, stCtl, 0, C_DONEREC * 4);
        uint32_t nd = min(H[C_DONE], doneCap), nc = H[C_CHILD], ns = min(H[C_SOL], solCap);
        if (H[C_ERR]) { fprintf(stderr, "GPU error flags %u info %u\n", H[C_ERR], H[C_ERRINFO]); return 3; }
        copyRange(bCtl, C_DONEREC * 4, stCtl, C_DONEREC * 4, (size_t)nd * 16);
        size_t childOff = C_DONEREC + (size_t)doneCap * 4, solOff = childOff + (size_t)childCap * ITEMW;
        copyRange(bCtl, childOff * 4, stCtl, childOff * 4, (size_t)nc * ITEMW * 4);
        copyRange(bCtl, solOff * 4, stCtl, solOff * 4, (size_t)ns * (MAXS_ + 2) * 4);
        itemCtr = H[C_ITEM]; activeSlots = H[C_ACTIVE];
        for (int i = 0; i < 64; i++) { hist[i] += H[C_HIST + i]; runNodes += H[C_HIST + i]; }
        // children grouped by parent
        std::map<uint32_t, vector<uint32_t>> kids; for (uint32_t c = 0; c < nc; c++) kids[H[childOff + (size_t)c * ITEMW + 3]].push_back(c);
        for (uint32_t r = 0; r < nd; r++) { uint32_t* D = H + C_DONEREC + r * 4; uint32_t id = D[0]; long long nn = (long long)D[1] | ((long long)D[2] << 32); uint32_t kind = D[3];
            if (kind == 2) { auto& ks = kids[id]; nSplit++; doneNodes += nn;
                // group children by depth (same prefix S); compact line: G minId depth npre prefix k options(a | b<<16)
                std::map<uint32_t, vector<uint32_t>> grp; for (uint32_t c : ks) grp[H[childOff + (size_t)c * ITEMW + 1]].push_back(c);
                string ln = "S " + to_string(id) + " " + to_string(nn) + " " + to_string(grp.size());
                for (auto& gr : grp) { uint32_t dep = gr.first & 255, np = gr.first >> 8; uint32_t* R0 = H + childOff + (size_t)gr.second[0] * ITEMW;
                    ln += " G " + to_string((int)R0[0]) + " " + to_string(dep) + " " + to_string(np); for (uint32_t s = 0; s < np; s++) ln += " " + to_string(R0[4 + s]);
                    ln += " " + to_string(gr.second.size());
                    for (uint32_t c : gr.second) { uint32_t* R = H + childOff + (size_t)c * ITEMW; Item it; it.minId = (int)R[0]; it.depth = (int)dep; it.S.resize(R[2]); for (uint32_t s = 0; s < R[2]; s++) it.S[s] = (uint16_t)R[4 + s];
                        uint32_t o = it.S[np] | ((R[2] > np + 1 ? (uint32_t)it.S[np + 1] : 0xFFFFu) << 16); ln += " " + to_string(o);
                        items.push_back(it); done.push_back(0); queue.push_back((int)items.size() - 1); } }
                ln += " E\n"; if (jout) { fputs(ln.c_str(), jout); } }
            else { nDone++; if (kind == 0) nDead++; doneNodes += nn; if (jout) fprintf(jout, "D %u %lld %u E\n", id, nn, kind); }
            if (id < done.size()) done[id] = 1; }
        for (uint32_t s = 0; s < ns; s++) { uint32_t* R = H + solOff + (size_t)s * (MAXS_ + 2); vector<int> Dd; for (uint32_t k = 0; k < R[1]; k++) for (int e : oel[R[2 + k]]) Dd.push_back(e); sort(Dd.begin(), Dd.end());
            vector<char> u(v, 0); bool ok = (int)Dd.size() == d; for (int a : Dd) for (int b : Dd) if (a != b) { int e = (a - b + v) % v; if (u[e]) ok = false; u[e] = 1; }
            if (!ok) { fprintf(stderr, "BUG invalid solution from GPU\n"); return 4; }
            nsol++; fprintf(sout, "sol"); for (int x : Dd) fprintf(sout, " %d", x); fprintf(sout, "\n"); fflush(sout); }
        if (jout) fflush(jout);
        // reset counters
        H[C_DONE] = 0; H[C_CHILD] = 0; H[C_SOL] = 0; H[C_ACTIVE] = 0; for (int i = 0; i < 64; i++) H[C_HIST + i] = 0; writeHdr();
        // adapt budget
        if (gt > 0.01) { double f = TARGET / gt; f = max(0.5, min(2.0, f)); budgetD = max(8.0, min(1e7, budgetD * f)); }
        if (DUTY > 0 && DUTY < 1) Sleep((DWORD)(gt * (1.0 / DUTY - 1.0)));
        if (now() - lastPrint > 10) { lastPrint = now();
            FILE* pf = fopen((rd + "/progress.txt").c_str(), "w");
            if (pf) { fprintf(pf, "wall %.0f s gpu %.0f s nodes(run) %lld rate %.3e/s(gpu) queue %zu buf %u/%u active %lld done %lld split %lld dead %lld doneNodes %lld sols %lld budget %.0f\n",
                now() - t0, gpuMs / 1000, runNodes, runNodes / (gpuMs / 1000 + 1e-9), queue.size(), itemCtr, nInBuf, activeSlots, nDone, nSplit, nDead, doneNodes, nsol, budgetD); fclose(pf); }
            printf("[%.0fs] gpu %.0fs nodes %lld (%.3e/s gpu) queue %zu active %lld done %lld split %lld sols %lld budget %.0f last %.1fms\n", now() - t0, gpuMs / 1000, runNodes, runNodes / (gpuMs / 1000 + 1e-9), queue.size(), activeSlots, nDone, nSplit, nsol, budgetD, gt); fflush(stdout); }
    }
    double wall = now() - t0;
    printf("%s wall %.1f s gpu %.1f s dispatches %lld nodes(this run) %lld = %.3e nodes/s (gpu time), %.3e nodes/s (wall)\n", finished ? "FINISHED" : "STOPPED", wall, gpuMs / 1000, dispatches, runNodes, runNodes / (gpuMs / 1000 + 1e-9), runNodes / wall);
    printf("items done %lld (dead %lld) split %lld, nodes in finished items (all runs) %lld, solutions this run %lld\n", nDone, nDead, nSplit, doneNodes, nsol);
    for (int i = 0; i < 64; i++) if (hist[i]) printf("hist %d %lld\n", i, hist[i]);
    if (jout) fclose(jout); fclose(sout);
    return 0;
}
