/*
Implementation by the Keccak, Keyak and Ketje Teams, namely, Guido Bertoni,
Joan Daemen, Michaël Peeters, Gilles Van Assche and Ronny Van Keer, hereby
denoted as "the implementer".

For more information, feedback or questions, please refer to our websites:
http://keccak.noekeon.org/
http://keyak.noekeon.org/
http://ketje.noekeon.org/

To the extent possible under law, the implementer has waived all copyright
and related or neighboring rights to the source code in this file.
http://creativecommons.org/publicdomain/zero/1.0/
*/

#include <stdio.h>
#include <string.h>
#include "brg_endian.h"
#include "displayIntermediateValues.h"

typedef unsigned char UINT8;
typedef unsigned long long UINT64;
typedef UINT64 tKeccakLane;

typedef char KeccakF1600_lane_size_check[(sizeof(tKeccakLane) == 8) ? 1 : -1];

#define nrRounds 24
#if (nrRounds % 2) != 0
#error "KeccakF1600OnWords assumes an even nrRounds"
#endif
static const tKeccakLane KeccakRoundConstants[nrRounds] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL, 0x8000000080008000ULL,
    0x000000000000808bULL, 0x0000000080000001ULL, 0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008aULL, 0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL, 0x000000000000800aULL, 0x800000008000000aULL,
    0x8000000080008081ULL, 0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
};
#define nrLanes 25
static const unsigned int KeccakRhoOffsets[nrLanes] = {
     0,  1, 62, 28, 27,
    36, 44,  6, 55, 20,
     3, 10, 43, 25, 39,
    41, 45, 15, 21,  8,
    18,  2, 61, 56, 14
};

/* ---------------------------------------------------------------- */

void KeccakF1600_Initialize(void)
{
    /* Tables are precomputed and the lane width is checked at compile time. */
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateInitialize(void *state)
{
    memset(state, 0, KeccakF_width/8);
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateXORBytes(void *state, const unsigned char *data, unsigned int offset, unsigned int length)
{
    unsigned char *dst = (unsigned char *)state + offset;
    unsigned int i = 0;

    for (; length - i >= sizeof(tKeccakLane); i += (unsigned int)sizeof(tKeccakLane)) {
        tKeccakLane s, d;
        memcpy(&s, dst + i, sizeof(s));
        memcpy(&d, data + i, sizeof(d));
        s ^= d;
        memcpy(dst + i, &s, sizeof(s));
    }
    for (; i < length; i++)
        dst[i] ^= data[i];
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateOverwriteBytes(void *state, const unsigned char *data, unsigned int offset, unsigned int length)
{
    memcpy((unsigned char*)state+offset, data, length);
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateOverwriteWithZeroes(void *state, unsigned int byteCount)
{
    memset(state, 0, byteCount);
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateComplementBit(void *state, unsigned int position)
{
    if (position < 1600) {
        unsigned int bytePosition = position/8;
        unsigned int bitPosition = position%8;

        ((unsigned char *)state)[bytePosition] ^= (UINT8)1 << bitPosition;
    }
}

/* ---------------------------------------------------------------- */

#if (PLATFORM_BYTE_ORDER != IS_LITTLE_ENDIAN)
static void fromBytesToWords(tKeccakLane *stateAsWords, const unsigned char *state);
static void fromWordsToBytes(unsigned char *state, const tKeccakLane *stateAsWords);
#endif
static void KeccakF1600OnWords(tKeccakLane *state);

void KeccakF1600_StatePermute(void *state)
{
#if (PLATFORM_BYTE_ORDER != IS_LITTLE_ENDIAN)
    tKeccakLane stateAsWords[KeccakF_width/64];
#endif

    if (intermediateValueFile)
        displayStateAsBytes(1, "Input of permutation", (const unsigned char *)state);
#if (PLATFORM_BYTE_ORDER == IS_LITTLE_ENDIAN)
    KeccakF1600OnWords((tKeccakLane*)state);
#else
    fromBytesToWords(stateAsWords, (const unsigned char *)state);
    KeccakF1600OnWords(stateAsWords);
    fromWordsToBytes((unsigned char *)state, stateAsWords);
#endif
    if (intermediateValueFile)
        displayStateAsBytes(1, "State after permutation", (const unsigned char *)state);
}

#if (PLATFORM_BYTE_ORDER != IS_LITTLE_ENDIAN)
static void fromBytesToWords(tKeccakLane *stateAsWords, const unsigned char *state)
{
    unsigned int i, j;

    for(i=0; i<nrLanes; i++) {
        stateAsWords[i] = 0;
        for(j=0; j<(64/8); j++)
            stateAsWords[i] |= (tKeccakLane)(state[i*(64/8)+j]) << (8*j);
    }
}

static void fromWordsToBytes(unsigned char *state, const tKeccakLane *stateAsWords)
{
    unsigned int i, j;

    for(i=0; i<nrLanes; i++)
        for(j=0; j<(64/8); j++)
            state[i*(64/8)+j] = (stateAsWords[i] >> (8*j)) & 0xFF;
}
#endif

#define ROL64_CONST(a, offset) ((((tKeccakLane)(a)) << (offset)) | (((tKeccakLane)(a)) >> (64 - (offset))))

/* Dump the full state held in the X-prefixed lane variables after round indexRound.
 * Gated by KeccakReference (like KeccakSponge.c and SnP-FBWL-default.c) so production
 * builds do not pay for mid-loop branches, stack spills, or stack-protector overhead. */
#ifdef KeccakReference
#define KeccakTraceRound(indexRound, X) \
    do { \
        if (intermediateValueFile) { \
            tKeccakLane traceLanes[nrLanes]; \
            traceLanes[ 0] = X##ba; traceLanes[ 1] = X##be; traceLanes[ 2] = X##bi; traceLanes[ 3] = X##bo; traceLanes[ 4] = X##bu; \
            traceLanes[ 5] = X##ga; traceLanes[ 6] = X##ge; traceLanes[ 7] = X##gi; traceLanes[ 8] = X##go; traceLanes[ 9] = X##gu; \
            traceLanes[10] = X##ka; traceLanes[11] = X##ke; traceLanes[12] = X##ki; traceLanes[13] = X##ko; traceLanes[14] = X##ku; \
            traceLanes[15] = X##ma; traceLanes[16] = X##me; traceLanes[17] = X##mi; traceLanes[18] = X##mo; traceLanes[19] = X##mu; \
            traceLanes[20] = X##sa; traceLanes[21] = X##se; traceLanes[22] = X##si; traceLanes[23] = X##so; traceLanes[24] = X##su; \
            displayRoundNumber(3, (indexRound)); \
            displayStateAsLanes(3, "After round (theta, rho, pi, chi, iota)", traceLanes); \
        } \
    } while (0)
#else
#define KeccakTraceRound(indexRound, X) ((void)0)
#endif

static void KeccakF1600OnWords(tKeccakLane *state)
{
    tKeccakLane Aba, Abe, Abi, Abo, Abu;
    tKeccakLane Aga, Age, Agi, Ago, Agu;
    tKeccakLane Aka, Ake, Aki, Ako, Aku;
    tKeccakLane Ama, Ame, Ami, Amo, Amu;
    tKeccakLane Asa, Ase, Asi, Aso, Asu;
    tKeccakLane BCa, BCe, BCi, BCo, BCu;
    tKeccakLane Da, De, Di, Do, Du;
    tKeccakLane Eba, Ebe, Ebi, Ebo, Ebu;
    tKeccakLane Ega, Ege, Egi, Ego, Egu;
    tKeccakLane Eka, Eke, Eki, Eko, Eku;
    tKeccakLane Ema, Eme, Emi, Emo, Emu;
    tKeccakLane Esa, Ese, Esi, Eso, Esu;
    unsigned int round;

    if (intermediateValueFile)
        displayStateAsLanes(3, "Same, with lanes as 64-bit words", state);

    Aba = state[ 0]; Abe = state[ 1]; Abi = state[ 2]; Abo = state[ 3]; Abu = state[ 4];
    Aga = state[ 5]; Age = state[ 6]; Agi = state[ 7]; Ago = state[ 8]; Agu = state[ 9];
    Aka = state[10]; Ake = state[11]; Aki = state[12]; Ako = state[13]; Aku = state[14];
    Ama = state[15]; Ame = state[16]; Ami = state[17]; Amo = state[18]; Amu = state[19];
    Asa = state[20]; Ase = state[21]; Asi = state[22]; Aso = state[23]; Asu = state[24];

    for (round = 0; round < nrRounds; round += 2) {
        /* Round (round): A -> E */
        BCa = Aba ^ Aga ^ Aka ^ Ama ^ Asa;
        BCe = Abe ^ Age ^ Ake ^ Ame ^ Ase;
        BCi = Abi ^ Agi ^ Aki ^ Ami ^ Asi;
        BCo = Abo ^ Ago ^ Ako ^ Amo ^ Aso;
        BCu = Abu ^ Agu ^ Aku ^ Amu ^ Asu;

        Da = BCu ^ ROL64_CONST(BCe, 1);
        De = BCa ^ ROL64_CONST(BCi, 1);
        Di = BCe ^ ROL64_CONST(BCo, 1);
        Do = BCi ^ ROL64_CONST(BCu, 1);
        Du = BCo ^ ROL64_CONST(BCa, 1);

        Aba ^= Da; BCa = Aba;
        Age ^= De; BCe = ROL64_CONST(Age, 44);
        Aki ^= Di; BCi = ROL64_CONST(Aki, 43);
        Amo ^= Do; BCo = ROL64_CONST(Amo, 21);
        Asu ^= Du; BCu = ROL64_CONST(Asu, 14);
        Eba = BCa ^ ((~BCe) & BCi) ^ KeccakRoundConstants[round];
        Ebe = BCe ^ ((~BCi) & BCo);
        Ebi = BCi ^ ((~BCo) & BCu);
        Ebo = BCo ^ ((~BCu) & BCa);
        Ebu = BCu ^ ((~BCa) & BCe);

        Abo ^= Do; BCa = ROL64_CONST(Abo, 28);
        Agu ^= Du; BCe = ROL64_CONST(Agu, 20);
        Aka ^= Da; BCi = ROL64_CONST(Aka,  3);
        Ame ^= De; BCo = ROL64_CONST(Ame, 45);
        Asi ^= Di; BCu = ROL64_CONST(Asi, 61);
        Ega = BCa ^ ((~BCe) & BCi);
        Ege = BCe ^ ((~BCi) & BCo);
        Egi = BCi ^ ((~BCo) & BCu);
        Ego = BCo ^ ((~BCu) & BCa);
        Egu = BCu ^ ((~BCa) & BCe);

        Abe ^= De; BCa = ROL64_CONST(Abe,  1);
        Agi ^= Di; BCe = ROL64_CONST(Agi,  6);
        Ako ^= Do; BCi = ROL64_CONST(Ako, 25);
        Amu ^= Du; BCo = ROL64_CONST(Amu,  8);
        Asa ^= Da; BCu = ROL64_CONST(Asa, 18);
        Eka = BCa ^ ((~BCe) & BCi);
        Eke = BCe ^ ((~BCi) & BCo);
        Eki = BCi ^ ((~BCo) & BCu);
        Eko = BCo ^ ((~BCu) & BCa);
        Eku = BCu ^ ((~BCa) & BCe);

        Abu ^= Du; BCa = ROL64_CONST(Abu, 27);
        Aga ^= Da; BCe = ROL64_CONST(Aga, 36);
        Ake ^= De; BCi = ROL64_CONST(Ake, 10);
        Ami ^= Di; BCo = ROL64_CONST(Ami, 15);
        Aso ^= Do; BCu = ROL64_CONST(Aso, 56);
        Ema = BCa ^ ((~BCe) & BCi);
        Eme = BCe ^ ((~BCi) & BCo);
        Emi = BCi ^ ((~BCo) & BCu);
        Emo = BCo ^ ((~BCu) & BCa);
        Emu = BCu ^ ((~BCa) & BCe);

        Abi ^= Di; BCa = ROL64_CONST(Abi, 62);
        Ago ^= Do; BCe = ROL64_CONST(Ago, 55);
        Aku ^= Du; BCi = ROL64_CONST(Aku, 39);
        Ama ^= Da; BCo = ROL64_CONST(Ama, 41);
        Ase ^= De; BCu = ROL64_CONST(Ase,  2);
        Esa = BCa ^ ((~BCe) & BCi);
        Ese = BCe ^ ((~BCi) & BCo);
        Esi = BCi ^ ((~BCo) & BCu);
        Eso = BCo ^ ((~BCu) & BCa);
        Esu = BCu ^ ((~BCa) & BCe);

        KeccakTraceRound(round, E);

        /* Round (round + 1): E -> A */
        BCa = Eba ^ Ega ^ Eka ^ Ema ^ Esa;
        BCe = Ebe ^ Ege ^ Eke ^ Eme ^ Ese;
        BCi = Ebi ^ Egi ^ Eki ^ Emi ^ Esi;
        BCo = Ebo ^ Ego ^ Eko ^ Emo ^ Eso;
        BCu = Ebu ^ Egu ^ Eku ^ Emu ^ Esu;

        Da = BCu ^ ROL64_CONST(BCe, 1);
        De = BCa ^ ROL64_CONST(BCi, 1);
        Di = BCe ^ ROL64_CONST(BCo, 1);
        Do = BCi ^ ROL64_CONST(BCu, 1);
        Du = BCo ^ ROL64_CONST(BCa, 1);

        Eba ^= Da; BCa = Eba;
        Ege ^= De; BCe = ROL64_CONST(Ege, 44);
        Eki ^= Di; BCi = ROL64_CONST(Eki, 43);
        Emo ^= Do; BCo = ROL64_CONST(Emo, 21);
        Esu ^= Du; BCu = ROL64_CONST(Esu, 14);
        Aba = BCa ^ ((~BCe) & BCi) ^ KeccakRoundConstants[round + 1];
        Abe = BCe ^ ((~BCi) & BCo);
        Abi = BCi ^ ((~BCo) & BCu);
        Abo = BCo ^ ((~BCu) & BCa);
        Abu = BCu ^ ((~BCa) & BCe);

        Ebo ^= Do; BCa = ROL64_CONST(Ebo, 28);
        Egu ^= Du; BCe = ROL64_CONST(Egu, 20);
        Eka ^= Da; BCi = ROL64_CONST(Eka,  3);
        Eme ^= De; BCo = ROL64_CONST(Eme, 45);
        Esi ^= Di; BCu = ROL64_CONST(Esi, 61);
        Aga = BCa ^ ((~BCe) & BCi);
        Age = BCe ^ ((~BCi) & BCo);
        Agi = BCi ^ ((~BCo) & BCu);
        Ago = BCo ^ ((~BCu) & BCa);
        Agu = BCu ^ ((~BCa) & BCe);

        Ebe ^= De; BCa = ROL64_CONST(Ebe,  1);
        Egi ^= Di; BCe = ROL64_CONST(Egi,  6);
        Eko ^= Do; BCi = ROL64_CONST(Eko, 25);
        Emu ^= Du; BCo = ROL64_CONST(Emu,  8);
        Esa ^= Da; BCu = ROL64_CONST(Esa, 18);
        Aka = BCa ^ ((~BCe) & BCi);
        Ake = BCe ^ ((~BCi) & BCo);
        Aki = BCi ^ ((~BCo) & BCu);
        Ako = BCo ^ ((~BCu) & BCa);
        Aku = BCu ^ ((~BCa) & BCe);

        Ebu ^= Du; BCa = ROL64_CONST(Ebu, 27);
        Ega ^= Da; BCe = ROL64_CONST(Ega, 36);
        Eke ^= De; BCi = ROL64_CONST(Eke, 10);
        Emi ^= Di; BCo = ROL64_CONST(Emi, 15);
        Eso ^= Do; BCu = ROL64_CONST(Eso, 56);
        Ama = BCa ^ ((~BCe) & BCi);
        Ame = BCe ^ ((~BCi) & BCo);
        Ami = BCi ^ ((~BCo) & BCu);
        Amo = BCo ^ ((~BCu) & BCa);
        Amu = BCu ^ ((~BCa) & BCe);

        Ebi ^= Di; BCa = ROL64_CONST(Ebi, 62);
        Ego ^= Do; BCe = ROL64_CONST(Ego, 55);
        Eku ^= Du; BCi = ROL64_CONST(Eku, 39);
        Ema ^= Da; BCo = ROL64_CONST(Ema, 41);
        Ese ^= De; BCu = ROL64_CONST(Ese,  2);
        Asa = BCa ^ ((~BCe) & BCi);
        Ase = BCe ^ ((~BCi) & BCo);
        Asi = BCi ^ ((~BCo) & BCu);
        Aso = BCo ^ ((~BCu) & BCa);
        Asu = BCu ^ ((~BCa) & BCe);

        KeccakTraceRound(round + 1, A);
    }

    state[ 0] = Aba; state[ 1] = Abe; state[ 2] = Abi; state[ 3] = Abo; state[ 4] = Abu;
    state[ 5] = Aga; state[ 6] = Age; state[ 7] = Agi; state[ 8] = Ago; state[ 9] = Agu;
    state[10] = Aka; state[11] = Ake; state[12] = Aki; state[13] = Ako; state[14] = Aku;
    state[15] = Ama; state[16] = Ame; state[17] = Ami; state[18] = Amo; state[19] = Amu;
    state[20] = Asa; state[21] = Ase; state[22] = Asi; state[23] = Aso; state[24] = Asu;
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateExtractBytes(const void *state, unsigned char *data, unsigned int offset, unsigned int length)
{
    memcpy(data, (unsigned char*)state+offset, length);
}

/* ---------------------------------------------------------------- */

void KeccakF1600_StateExtractAndXORBytes(const void *state, unsigned char *data, unsigned int offset, unsigned int length)
{
    const unsigned char *src = (const unsigned char *)state + offset;
    unsigned int i = 0;

    for (; length - i >= sizeof(tKeccakLane); i += (unsigned int)sizeof(tKeccakLane)) {
        tKeccakLane s, d;
        memcpy(&s, src + i, sizeof(s));
        memcpy(&d, data + i, sizeof(d));
        d ^= s;
        memcpy(data + i, &d, sizeof(d));
    }
    for (; i < length; i++)
        data[i] ^= src[i];
}

/* ---------------------------------------------------------------- */

void displayRoundConstants(FILE *f)
{
    unsigned int i;

    for(i=0; i<nrRounds; i++) {
        fprintf(f, "RC[%02i][0][0] = ", i);
        fprintf(f, "%08X", (unsigned int)(KeccakRoundConstants[i] >> 32));
        fprintf(f, "%08X", (unsigned int)(KeccakRoundConstants[i] & 0xFFFFFFFFULL));
        fprintf(f, "\n");
    }
    fprintf(f, "\n");
}

void displayRhoOffsets(FILE *f)
{
    unsigned int x, y;

    for(y=0; y<5; y++) for(x=0; x<5; x++) {
        fprintf(f, "RhoOffset[%i][%i] = ", x, y);
        fprintf(f, "%2i", KeccakRhoOffsets[x + 5 * y]);
        fprintf(f, "\n");
    }
    fprintf(f, "\n");
}
