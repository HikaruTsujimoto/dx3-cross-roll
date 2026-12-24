// gcc -std=c11 -Wall -Wextra test.c -o test && ./test
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "dice.c"

static const int sequence[] = {7,9,2, 8,1, 3, 2,3,4,5, 8,4, 6,7, 1,8, 1, 1,3,4};
static unsigned cursor;
static int rows, dice, fixed_die;
int draw(void) {
    if (fixed_die) return fixed_die;
    assert(cursor < sizeof(sequence)/sizeof(sequence[0]));
    return sequence[cursor++];
}
void record_die(int value, int position) {
    assert(value >= 1 && value <= 10);
    if (!position) ++rows;
}
void record_damage(int value) {
    assert(value >= 1 && value <= 10);
    ++dice;
}

int main(void) {
    // 1DX10 の平均は 5.5 / 0.9 からファンブルの 0.1 を引く。
    assert(fabs(expected(1,10,0) - (5.5/0.9-0.1)) < 1e-10);
    assert(fabs(expectedAttack(1,10,0,10,0) - (0.9*15.5+5.5/9)) < 1e-10);
    assert(fabs(expectedAttack(1,10,0,10,2)-expectedAttack(1,10,0,10,0)-9.9)<1e-10);
    assert(damage_count(0,1)==0 && damage_count(9,0)==1 && damage_count(10,0)==2);
    assert(damage_count(19,0)==2 && damage_count(20,0)==3);
    // 3DX7+4、攻撃力5、攻撃ダイス数1。既存のダメージは維持する。
    assert(roll(3,7,4,5,1,1,0,0,0,0));
    assert(get_score()==27 && rows==3 && dice==4 && get_damage()==19);
    assert(roll(3,7,4,5,1,1,rows,get_used(),dice,get_damage()));
    assert(get_score()==48 && rows==5 && dice==6 && get_damage()==32);
    assert(roll(3,7,4,5,1,1,rows,get_used(),dice,get_damage()));
    assert(get_score()==55 && dice==7 && get_damage()==40);
    assert(!roll(3,7,4,5,1,1,rows,get_used(),dice,get_damage()));
    // 初回全1からの振り足し。2段目の1はファンブルではない。
    assert(roll(1,7,4,5,0,1,0,0,0,0));
    assert(get_failed() && get_score()==0 && get_damage()==0);
    assert(roll(1,7,4,5,0,1,1,0,0,0));
    assert(!get_failed() && get_score()==15 && get_damage()==12);
    printf("8DX7+4  達成値 %.8f  攻撃力 %.8f\n", expected(8,7,4), expectedAttack(8,7,4,10,0));
    cursor = 0;
    assert(damage_batch(0) == 0 && damage_batch(3) == 18);
    assert(damage_batch(50001) == -1);
    fixed_die = 2;
    assert(roll(999,10,9999,9999,999,1,0,0,0,0));
    assert(get_score()==10001 && get_damage()==13999);
    assert(roll(1,10,-9999,-9999,0,1,0,0,0,0));
    assert(get_score()==-9997 && get_damage()==0);
    assert(!roll(1000,10,0,0,0,1,0,0,0,0));
    assert(!roll(1,10,0,0,1000,1,0,0,0,0));
    for (int sign=-1; sign<=1; sign+=2) {
        assert(!roll(1,10,sign*10000,0,0,1,0,0,0,0));
        assert(!roll(1,10,0,sign*10000,0,1,0,0,0,0));
    }
    puts("OK");
}
