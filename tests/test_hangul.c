// Tests of the 나랏글 and 2벌식 input (c/hangul.c): key sequences and the text they give. Keys as on the phone's keypad: 1 ㄱ,
// 2 ㄴ, 3 ㅏㅓ, 4 ㄹ, 5 ㅁ, 6 ㅗㅜ, 7 ㅅ, 8 ㅇ, 9 ㅣ, * 획추가, 0 ㅡ, # 쌍자음; a space finishes the syllable and types a
// space, < is backspace (inside the syllable being composed, or the last character typed)
#include "../c/hangul.h"

#include <stdio.h>
#include <string.h>

static int failures, count;

static size_t put_utf8(char *p, uint32_t cp)
{
    if (cp < 0x80) {
        p[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        p[0] = (char)(0xC0 | (cp >> 6));
        p[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    p[0] = (char)(0xE0 | (cp >> 12));
    p[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    p[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
}

static void type(const char *keys, char *text)
{
    static const char keypad[] = "123456789*0#";
    uint32_t cps[256];
    int n = 0;
    hg_state s;
    hg_init(&s);
    for (const char *k = keys; *k; k++) {
        if (*k == ' ') {
            n += hg_flush(&s, cps + n);
            cps[n++] = ' ';
        } else if (*k == '<') {
            const hg_backspace_result r = hg_backspace(&s);
            if ((r == HG_BACKSPACE_NONE || r == HG_BACKSPACE_REJOINED) && n > 0)
                n--; // the last character typed, or the syllable now composed again
        } else {
            const char *at = strchr(keypad, *k);
            n += hg_press(&s, (hg_key)(at - keypad), cps + n);
        }
    }
    n += hg_flush(&s, cps + n);
    size_t len = 0;
    for (int i = 0; i < n; i++)
        len += put_utf8(text + len, cps[i]);
    text[len] = 0;
}

static void expect(const char *keys, const char *want)
{
    char got[1024];
    type(keys, got);
    count++;
    if (strcmp(got, want) != 0) {
        printf("FAIL \"%s\": got \"%s\", expected \"%s\"\n", keys, got, want);
        failures++;
    }
}

// 2벌식: keys as on a keyboard (uppercase: with Shift); a non-letter finishes the syllable and is typed, < is backspace
static void type2(const char *keys, char *text)
{
    uint32_t cps[256];
    int n = 0;
    hg_state s;
    hg_init(&s);
    for (const char *k = keys; *k; k++) {
        const uint16_t letter = hg_dubeol_letter(*k);
        if (*k == '<') {
            const hg_backspace_result r = hg_backspace(&s);
            if ((r == HG_BACKSPACE_NONE || r == HG_BACKSPACE_REJOINED) && n > 0)
                n--;
        } else if (letter) {
            n += hg_type(&s, letter, cps + n);
        } else {
            n += hg_flush(&s, cps + n);
            cps[n++] = (uint8_t)*k;
        }
    }
    n += hg_flush(&s, cps + n);
    size_t len = 0;
    for (int i = 0; i < n; i++)
        len += put_utf8(text + len, cps[i]);
    text[len] = 0;
}

static void expect2(const char *keys, const char *want)
{
    char got[1024];
    type2(keys, got);
    count++;
    if (strcmp(got, want) != 0) {
        printf("FAIL 2벌식 \"%s\": got \"%s\", expected \"%s\"\n", keys, got, want);
        failures++;
    }
}

int main(void)
{
    // What the phone does (Samsung 나랏글)
    expect("2***", "ㄴ");
    expect("8**", "ㅇ");
    expect("1##", "ㄱ");
    expect("863", "와");
    expect("8633", "와");
    expect("86633", "워");
    expect("13 3", "가 ㅏ");

    // Letters on their own
    expect("12", "ㄱㄴ");
    expect("31", "ㅏㄱ");
    expect("1*", "ㅋ");
    expect("2*", "ㄷ");
    expect("2**", "ㅌ");
    expect("5*", "ㅂ");
    expect("5**", "ㅍ");
    expect("5***", "ㅁ");
    expect("7*", "ㅈ");
    expect("7**", "ㅊ");
    expect("7#", "ㅆ");
    expect("7*#", "ㅉ");
    expect("2*#", "ㄸ");
    expect("5*#", "ㅃ");

    // Vowels
    expect("83", "아");
    expect("833", "어");
    expect("8333", "아");
    expect("83*", "야");
    expect("833*", "여");
    expect("86", "오");
    expect("866", "우");
    expect("86*", "요");
    expect("866*", "유");
    expect("80", "으");
    expect("89", "이");
    expect("839", "애");
    expect("8339", "에");
    expect("83*9", "얘");
    expect("833*9", "예");
    expect("869", "외");
    expect("8669", "위");
    expect("809", "의");
    expect("8639", "왜");
    expect("86639", "웨");
    expect("8663", "워");

    // Words
    expect("8*32104", "한글");
    expect("8*32104 1#665", "한글 꿈");
    expect("832 7*83", "안 ㅈ아");
    expect("8327*83", "앉아");
    expect("8335*7833", "없어");
    expect("89412*3", "읽다");
    expect("163927**328*83", "괜찮아");
    expect("2*3 41", "다 ㄹㄱ");
    expect("2*341", "닭");
    expect("5663", "뭐");
    expect("80973", "의사");
    expect("7#38", "쌍");
    expect("837#3", "아싸");
    expect("2***3", "나");
    expect("13202*3", "가느다");
    expect("8*3*1#", "햒");
    expect("8*3*1##", "햑");
    expect("17*9", "ㄱ지");

    // A final that isn't one: shown after the syllable, then the next syllable's
    expect("132*#", "가ㄸ");
    expect("132*#3", "가따");
    expect("132*##", "갇");
    expect("132*#1", "가ㄸㄱ");
    expect("1327", "간ㅅ");
    expect("1327*", "갅");
    expect("1327**", "간ㅊ");
    expect("1327**3", "간차");
    expect("13271", "간ㅅㄱ");

    // Backspace
    expect("163<", "고");
    expect("1639<", "과");
    expect("131<", "가");
    expect("1327*<", "간");
    expect("13<", "ㄱ");
    expect("13<<", "");
    expect("13 <", "가");
    expect("13 <<", "");
    expect("8*32104<", "한그");
    expect("8*32104<<", "한ㄱ");
    expect("8*32104<<<", "한");
    expect("8*32104<<<<", "");

    // A vowel that took the finals of the syllable before, deleted: that syllable comes back, being composed
    expect("8*3210466<", "한글");
    expect("8*3210466<3", "한그라");
    expect("2*3413<", "닭");
    expect("2*341663<<", "닭");
    expect("1327**3<", "간ㅊ");

    // 2벌식: words, as a Korean keyboard types them
    expect2("gksrmf", "한글");
    expect2("dkssudgktpdy", "안녕하세요");
    expect2("ehRoqlqnf", "도깨비불");
    expect2("rkqt", "값");
    expect2("rkqtdl", "값이");
    expect2("rkqtl", "갑시");
    expect2("ekfr", "닭");
    expect2("ekfrdl", "닭이");
    expect2("ekfrl", "달기");
    expect2("dkswdk", "앉아");
    expect2("djqtdj", "없어");
    expect2("rhoscksgdk", "괜찮아");
    expect2("Tkd", "쌍");
    expect2("dkTk", "아싸");
    expect2("dPrl", "예기");
    expect2("dho", "왜");
    expect2("dml", "의");
    expect2("qnpfr", "뷁");
    expect2("dnl", "위");
    expect2("gksrmf, 1!", "한글, 1!");

    // 2벌식: letters on their own, and consonants that can't be finals
    expect2("r", "ㄱ");
    expect2("rs", "ㄱㄴ");
    expect2("k", "ㅏ");
    expect2("kk", "ㅏㅏ");
    expect2("hk", "ㅘ");
    expect2("rr", "ㄱㄱ");
    expect2("dkE", "아ㄸ");
    expect2("dkEk", "아따");
    expect2("dkQ", "아ㅃ");
    expect2("dkW", "아ㅉ");
    expect2("dkR", "앆");
    expect2("dkT", "았");
    expect2("rkr", "각");
    expect2("rkrr", "각ㄱ");
    expect2("rkfa", "갊");
    expect2("rkfaz", "갊ㅋ");
    expect2("kr", "ㅏㄱ");

    // 2벌식: backspace
    expect2("dho<", "오");
    expect2("dhk<", "오");
    expect2("dhl<", "오");
    expect2("dnj<", "우");
    expect2("dnp<", "우");
    expect2("dml<", "으");
    expect2("do<", "ㅇ");
    expect2("dO<", "ㅇ");
    expect2("rkqt<", "갑");
    expect2("rkqt<<", "가");
    expect2("gksrmf<", "한그");
    expect2("gksrmf<<", "한ㄱ");
    expect2("rk <", "가");
    expect2("rk <<", "");
    expect2("ekfrl<", "닭");
    expect2("gksrmfrn<", "한긁");

    printf("%d tests, %d failures\n", count, failures);
    return failures ? 1 : 0;
}
