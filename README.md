# CROSS ROLL v1.2

[判定ツールを開く](https://hikarutsujimoto.github.io/dx3-cross-roll/?v=1.2)

『ダブルクロス The 3rd Edition』用の非公式ツールです。判定、振り足し、妖精の手と妖精の輪、ダメージ、期待値を [dice.c](dice.c) で計算します。画面と乱数の取得は JavaScript が担当します。ブラウザでは同じ C コードから生成した WebAssembly を実行します。index.html 単体でオフラインでも利用できます。

## WSL / Ubuntu で検算

GCC と Git があれば次のコマンドで確認できます。

```sh
git clone https://github.com/HikaruTsujimoto/dx3-cross-roll.git
cd dx3-cross-roll
gcc -std=c11 -Wall -Wextra test.c -o test
./test
```

[test.c](test.c) は出目を固定し、達成値が 27 → 48 → 55、ダメージが 19 → 32 → 40 になることや、使用回数上限、ファンブル、10点刻みの境界、期待値を検査します。成功時は初期設定の期待値と OK を表示します。任意の条件は末尾の expected と expectedAttack の引数を変更して再コンパイルしてください。

## 計算方法

- expected(n, c, m) の引数は判定ダイス数、クリティカル値、固定値です。初回が全て1なら固定値にかかわらず達成値0です。
- expectedAttack(n, c, m, a, x) ではさらに攻撃力と攻撃ダイス数を指定します。達成値 S が正なら、ダメージは (⌊S/10⌋ + 1 + x)D10 + a です。攻撃ダイス数は達成値から決まる個数に加算します。
- 攻撃力の期待値は (a + 5.5 × (1 + x)) × P(S ≥ 1) + 5.5 × Σ P(S ≥ 10k) です。k は1以上の整数です。達成値が0以下ならダメージ0とし、相手の回避や装甲は含めません。両方の期待値は妖精の手・輪を使う前の値です。確率の和は末尾が十分小さくなったところで打ち切ります。
- 初期値は 8DX7+4、攻撃力10、攻撃ダイス数0です。表示は 32.60 と 30.40 です。ダメージをオフにすると攻撃力の期待値は「—」になります。

## C の変更をブラウザ版へ反映

```sh
python3 -m venv .venv
.venv/bin/python -m pip install ziglang==0.13.0
.venv/bin/python build.py
git diff --stat
```

[build.py](build.py) は index.html 内の wasmBase64 を更新します。公開時は dice.c と生成後の index.html を一緒にコミットしてください。C の変更だけでは公開画面に反映されません。
