// Лаб. 03: IDEA и ГОСТ 28147-89 (Магма), простой C++ код
// Сборка: g++ -O2 -std=c++17 crypto.cpp -o crypto
// Запуск: ./crypto -Eidea TEXT [keyhex]   |   ./crypto -Didea HEX [keyhex]
//         ./crypto -Egost TEXT [keyhex]   |   ./crypto -Dgost HEX [keyhex]
#include <cstdint>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef vector<u8> Bytes;

// ---------- вспомогательные функции ----------
// Читает 2 байта из памяти и собирает из них число (старший байт первый)
u16 load16be(const u8* p) { return (p[0] << 8) | p[1]; }
// Обратное: записывает 16-битное число в 2 байта
void store16be(u8* p, u16 v) { p[0] = v >> 8; p[1] = v; }
// То же для 4 байт -> 32-битное число
u32 load32be(const u8* p) { return ((u32)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }
// Записывает 32-битное число в 4 байта
void store32be(u8* p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

// PKCS#7: добавляем N байт со значением N (N = 1..8)
// Добивает данные до кратности 8 байтам (PKCS#7):
// если не хватает 5 байт, добавляем 05 05 05 05 05
Bytes padding(Bytes d) {
    u8 n = 8 - d.size() % 8;
    d.insert(d.end(), n, n);
    return d;
}
// Убирает добавленные байты: последний байт говорит, сколько отрезать
Bytes unpadding(Bytes d) {
    if (!d.empty() && d.back() >= 1 && d.back() <= 8) d.resize(d.size() - d.back());
    return d;
}

// Байты -> строка вида "1D3B83..." для вывода на экран
string toHex(const Bytes& b) {
    string s; char t[3];
    for (u8 x : b) { snprintf(t, 3, "%02X", x); s += t; }
    return s;
}
// Строка hex -> байты. Если строка неверная, возвращает пустой результат
Bytes fromHex(const string& s) {
    Bytes b;
    if (s.size() % 2) return b;
    for (char c : s) if (!isxdigit((unsigned char)c)) return Bytes();   // не hex -> пусто
    for (size_t i = 0; i + 1 < s.size(); i += 2) b.push_back(stoi(s.substr(i, 2), nullptr, 16));
    return b;
}

// ---------- IDEA ----------
// Умножение для IDEA: (a*b) mod 65537. Особое правило: 0 считается за 65536
u16 mul65537(u16 a, u16 b) {                 // умножение mod 65537, 0 == 65536
    uint64_t x = a ? a : 65536, y = b ? b : 65536;
    u32 r = (x * y) % 65537;
    return r == 65536 ? 0 : r;
}
// Число, которое в сумме с a даёт 0 (mod 65536), т.е. "минус a"
u16 addinv(u16 a) { return (0 - a) & 0xFFFF; }
// Число, которое при умножении на a даёт 1 (mod 65537) - обратное по умножению
// Ищется алгоритмом Евклида
u16 mulinv(u16 a) {                          // расширенный алгоритм Евклида
    if (a == 0) return 0;
    int t = 0, nt = 1, r = 65537, nr = a;
    while (nr) {
        int q = r / nr, tmp;
        tmp = t - q * nt; t = nt; nt = tmp;
        tmp = r - q * nr; r = nr; nr = tmp;
    }
    if (t < 0) t += 65537;
    return t == 65536 ? 0 : t;
}

typedef u16 IdeaKeys[52];

// Из 128-битного ключа делает 52 подключа по 16 бит:
// первые 8 берём как есть, потом сдвигаем ключ на 25 бит и берём ещё 8, и так далее
void IDEA_keyexp(const u8 key[16], IdeaKeys Z) {
    u16 W[8], T[8];
    for (int i = 0; i < 8; i++) W[i] = load16be(key + 2 * i);
    for (int i = 0; i < 52; i++) {
        if (i > 0 && i % 8 == 0) {           // сдвиг ключа влево на 25 бит
            for (int j = 0; j < 8; j++)
                T[j] = (W[(j + 1) % 8] << 9) | (W[(j + 2) % 8] >> 7);
            for (int j = 0; j < 8; j++) W[j] = T[j];
        }
        Z[i] = W[i % 8];
    }
}

// Шифрует один блок 8 байт: 8 раундов перемешивания + финальный шаг.
// Для расшифрования сюда же передаём подключи из IDEA_invkeys
void IDEA_encrypt(const IdeaKeys Z, u8 data[8]) {   // расшифрование = то же с другими ключами
    u16 X1 = load16be(data), X2 = load16be(data + 2),
        X3 = load16be(data + 4), X4 = load16be(data + 6);
    int j = 0;
    for (int r = 0; r < 8; r++) {
        u16 Y1 = mul65537(X1, Z[j++]);
        u16 Y2 = X2 + Z[j++];
        u16 Y3 = X3 + Z[j++];
        u16 Y4 = mul65537(X4, Z[j++]);
        u16 t0 = Y1 ^ Y3, t1 = Y2 ^ Y4;
        u16 t2 = mul65537(t0, Z[j++]);
        u16 t3 = t1 + t2;
        u16 t4 = mul65537(t3, Z[j++]);
        u16 t5 = t2 + t4;
        X1 = Y1 ^ t4;  X2 = Y3 ^ t4;         // средние регистры меняются местами
        X3 = Y2 ^ t5;  X4 = Y4 ^ t5;
    }
    store16be(data,     mul65537(X1, Z[48]));
    store16be(data + 2, X3 + Z[49]);
    store16be(data + 4, X2 + Z[50]);
    store16be(data + 6, mul65537(X4, Z[51]));
}

// Строит подключи для расшифрования из подключей шифрования
// (обратные по умножению/сложению, в обратном порядке)
void IDEA_invkeys(const IdeaKeys EK, IdeaKeys DK) {
    DK[0] = mulinv(EK[48]); DK[1] = addinv(EK[49]);
    DK[2] = addinv(EK[50]); DK[3] = mulinv(EK[51]);
    DK[4] = EK[46];         DK[5] = EK[47];
    for (int r = 2; r <= 8; r++) {
        int d = 6 * (r - 1), s = 6 * (9 - r);
        DK[d]     = mulinv(EK[s]);     DK[d + 1] = addinv(EK[s + 2]);
        DK[d + 2] = addinv(EK[s + 1]); DK[d + 3] = mulinv(EK[s + 3]);
        DK[d + 4] = EK[s - 2];         DK[d + 5] = EK[s - 1];
    }
    DK[48] = mulinv(EK[0]); DK[49] = addinv(EK[1]);
    DK[50] = addinv(EK[2]); DK[51] = mulinv(EK[3]);
}

// ---------- ГОСТ (Магма) ----------
const u8 sbox[8][16] = {
    {12,4,6,2,10,5,11,9,14,8,13,7,0,3,15,1},
    {6,8,2,3,9,10,5,12,1,14,4,7,11,13,0,15},
    {11,3,5,8,2,15,10,13,14,1,7,4,12,9,6,0},
    {12,8,2,1,13,4,15,6,7,0,10,5,3,14,9,11},
    {7,15,5,10,8,1,6,13,0,9,3,14,11,4,2,12},
    {5,13,15,6,9,2,12,10,11,7,8,1,4,3,14,0},
    {8,14,2,5,6,9,1,12,15,4,11,0,13,10,3,7},
    {1,7,14,13,0,5,8,3,4,15,10,6,9,12,11,2}};

// Циклический сдвиг битов влево на n позиций
u32 ROL32(u32 x, int n) { return (x << n) | (x >> (32 - n)); }
// Замена по S-блоку: 32-битное число делится на 8 тетрад (по 4 бита),
// каждая заменяется значением из своей строки таблицы
u32 T(u32 a) {                               // S-блок по 8 тетрадам
    u32 r = 0;
    for (int i = 0; i < 8; i++) r |= (u32)sbox[i][(a >> (4 * i)) & 0xF] << (4 * i);
    return r;
}

// 256-битный ключ режем на 8 подключей по 32 бита
void GOST_keyexp(const u8 key[32], u32 K[8]) {
    for (int i = 0; i < 8; i++) K[i] = load32be(key + 4 * i);
}

// Одна функция и для шифрования, и для расшифрования (флаг decrypt).
// 32 раунда: правая часть + ключ -> S-блок -> сдвиг на 11 -> XOR с левой -> обмен половин.
// При расшифровании ключи идут в обратном порядке
void GOST_core(const u32 K[8], u8 data[8], bool decrypt) {
    u32 N2 = load32be(data), N1 = load32be(data + 4);
    for (int i = 0; i < 32; i++) {
        u32 k;
        if (!decrypt) k = (i < 24) ? K[i % 8] : K[7 - (i - 24)];
        else          k = (i < 8)  ? K[i]     : K[7 - ((i - 8) % 8)];
        u32 CM3 = ROL32(T(N1 + k), 11) ^ N2;
        if (i < 31) { N2 = N1; N1 = CM3; }   // обмен
        else        { N2 = CM3; }            // 32-й раунд без обмена
    }
    store32be(data, N2);
    store32be(data + 4, N1);
}
// Удобные обёртки над GOST_core
void GOST_encrypt(const u32 K[8], u8 d[8]) { GOST_core(K, d, false); }
void GOST_decrypt(const u32 K[8], u8 d[8]) { GOST_core(K, d, true); }

// ---------- main ----------
// Разбор аргументов командной строки, подготовка ключей,
// шифрование/расшифрование блоков по 8 байт и вывод результата
int main(int argc, char** argv) {
    if (argc < 3) { cout << "Usage: " << argv[0] << " -E|-D idea|gost TEXT|HEX [keyhex]\n"; return 1; }
    string mode = argv[1];
    bool enc = mode[1] == 'E';
    bool idea = mode.substr(2) == "idea";
    string input = argv[2];

    // ключи по умолчанию - из примеров лабораторной
    string keyHex = idea ? "00010002000300040005000600070008"
                         : "ffeeddccbbaa99887766554433221100f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff";
    if (argc > 3) keyHex = argv[3];
    Bytes key = fromHex(keyHex);
    if (key.size() != (idea ? 16u : 32u)) { cout << "bad key: need hex, " << (idea ? 32 : 64) << " chars\n"; return 1; }

    IdeaKeys EK, DK;
    u32 K[8];
    if (idea) { IDEA_keyexp(key.data(), EK); IDEA_invkeys(EK, DK); }
    else        GOST_keyexp(key.data(), K);

    Bytes data = enc ? padding(Bytes(input.begin(), input.end())) : fromHex(input);
    if (data.empty() || data.size() % 8) { cout << "bad data: need hex, multiple of 16 chars\n"; return 1; }

    for (size_t i = 0; i < data.size(); i += 8) {     // режим ECB
        u8* b = &data[i];
        if (idea) IDEA_encrypt(enc ? EK : DK, b);
        else if (enc) GOST_encrypt(K, b);
        else          GOST_decrypt(K, b);
    }

    cout << "key: " << keyHex << "\n";
    if (enc) cout << "enc: " << toHex(data) << "\n";
    else { Bytes p = unpadding(data); cout << "dec: " << string(p.begin(), p.end()) << "\n"; }
}