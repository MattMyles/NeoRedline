#pragma once
// REDLINE SYNTH factory sounds, in sets of a Lead, a Chord and a Bass.
// A preset only lists what differs from the default patch (see paramTable in SynthEngine.h).
// New sounds are appended at the END of the list: a project remembers its sound by position in the list.
// presetOrder() gives the order shown to the user (by style, then list order).
#include "SynthEngine.h"

namespace c8::syn
{
enum Style { Synthwave, Outrun, CityPop, ChipTune, ItaloDisco, FutureFunk, Darksynth, Vaporwave, NumStyles };
enum Role  { Lead, Chord, Bass, NumRoles };

struct StyleInfo { const char* name; const char* jp; };

inline const StyleInfo& styleInfo (int s)
{
    static const StyleInfo t[NumStyles] = {
        { "SYNTHWAVE",   "シンセウェイブ" },
        { "OUTRUN",      "アウトラン" },
        { "CITY POP",    "シティポップ" },
        { "CHIP TUNE",   "チップチューン" },
        { "ITALO DISCO", "イタロ・ディスコ" },
        { "FUTURE FUNK", "フューチャー・ファンク" },
        { "DARKSYNTH",   "ダークシンセ" },
        { "VAPORWAVE",   "ヴェイパーウェイブ" },
    };
    return t[std::max (0, std::min (NumStyles - 1, s))];
}

inline const char* roleName (int r)
{
    static const char* t[NumRoles] = { "LEAD", "CHORD", "BASS" };
    return t[std::max (0, std::min (NumRoles - 1, r))];
}

struct Preset
{
    const char* name; const char* jp;
    Style style; Role role;
    std::vector<std::pair<int, float>> set;
};

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = {
        // ---------------- SYNTHWAVE ----------------
        { "REDLINE CHASER", "レッドライン・チェイサー", Synthwave, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.35f }, { PwmMode, 1 }, { PwmDepth, 0.25f }, { Spread, 7 },
            { Cutoff, 0.72f }, { Res, 0.25f }, { EnvAmt, 0.25f }, { FltD, 0.35f }, { FltS, 0.5f }, { FltR, 0.35f },
            { AmpA, 0.01f }, { AmpD, 0.2f }, { AmpS, 0.85f }, { AmpR, 0.35f },
            { LfoRate, 5.5f }, { LfoDelay, 0.4f }, { LfoPitch, 0.06f }, { Chorus1, 1 }, { Volume, 0.85f } } },
        { "NEON HORIZON", "ネオン地平線", Synthwave, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { PwmMode, 1 }, { PwmDepth, 0.4f }, { LfoRate, 0.35f }, { Spread, 5 },
            { Cutoff, 0.58f }, { Res, 0.12f }, { EnvAmt, 0.2f }, { KeyFol, 0.6f },
            { AmpA, 0.25f }, { AmpD, 0.8f }, { AmpS, 0.75f }, { AmpR, 0.9f },
            { FltA, 0.4f }, { FltD, 1.2f }, { FltS, 0.45f }, { FltR, 1.f }, { Chorus1, 1 }, { Volume, 0.60f } } },
        { "OUTRUN ENGINE", "疾走", Synthwave, Bass, {
            { Range, 0 }, { Saw, 1 }, { Sub, 0.5f }, { Cutoff, 0.5f }, { Res, 0.3f }, { EnvAmt, 0.45f }, { KeyFol, 0.3f },
            { FltA, 0.001f }, { FltD, 0.22f }, { FltS, 0.15f }, { FltR, 0.12f },
            { AmpA, 0.002f }, { AmpD, 0.25f }, { AmpS, 0.7f }, { AmpR, 0.12f }, { Vel, 0.7f }, { Volume, 0.78f } } },

        // ---------------- CITY POP ----------------
        { "VELVET SUNSET", "夕焼け", CityPop, Lead, {
            { Saw, 1 }, { Sub, 0.25f }, { Cutoff, 0.62f }, { Res, 0.2f }, { EnvAmt, 0.3f },
            { FltD, 0.6f }, { FltS, 0.4f }, { AmpA, 0.02f }, { AmpD, 0.4f }, { AmpS, 0.7f }, { AmpR, 0.5f },
            { LfoRate, 5.f }, { LfoDelay, 0.5f }, { LfoPitch, 0.08f }, { Chorus1, 1 }, { Volume, 0.77f } } },
        { "MIDNIGHT FM", "深夜放送", CityPop, Chord, {
            { Saw, 0 }, { Pulse, 1 }, { Pw, 0.3f }, { PwmMode, 1 }, { PwmDepth, 0.15f }, { LfoRate, 0.6f },
            { Cutoff, 0.55f }, { Res, 0.1f }, { EnvAmt, 0.35f },
            { FltA, 0.002f }, { FltD, 0.9f }, { FltS, 0.25f }, { FltR, 0.5f },
            { AmpA, 0.005f }, { AmpD, 1.2f }, { AmpS, 0.45f }, { AmpR, 0.6f }, { Vel, 0.8f }, { Chorus1, 1 }, { Volume, 0.40f } } },
        { "AOYAMA GROOVE", "青山グルーヴ", CityPop, Bass, {
            { Range, 0 }, { Saw, 0 }, { Pulse, 1 }, { Pw, 0.35f }, { Sub, 0.35f },
            { Cutoff, 0.48f }, { Res, 0.25f }, { EnvAmt, 0.5f }, { KeyFol, 0.4f },
            { FltA, 0.001f }, { FltD, 0.18f }, { FltS, 0.1f }, { FltR, 0.1f },
            { AmpA, 0.001f }, { AmpD, 0.3f }, { AmpS, 0.6f }, { AmpR, 0.1f }, { Vel, 0.8f }, { Volume, 0.79f } } },

        // ---------------- CHIP TUNE ----------------
        { "PIXEL BLAZE", "ピクセル・ブレイズ", ChipTune, Lead, {
            { Saw, 0 }, { Pulse, 1 }, { Pw, 0.25f }, { Cutoff, 1.f }, { Res, 0.f }, { EnvAmt, 0.f }, { KeyFol, 0.f },
            { AmpA, 0.001f }, { AmpD, 0.1f }, { AmpS, 0.75f }, { AmpR, 0.06f },
            { LfoRate, 6.5f }, { LfoDelay, 0.15f }, { LfoPitch, 0.1f }, { Vel, 0.3f }, { Volume, 0.71f } } },
        { "ARCADE HYMN", "アーケード", ChipTune, Chord, {
            { Saw, 0 }, { Pulse, 1 }, { Pw, 0.125f }, { Cutoff, 1.f }, { Res, 0.f }, { EnvAmt, 0.f }, { KeyFol, 0.f },
            { AmpA, 0.001f }, { AmpD, 0.5f }, { AmpS, 0.4f }, { AmpR, 0.08f }, { Vel, 0.3f }, { Volume, 0.36f } } },
        { "TRIANGLE TREMOR", "トライアングル・ベース", ChipTune, Bass, {
            { Range, 0 }, { Saw, 0 }, { Tri, 1 }, { Cutoff, 1.f }, { Res, 0.f }, { EnvAmt, 0.f }, { KeyFol, 0.f },
            { AmpA, 0.001f }, { AmpD, 0.001f }, { AmpS, 1.f }, { AmpR, 0.03f }, { Vel, 0.2f }, { Volume, 0.78f } } },

        // ---------------- ITALO DISCO ----------------
        { "CHROME STROBE", "クローム・ストロボ", ItaloDisco, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.4f }, { PwmMode, 1 }, { PwmDepth, 0.3f }, { Spread, 9 },
            { Cutoff, 0.8f }, { Res, 0.2f }, { EnvAmt, 0.15f },
            { AmpA, 0.005f }, { AmpD, 0.3f }, { AmpS, 0.8f }, { AmpR, 0.25f },
            { LfoRate, 4.f }, { LfoDelay, 0.3f }, { LfoPitch, 0.05f }, { Chorus1, 1 }, { Volume, 0.87f } } },
        { "ROMAN STAB", "ローマン・スタブ", ItaloDisco, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Cutoff, 0.45f }, { Res, 0.2f }, { EnvAmt, 0.55f },
            { FltA, 0.001f }, { FltD, 0.25f }, { FltS, 0.1f }, { FltR, 0.2f },
            { AmpA, 0.002f }, { AmpD, 0.35f }, { AmpS, 0.3f }, { AmpR, 0.2f }, { Vel, 0.7f }, { Chorus1, 1 }, { Volume, 0.75f } } },
        { "OCTAVE PULSE", "オクターブ・パルス", ItaloDisco, Bass, {
            { Range, 0 }, { Saw, 1 }, { Sub, 0.4f }, { Cutoff, 0.45f }, { Res, 0.2f }, { EnvAmt, 0.4f }, { KeyFol, 0.5f },
            { FltD, 0.15f }, { FltS, 0.2f }, { AmpD, 0.18f }, { AmpS, 0.5f }, { AmpR, 0.08f }, { Volume, 0.83f } } },

        // ---------------- FUTURE FUNK ----------------
        { "CANDY CIRCUIT", "キャンディ・サーキット", FutureFunk, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.3f }, { Spread, 10 }, { Chorus1, 1 }, { Chorus2, 1 },
            { Cutoff, 0.78f }, { Res, 0.3f }, { EnvAmt, 0.3f }, { FltD, 0.25f }, { FltS, 0.5f },
            { AmpA, 0.003f }, { AmpD, 0.3f }, { AmpS, 0.75f }, { AmpR, 0.3f },
            { LfoRate, 6.f }, { LfoDelay, 0.3f }, { LfoPitch, 0.1f }, { Volume, 0.89f } } },
        { "FILTER FLARE", "フィルター・フレア", FutureFunk, Chord, {
            { Saw, 1 }, { Sub, 0.2f }, { Spread, 6 }, { Cutoff, 0.42f }, { Res, 0.35f }, { EnvAmt, 0.6f },
            { FltA, 0.15f }, { FltD, 0.6f }, { FltS, 0.2f }, { FltR, 0.5f },
            { AmpA, 0.02f }, { AmpD, 0.6f }, { AmpS, 0.65f }, { AmpR, 0.4f }, { Chorus1, 1 }, { Volume, 0.63f } } },
        { "RUBBER SLAP", "ラバー・スラップ", FutureFunk, Bass, {
            { Range, 0 }, { Saw, 1 }, { Pulse, 1 }, { Pw, 0.3f }, { Sub, 0.5f },
            { Cutoff, 0.4f }, { Res, 0.4f }, { EnvAmt, 0.65f },
            { FltA, 0.001f }, { FltD, 0.12f }, { FltS, 0.05f }, { FltR, 0.1f },
            { AmpD, 0.22f }, { AmpS, 0.4f }, { AmpR, 0.08f }, { Vel, 0.9f }, { Volume, 0.95f } } },

        // ---------------- DARKSYNTH ----------------
        { "CRIMSON ALARM", "警報", Darksynth, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Spread, 14 },
            { Cutoff, 0.6f }, { Res, 0.45f }, { EnvAmt, 0.3f }, { FltD, 0.5f }, { FltS, 0.4f },
            { LfoFilt, 0.15f }, { LfoRate, 1.5f },
            { AmpA, 0.005f }, { AmpD, 0.4f }, { AmpS, 0.8f }, { AmpR, 0.4f }, { Volume, 0.92f } } },
        { "OBSIDIAN CHOIR", "黒曜石", Darksynth, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.4f }, { PwmMode, 1 }, { PwmDepth, 0.3f }, { Spread, 10 },
            { Cutoff, 0.38f }, { Res, 0.2f }, { EnvAmt, 0.25f },
            { FltA, 0.8f }, { FltD, 2.f }, { FltS, 0.5f }, { FltR, 1.5f },
            { AmpA, 0.6f }, { AmpD, 1.5f }, { AmpS, 0.8f }, { AmpR, 1.8f },
            { LfoFilt, 0.1f }, { LfoRate, 0.2f }, { Chorus1, 1 }, { Volume, 0.59f } } },
        { "REACTOR GRIND", "原子炉", Darksynth, Bass, {
            { Range, 0 }, { Saw, 1 }, { Pulse, 1 }, { Pw, 0.45f }, { Sub, 0.6f }, { Noise, 0.03f },
            { Cutoff, 0.35f }, { Res, 0.5f }, { EnvAmt, 0.4f },
            { FltA, 0.001f }, { FltD, 0.3f }, { FltS, 0.2f }, { FltR, 0.15f },
            { AmpA, 0.001f }, { AmpD, 0.4f }, { AmpS, 0.8f }, { AmpR, 0.15f },
            { LfoFilt, 0.2f }, { LfoRate, 3.f }, { Volume, 0.87f } } },

        // ---------------- VAPORWAVE ----------------
        { "PASTEL MIRAGE", "蜃気楼", Vaporwave, Lead, {
            { Saw, 0 }, { Pulse, 1 }, { Pw, 0.35f }, { PwmMode, 1 }, { PwmDepth, 0.3f }, { Tri, 1 }, { Spread, 8 },
            { Chorus1, 1 }, { Chorus2, 1 }, { Cutoff, 0.6f }, { Res, 0.15f }, { EnvAmt, 0.1f },
            { AmpA, 0.08f }, { AmpD, 0.6f }, { AmpS, 0.75f }, { AmpR, 1.f },
            { LfoRate, 4.5f }, { LfoDelay, 0.8f }, { LfoPitch, 0.12f }, { Volume, 0.63f } } },
        { "AQUA ATRIUM", "アクア・アトリウム", Vaporwave, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Spread, 10 }, { Chorus1, 1 }, { Chorus2, 1 },
            { Cutoff, 0.5f }, { Res, 0.1f }, { EnvAmt, 0.2f },
            { FltA, 0.6f }, { FltD, 1.5f }, { FltS, 0.6f }, { FltR, 1.6f },
            { AmpA, 0.5f }, { AmpD, 1.5f }, { AmpS, 0.8f }, { AmpR, 2.f },
            { LfoFilt, 0.1f }, { LfoRate, 0.25f }, { Volume, 0.83f } } },
        { "SUBMARINE LOUNGE", "潜水艦", Vaporwave, Bass, {
            { Range, 0 }, { Saw, 0 }, { Tri, 1 }, { Sub, 0.4f }, { Cutoff, 0.45f }, { Res, 0.1f }, { EnvAmt, 0.2f },
            { AmpA, 0.01f }, { AmpD, 0.5f }, { AmpS, 0.8f }, { AmpR, 0.4f }, { Volume, 0.79f } } },

        // ---------------- SYNTHWAVE, more sets ----------------
        // set 2: night cruising, soft and chorused
        { "MIDNIGHT CRUISER", "ミッドナイト・クルーザー", Synthwave, Lead, {
            { Saw, 1 }, { Spread, 8 }, { Cutoff, 0.66f }, { Res, 0.15f }, { EnvAmt, 0.2f }, { FltD, 0.5f }, { FltS, 0.5f },
            { AmpA, 0.02f }, { AmpD, 0.3f }, { AmpS, 0.8f }, { AmpR, 0.5f },
            { LfoRate, 5.f }, { LfoDelay, 0.6f }, { LfoPitch, 0.09f }, { Chorus1, 1 }, { Volume, 0.86f } } },
        { "TAIL LIGHT HAZE", "テールライト", Synthwave, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.45f }, { PwmMode, 1 }, { PwmDepth, 0.35f }, { LfoRate, 0.4f }, { Spread, 7 },
            { Cutoff, 0.5f }, { Res, 0.1f }, { EnvAmt, 0.15f },
            { FltA, 0.3f }, { FltD, 1.f }, { FltS, 0.5f }, { FltR, 1.2f },
            { AmpA, 0.35f }, { AmpD, 0.8f }, { AmpS, 0.8f }, { AmpR, 1.2f }, { Chorus1, 1 }, { Chorus2, 1 }, { Volume, 0.63f } } },
        { "ASPHALT PULSE", "アスファルト", Synthwave, Bass, {
            { Range, 0 }, { Saw, 0 }, { Pulse, 1 }, { Pw, 0.4f }, { PwmMode, 1 }, { PwmDepth, 0.3f }, { LfoRate, 0.5f }, { Sub, 0.3f },
            { Cutoff, 0.42f }, { Res, 0.25f }, { EnvAmt, 0.35f }, { KeyFol, 0.3f },
            { FltA, 0.001f }, { FltD, 0.16f }, { FltS, 0.2f }, { FltR, 0.1f },
            { AmpA, 0.003f }, { AmpD, 0.3f }, { AmpS, 0.7f }, { AmpR, 0.1f }, { Vel, 0.7f }, { Volume, 0.78f } } },
        // set 3: short, snappy plucks and stabs
        { "SCANLINE PLUCK", "走査線", Synthwave, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.3f }, { Spread, 6 },
            { Cutoff, 0.45f }, { Res, 0.2f }, { EnvAmt, 0.55f }, { FltA, 0.001f }, { FltD, 0.22f }, { FltS, 0.1f }, { FltR, 0.2f },
            { AmpA, 0.002f }, { AmpD, 0.25f }, { AmpS, 0.35f }, { AmpR, 0.2f }, { Vel, 0.7f }, { Chorus1, 1 }, { Volume, 0.94f } } },
        { "GRID STAB", "グリッド・スタブ", Synthwave, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Spread, 5 },
            { Cutoff, 0.5f }, { Res, 0.15f }, { EnvAmt, 0.5f }, { FltA, 0.001f }, { FltD, 0.2f }, { FltS, 0.15f }, { FltR, 0.2f },
            { AmpA, 0.003f }, { AmpD, 0.3f }, { AmpS, 0.35f }, { AmpR, 0.25f }, { Vel, 0.7f }, { Chorus1, 1 }, { Chorus2, 1 }, { Volume, 0.85f } } },
        { "CHROME OCTAVES", "クローム・オクターブ", Synthwave, Bass, {
            { Range, 0 }, { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Sub, 0.35f },
            { Cutoff, 0.5f }, { Res, 0.3f }, { EnvAmt, 0.5f }, { KeyFol, 0.4f },
            { FltA, 0.001f }, { FltD, 0.14f }, { FltS, 0.2f }, { FltR, 0.1f },
            { AmpA, 0.002f }, { AmpD, 0.15f }, { AmpS, 0.6f }, { AmpR, 0.06f }, { Volume, 0.96f } } },
        // set 4: slow and dreamy
        { "AFTERGLOW SINGER", "残光", Synthwave, Lead, {
            { Saw, 1 }, { Tri, 1 }, { Spread, 5 }, { Chorus1, 1 }, { Chorus2, 1 },
            { Cutoff, 0.55f }, { Res, 0.1f }, { EnvAmt, 0.1f },
            { AmpA, 0.06f }, { AmpD, 0.5f }, { AmpS, 0.8f }, { AmpR, 1.f },
            { LfoRate, 4.8f }, { LfoDelay, 0.8f }, { LfoPitch, 0.1f }, { Volume, 0.81f } } },
        { "DUSK STRINGS", "黄昏", Synthwave, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.4f }, { PwmMode, 1 }, { PwmDepth, 0.4f }, { LfoRate, 0.3f }, { Spread, 8 },
            { Chorus1, 1 }, { Chorus2, 1 }, { Cutoff, 0.48f }, { Res, 0.08f }, { EnvAmt, 0.15f },
            { FltA, 0.5f }, { FltD, 1.5f }, { FltS, 0.55f }, { FltR, 1.6f },
            { AmpA, 0.6f }, { AmpD, 1.f }, { AmpS, 0.85f }, { AmpR, 1.8f }, { Volume, 0.54f } } },
        { "SLOW TIDE", "潮", Synthwave, Bass, {
            { Range, 0 }, { Saw, 1 }, { Sub, 0.5f }, { Cutoff, 0.35f }, { Res, 0.1f }, { EnvAmt, 0.25f },
            { FltD, 0.4f }, { FltS, 0.4f }, { AmpA, 0.008f }, { AmpD, 0.5f }, { AmpS, 0.8f }, { AmpR, 0.3f }, { Volume, 0.79f } } },

        // ---------------- OUTRUN ----------------
        // set 1: bright and driving
        { "PALM HIGHWAY", "パーム・ハイウェイ", Outrun, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.4f }, { PwmMode, 1 }, { PwmDepth, 0.2f }, { Spread, 8 }, { Chorus1, 1 }, { Chorus2, 1 },
            { Cutoff, 0.85f }, { Res, 0.2f }, { EnvAmt, 0.15f },
            { AmpA, 0.004f }, { AmpD, 0.25f }, { AmpS, 0.85f }, { AmpR, 0.25f },
            { LfoRate, 5.5f }, { LfoDelay, 0.3f }, { LfoPitch, 0.07f }, { Volume, 0.94f } } },
        { "SUNBURST CHORDS", "サンバースト", Outrun, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Spread, 6 }, { Chorus1, 1 },
            { Cutoff, 0.62f }, { Res, 0.15f }, { EnvAmt, 0.35f },
            { FltA, 0.005f }, { FltD, 0.5f }, { FltS, 0.45f }, { FltR, 0.4f },
            { AmpA, 0.01f }, { AmpD, 0.6f }, { AmpS, 0.7f }, { AmpR, 0.45f }, { Volume, 0.66f } } },
        { "TURBO PULSE", "ターボ・パルス", Outrun, Bass, {
            { Range, 0 }, { Saw, 1 }, { Pulse, 1 }, { Pw, 0.5f }, { Sub, 0.3f },
            { Cutoff, 0.55f }, { Res, 0.25f }, { EnvAmt, 0.4f }, { KeyFol, 0.4f },
            { FltD, 0.12f }, { FltS, 0.25f }, { AmpD, 0.2f }, { AmpS, 0.7f }, { AmpR, 0.08f }, { Volume, 1.00f } } },
        // set 2: a glittering pluck, a swell and a rev-limiter bass
        { "GLITTER PLUCK", "グリッター・プラック", Outrun, Lead, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.25f }, { Spread, 5 }, { Chorus1, 1 }, { Chorus2, 1 },
            { Cutoff, 0.7f }, { Res, 0.2f }, { EnvAmt, 0.4f }, { FltA, 0.001f }, { FltD, 0.3f }, { FltS, 0.3f }, { FltR, 0.3f },
            { AmpA, 0.002f }, { AmpD, 0.35f }, { AmpS, 0.4f }, { AmpR, 0.3f }, { Volume, 0.86f } } },
        { "CHECKERED FLAG", "チェッカーフラッグ", Outrun, Chord, {
            { Saw, 1 }, { Pulse, 1 }, { Pw, 0.45f }, { Spread, 6 }, { Chorus1, 1 },
            { Cutoff, 0.5f }, { Res, 0.15f }, { EnvAmt, 0.45f },
            { FltA, 0.12f }, { FltD, 0.4f }, { FltS, 0.5f }, { FltR, 0.5f },
            { AmpA, 0.08f }, { AmpD, 0.5f }, { AmpS, 0.75f }, { AmpR, 0.6f }, { Volume, 0.66f } } },
        { "REV LIMITER", "レブリミッター", Outrun, Bass, {
            { Range, 0 }, { Saw, 1 }, { Sub, 0.4f }, { Cutoff, 0.38f }, { Res, 0.35f }, { EnvAmt, 0.5f }, { LfoFilt, 0.25f }, { LfoRate, 7.5f },
            { FltA, 0.001f }, { FltD, 0.2f }, { FltS, 0.3f }, { FltR, 0.1f },
            { AmpA, 0.002f }, { AmpD, 0.25f }, { AmpS, 0.75f }, { AmpR, 0.08f }, { Vel, 0.7f }, { Volume, 0.78f } } },
    };
    return list;
}

// The order the sounds are shown and stepped through: by style, and within a style in list order.
inline const std::vector<int>& presetOrder()
{
    static const std::vector<int> order = []
    {
        std::vector<int> o;
        for (int style = 0; style < NumStyles; ++style)
            for (int i = 0; i < (int) presets().size(); ++i)
                if (presets()[(size_t) i].style == style) o.push_back (i);
        return o;
    }();
    return order;
}

// every parameter of a preset: the default patch with the preset's settings on top
inline std::array<float, NumParams> presetValues (const Preset& p)
{
    auto v = defaultValues();
    for (const auto& kv : p.set) v[(size_t) kv.first] = kv.second;
    return v;
}
} // namespace c8::syn
