// CROSS ROLL 計算本体。UI の入力範囲は 1<=n<=999, 2<=c<=10。
// 外部から渡すのは出目と表示用の記録先のみ。テストでは固定の出目を使う。
#ifdef __wasm__
#define IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
#else
#define IMPORT(name)
#endif
IMPORT(draw) extern int draw(void);
IMPORT(record_die) extern void record_die(int value, int position);
IMPORT(record_damage) extern void record_damage(int value);

// 少なくとも1個が条件を満たす確率。小さい p でも桁落ちしない形で計算。
static double any_die(int n, double p) {
    double prob = 0;
    for (int i = 0; i < n; ++i) prob += (1 - prob) * p;
    return prob;
}

// 素の達成値の期待値 = 各整数 t>=1 について P(素の達成値>=t) の和。
// k回連続クリティカルの確率 q に、次の1投で必要な出目を得る確率を掛ける。
double expected(int n, int c, int modifier) {
    if (n < 1 || c < 2 || c > 10) return 0;
    double all_ones = 1;
    for (int i = 0; i < n; ++i) all_ones *= 0.1;
    double mean = modifier - (1 + modifier) * all_ones;
    for (double q = 1; q * n > 1e-14; q *= (11 - c) / 10.0) {
        for (int i = 0; i < 10; ++i) {
            int below = i < c ? i : c - 1;
            mean += any_die(n, q * (10 - below) / 10.0);
        }
    }
    return mean;
}

// 固定値込みで target 以上になる確率。初回が全て1なら固定値によらず失敗。
static double reaches(int n, int c, int modifier, int target) {
    int below = target - modifier - 1;
    if (below < 1) below = 1;
    int rest = below % 10;
    if (rest >= c) rest = c - 1;
    double p = (10 - rest) / 10.0;
    for (int k = 0; k < below / 10; ++k) p *= (11 - c) / 10.0;
    return any_die(n, p);
}

double damage_mean(int count, int attack) {
    return 5.5 * count + attack;
}

// 達成値が正なら基本の1Dと攻撃ダイスを振り、10の倍数に達するたびに1D加算。
double expectedAttack(int n, int c, int modifier, int attack, int extra) {
    if (n < 1 || c < 2 || c > 10) return 0;
    double mean = reaches(n, c, modifier, 1) * damage_mean(1 + extra, attack);
    for (int t = 10; ; t += 10) {
        double p = reaches(n, c, modifier, t);
        if (p < 1e-14) return mean;
        mean += 5.5 * p;
    }
}

int damage_count(int score, int extra) {
    return score > 0 ? score / 10 + 1 + extra : 0;
}

// ブラウザは巨大な個数を小分けにして渡し、部分和を多倍長整数に加算する。
int damage_batch(int count) {
    if (count < 0 || count > 50000) return -1;
    int sum = 0;
    for (int i = 0; i < count; ++i) {
        int value = draw();
        record_damage(value);
        sum += value;
    }
    return sum;
}

static int score, failed, total, used;
int get_score(void) { return score; }
int get_failed(void) { return failed; }
int get_damage(void) { return total; }
int get_used(void) { return used; }

// 直前の段数が0なら新規判定。妖精の手・輪は最終段を10点に置換し1Dから再開。
// 以前の出目を残すため、ダメージは不足分のみ追加する。
int roll(int n, int c, int modifier, int attack, int extra, int enabled,
         int rounds, int effects, int prior_count, int prior_total) {
    if (n < 1 || n > 999 || c < 2 || c > 10 || effects >= 2) return 0;
    if (modifier < -9999 || modifier > 9999 || attack < -9999 || attack > 9999 ||
        extra < 0 || extra > 999) return 0;
    used = effects + (rounds > 0);
    int count = rounds ? 1 : n;
    int best;
    do {
        int next = 0;
        best = 0;
        for (int i = 0; i < count; ++i) {
            int value = draw();
            record_die(value, i);
            if (value > best) best = value;
            if (value >= c) ++next;
        }
        ++rounds;
        count = next;
    } while (count);
    failed = rounds == 1 && best == 1;
    score = failed ? 0 : 10 * (rounds - 1) + best + modifier;
    int needed = enabled ? damage_count(score, extra) : 0;
    total = needed ? (prior_count ? prior_total : attack) : 0;
    for (int i = prior_count; i < needed; ++i) {
        int value = draw();
        record_damage(value);
        total += value;
    }
    return 1;
}
