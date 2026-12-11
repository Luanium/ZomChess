#include "RaylibAudioManagerReal.h"
#include "GameConstants.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <string_view>
#include <vector>

namespace RaylibSoundSynth {

static constexpr int SAMPLE_RATE = 44100;

static inline float envelope(float t, float dur, float attack, float decay) {
    if (t < attack) return t / attack;
    if (t > dur - decay) return (dur - t) / decay;
    return 1.0f;
}

static inline float noisef(std::mt19937& rng) {
    static std::uniform_real_distribution<float> d(-1.f, 1.f);
    return d(rng);
}

static Sound bufferToSound(const std::vector<float>& samples) {
    std::vector<short> pcm(samples.size());
    for (size_t i = 0; i < samples.size(); ++i) {
        float s = std::max(-1.f, std::min(1.f, samples[i]));
        pcm[i] = (short)(s * 32767.f);
    }
    Wave wave = { 0 };
    wave.frameCount = (unsigned int)pcm.size();
    wave.sampleRate = SAMPLE_RATE;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = pcm.data();
    Sound s = LoadSoundFromWave(wave); // copies data internally
    return s;
}

static Sound makeAirstrikeFlyover() {
    constexpr float dur=GameConstants::Presentation::AIRSTRIKE_FLYOVER_SECONDS;
    std::vector<float> samples(static_cast<size_t>(dur*SAMPLE_RATE));
    std::mt19937 rng(804);
    float phase=0.f, low=0.f, mid=0.f;
    for(size_t i=0;i<samples.size();++i){
        float t=float(i)/SAMPLE_RATE, u=t/dur;
        float offset=(u-.5f)*5.f;
        float gain=1.f/(1.f+offset*offset);
        float fade=std::min(1.f,std::min(u*10.f,(1.f-u)*10.f));
        // Doppler pitch falls continuously as the aircraft passes overhead.
        float doppler=1.f-.24f*std::tanh((u-.5f)*9.f);
        phase+=2.f*PI*105.f*doppler/SAMPLE_RATE;
        float noise=noisef(rng);
        low+=.035f*(noise-low);
        mid+=.18f*(noise-mid);
        float turbine=.22f*std::sin(phase)+.12f*std::sin(phase*2.f)+.07f*std::sin(phase*5.f);
        float roar=.75f*low+.42f*mid+.07f*noise;
        samples[i]=(turbine+roar)*gain*fade*(.9f+.1f*std::sin(phase*.11f));
    }
    return bufferToSound(samples);
}

static Sound makeFootstep() {
    constexpr float dur=.19f;
    std::vector<float> s(size_t(dur*SAMPLE_RATE));
    std::mt19937 rng(842);
    float low=0,mid=0;
    for(size_t i=0;i<s.size();++i){
        float t=float(i)/SAMPLE_RATE,n=noisef(rng);
        low+=.035f*(n-low);mid+=.22f*(n-mid);
        float heel=std::exp(-t*48)*(.42f*std::sin(2*PI*105*t)+.7f*low);
        float toe=t>.065f?std::exp(-(t-.065f)*45)*(.32f*mid+.18f*n):0;
        s[i]=(heel+toe)*envelope(t,dur,.004f,.035f)*.65f;
    }
    return bufferToSound(s);
}
static Sound makeTypingKeyVariant(int seed){
    constexpr float dur=.078f;
    std::vector<float> s(size_t(dur*SAMPLE_RATE));
    std::mt19937 rng(seed);
    float body=0,mid=0,prev=0;
    for(size_t i=0;i<s.size();++i){
        float t=float(i)/SAMPLE_RATE,n=noisef(rng);
        body+=.09f*(n-body);
        mid+=.36f*(n-mid);
        float snap=n-prev;prev=n;
        auto impact=[&](float start,float decay){
            float age=t-start;
            return age>=0?std::exp(-age*decay)*std::min(1.f,age*9000.f):0.f;
        };
        // Plastic switch snap, keycap bottom-out and quieter return.
        // Broadband transients only: no pitched oscillator or electronic beep.
        float click=(.24f*snap+.32f*(mid-body))*impact(.001f,620.f);
        float clack=(.85f*body+.48f*mid+.12f*snap)*impact(seed==91?.006f:.008f,190.f);
        float release=(.32f*mid+.16f*snap)*impact(seed==91?.047f:.052f,410.f);
        s[i]=std::clamp((click+clack+release)*.75f,-1.f,1.f);
    }
    return bufferToSound(s);
}
static Sound makeTypingKey(){return makeTypingKeyVariant(91);}
static Sound makeTypingKeyB(){return makeTypingKeyVariant(92);}
static Sound makeHumanDeath(){
    // Filtered glottal pulses and breath, with distinct pitch and decay contours.
    constexpr float dur=1.05f;
    std::vector<float> s(size_t(dur*SAMPLE_RATE));
    std::mt19937 rng(933);
    float phase=0,low=0,mid=0;
    for(size_t i=0;i<s.size();++i){
        float t=float(i)/SAMPLE_RATE,u=t/dur,n=noisef(rng);
        float pitch=165-90*u;
        phase+=2*PI*pitch*(1+.055f*std::sin(2*PI*19*t))/SAMPLE_RATE;
        low+=.045f*(n-low);mid+=.19f*(n-mid);
        float voice=.34f*std::sin(phase)+.19f*std::sin(phase*2)+.10f*std::sin(phase*3)+.06f*std::sin(phase*5);
        float rough=.20f*(mid-low)+.25f*low;
        float env=envelope(t,dur,.012f,dur*.45f);
        float pulse=.75f+.25f*std::sin(2*PI*7*t);
        s[i]=(voice*pulse+rough)*env*.85f;
    }
    return bufferToSound(s);
}
// Breath-driven throat resonance for zombie hurt and death cues.
struct GrowlVoice {
    float phase=0, slow=0, breath=0, dc=0;
    float y1[3]{},y2[3]{};
    float sample(float pitch,std::mt19937& rng) {
        float noise=noisef(rng);
        slow+=.0015f*(noise-slow);
        phase+=pitch*(1.f+1.4f*slow)/SAMPLE_RATE;
        phase-=std::floor(phase);
        float pulse=std::exp(-phase*9.f)-.111f;
        breath+=.19f*(noise-breath);
        float source=.32f*pulse+.48f*(noise-breath);
        constexpr float hz[]={430.f,1050.f,1900.f};
        constexpr float bw[]={310.f,520.f,900.f};
        float out=0;
        for(int k=0;k<3;++k){
            float r=std::exp(-PI*bw[k]/SAMPLE_RATE);
            float y=(1-r)*source+2*r*std::cos(2*PI*hz[k]/SAMPLE_RATE)*y1[k]-r*r*y2[k];
            y2[k]=y1[k];y1[k]=y;
            out+=y*(k==0?.48f:k==1?.8f:.65f);
        }
        dc+=.008f*(out-dc);
        return std::tanh(1.35f*(out-dc)+.18f*source);
    }
};
// A single short pitched percussion note marks the zombie phase.
static Sound makeZombiePhasePulse(){
    constexpr float dur=.24f;
    std::vector<float> s(size_t(dur*SAMPLE_RATE),0.f);
    for(size_t i=0;i<s.size();++i){
        float t=float(i)/SAMPLE_RATE;
        float env=std::min(1.f,t/.006f)*std::exp(-t*24.f)*std::min(1.f,(dur-t)/.025f);
        float phase=2*PI*440.f*t;
        s[i]=.75f*env*(.85f*std::sin(phase)+.15f*std::sin(2*phase));
    }
    return bufferToSound(s);
}
static Sound makeZombieCry(bool dying){
    float dur=dying?1.05f:.36f;
    std::vector<float> s(size_t(dur*SAMPLE_RATE));
    std::mt19937 rng(dying?994:993);
    GrowlVoice voice;
    for(size_t i=0;i<s.size();++i){
        float t=float(i)/SAMPLE_RATE,u=t/dur;
        float pitch=dying?120-48*u:180-65*u;
        s[i]=voice.sample(pitch,rng)*envelope(t,dur,.009f,dying?.55f:.18f)*.47f;
    }
    return bufferToSound(s);
}
static Sound makeZombieHurt(){return makeZombieCry(false);}
static Sound makeZombieFall(){return makeZombieCry(true);}

static Sound makePistol() {
    std::mt19937 rng(1);
    float dur = 0.25f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float crack = noisef(rng) * std::exp(-t * 80.f);
        float body  = std::sin(2.f * PI * 80.f * t) * std::exp(-t * 25.f);
        float tail  = noisef(rng) * std::exp(-t * 12.f) * 0.15f;
        s[i] = (crack * 0.7f + body * 0.5f + tail) * 0.9f;
    }
    return bufferToSound(s);
}

static Sound makeShotgun() {
    std::mt19937 rng(2);
    float dur = 0.55f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float blast = noisef(rng) * std::exp(-t * 30.f);
        float boom  = std::sin(2.f * PI * 55.f * t) * std::exp(-t * 15.f);
        float tail  = noisef(rng) * std::exp(-t * 6.f) * 0.2f;
        s[i] = (blast * 0.8f + boom * 0.6f + tail) * 0.95f;
    }
    return bufferToSound(s);
}

static Sound makeExplosion() {
    std::mt19937 rng(3);
    float dur = 1.2f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float crack  = noisef(rng) * std::exp(-t * 60.f);
        float rumble = noisef(rng) * std::exp(-t * 4.f) * 0.5f;
        float freq   = 80.f * std::exp(-t * 3.f);
        float boom   = std::sin(2.f * PI * freq * t) * std::exp(-t * 5.f);
        s[i] = (crack * 0.6f + rumble * 0.5f + boom * 0.7f) * 0.95f;
    }
    return bufferToSound(s);
}

static Sound makeGrenadeLand() {
    std::mt19937 rng(4);
    float dur = 0.18f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float env  = std::exp(-t * 35.f);
        float clink = std::sin(2.f * PI * 1200.f * t) * 0.5f
                    + std::sin(2.f * PI * 1800.f * t) * 0.3f
                    + noisef(rng) * 0.2f;
        s[i] = clink * env * 0.7f;
    }
    return bufferToSound(s);
}

static Sound makeMinePlant() {
    std::mt19937 rng(5);
    float dur = 0.22f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float click = noisef(rng) * std::exp(-t * 120.f) * 0.8f;
        float bt = t - 0.05f;
        float beep = (bt > 0.f) ? std::sin(2.f * PI * 880.f * bt) * std::exp(-bt * 20.f) * 0.5f : 0.f;
        s[i] = click + beep;
    }
    return bufferToSound(s);
}

static Sound makeZombieBite() {
    std::mt19937 rng(6);
    float dur = 0.20f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.7f + raw * 0.3f;
        float env = std::exp(-t * 25.f);
        float crunch = lp * 0.6f + raw * 0.4f;
        float growl = std::sin(2.f * PI * 180.f * t) * std::exp(-t * 15.f) * 0.3f;
        s[i] = (crunch * env + growl) * 0.8f;
    }
    return bufferToSound(s);
}

static Sound makeZombieScratch() {
    std::mt19937 rng(7);
    float dur = 0.28f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float hp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        hp = hp * 0.85f + raw * 0.15f;
        float hi = raw - hp;
        float env = envelope(t, dur, 0.02f, 0.08f);
        float freq = 600.f + 1400.f * (t / dur);
        float scrape = std::sin(2.f * PI * freq * t) * 0.2f + hi * 0.8f;
        s[i] = scrape * env * 0.7f;
    }
    return bufferToSound(s);
}

static Sound makeLightning() {
    std::mt19937 rng(8);
    float dur = 1.5f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float crack   = noisef(rng) * std::exp(-t * 100.f);
        float thunder = noisef(rng) * std::exp(-t * 3.5f) * 0.4f;
        float rumble  = std::sin(2.f * PI * 40.f * t) * std::exp(-t * 2.5f) * 0.3f;
        s[i] = (crack + thunder + rumble) * 0.9f;
    }
    return bufferToSound(s);
}

static Sound makeFire() {
    std::mt19937 rng(9);
    float dur = 1.0f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp1 = 0.f, lp2 = 0.f;
    std::uniform_real_distribution<float> popDist(0.f, 1.f);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp1 = lp1 * 0.92f + raw * 0.08f;
        lp2 = lp2 * 0.85f + lp1 * 0.15f;
        float band = raw - lp2;
        float pop = (popDist(rng) > 0.998f) ? noisef(rng) * 0.8f : 0.f;
        float env = 0.6f + 0.4f * std::sin(2.f * PI * 1.5f * t);
        s[i] = (band * 0.5f + pop) * env * 0.7f;
    }
    return bufferToSound(s);
}

static Sound makeWind() {
    std::mt19937 rng(10);
    float dur = 1.2f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.97f + raw * 0.03f;
        float env = envelope(t, dur, 0.15f, 0.25f);
        float wobble = 1.f + 0.1f * std::sin(2.f * PI * 3.f * t);
        s[i] = lp * env * wobble * 0.9f;
    }
    return bufferToSound(s);
}

static Sound makeElectricity() {
    std::mt19937 rng(11);
    float dur = 0.6f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float hp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        hp = hp * 0.6f + raw * 0.4f;
        float hi = raw - hp;
        float hum = std::sin(2.f * PI * 120.f * t) * 0.15f;
        float stutter = 0.5f + 0.5f * std::sin(2.f * PI * 40.f * t);
        float env = envelope(t, dur, 0.01f, 0.15f);
        s[i] = (hi * 0.7f + hum) * stutter * env * 0.85f;
    }
    return bufferToSound(s);
}

static Sound makeKnife() {
    std::mt19937 rng(12);
    float dur = 0.18f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.8f + raw * 0.2f;
        float freq = 800.f - 600.f * (t / dur);
        float whoosh = std::sin(2.f * PI * freq * t) * 0.3f + (raw - lp) * 0.7f;
        float env = envelope(t, dur, 0.01f, 0.06f);
        float impact_t = t - (dur * 0.75f);
        float impact = (impact_t > 0.f)
            ? std::sin(2.f * PI * 200.f * impact_t) * std::exp(-impact_t * 60.f) * 0.5f
            : 0.f;
        s[i] = (whoosh * env + impact) * 0.8f;
    }
    return bufferToSound(s);
}

static Sound makeMolotov() {
    std::mt19937 rng(13);
    float dur = 0.5f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.93f + raw * 0.07f;
        float whoosh = lp * envelope(t, 0.25f, 0.05f, 0.1f);
        float gt = t - 0.25f;
        float glass = (gt > 0.f && gt < 0.08f) ? noisef(rng) * std::exp(-gt * 80.f) * 0.6f : 0.f;
        float ct = t - 0.30f;
        float crackle = (ct > 0.f) ? (raw - lp) * std::exp(-ct * 8.f) * 0.5f : 0.f;
        s[i] = (whoosh + glass + crackle) * 0.85f;
    }
    return bufferToSound(s);
}

static Sound makeRain() {
    std::mt19937 rng(14);
    float dur = 1.5f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.88f + raw * 0.12f;
        float env = envelope(t, dur, 0.3f, 0.4f);
        s[i] = lp * env * 0.6f;
    }
    return bufferToSound(s);
}

static Sound makeIcePick() {
    std::mt19937 rng(15);
    float dur = 0.15f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float hp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        hp = hp * 0.4f + raw * 0.6f;
        float hi = raw - hp;
        float tone = std::sin(2.f * PI * 2500.f * t) * std::exp(-t * 80.f);
        float shatter = hi * std::exp(-t * 20.f);
        s[i] = (tone * 0.4f + shatter * 0.6f) * 0.85f;
    }
    return bufferToSound(s);
}

static Sound makeWarpBolt() {
    std::mt19937 rng(19);
    float dur = 0.9f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.9f + raw * 0.1f;
        // Rising then falling pitch sweep — "warping" whoosh
        float phase = t / dur;
        float freq = 200.f + 1400.f * sinf(PI * phase);
        float tone = sinf(2.f * PI * freq * t) * 0.4f;
        // Reversed-sounding shimmer near the end (collapse)
        float shimmer = sinf(2.f * PI * freq * 2.3f * t) * (phase > 0.6f ? (phase - 0.6f) / 0.4f : 0.f) * 0.3f;
        float env = envelope(t, dur, 0.05f, 0.2f);
        s[i] = (tone + shimmer + lp * 0.15f) * env * 0.85f;
    }
    return bufferToSound(s);
}

static Sound makeLootPickup() {
    std::mt19937 rng(18);
    float dur = 0.18f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float clink = std::sin(2.f * PI * 1400.f * t) * std::exp(-t * 45.f) * 0.5f
                    + std::sin(2.f * PI * 2200.f * t) * std::exp(-t * 60.f) * 0.3f;
        float rustle = noisef(rng) * std::exp(-t * 22.f) * 0.2f;
        float chirp_t = t - 0.06f;
        float chirp = (chirp_t > 0.f)
            ? std::sin(2.f * PI * (900.f + 600.f * chirp_t / 0.12f) * chirp_t) * std::exp(-chirp_t * 35.f) * 0.35f
            : 0.f;
        s[i] = (clink + rustle + chirp) * 0.85f;
    }
    return bufferToSound(s);
}

static Sound makeZombieLoot() {
    std::mt19937 rng(17);
    float dur = 0.30f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    float lp = 0.f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float raw = noisef(rng);
        lp = lp * 0.75f + raw * 0.25f;
        float phase = t / dur;
        float freq = 120.f + 80.f * std::sin(PI * phase);
        float grunt = std::sin(2.f * PI * freq * t) * 0.5f;
        float smack = lp * std::exp(-t * 30.f) * 0.4f;
        float env = envelope(t, dur, 0.03f, 0.12f);
        s[i] = (grunt + smack) * env * 0.85f;
    }
    return bufferToSound(s);
}

// Simple heal chime (used by human loot pickup HP/Stamina potions; not in SoundSynth.h
// originally under this name, but GameState.cpp calls sfx("heal")).
static Sound makeHeal() {
    float dur = 0.35f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float freq = 660.f + 440.f * (t / dur);
        float tone = std::sin(2.f * PI * freq * t) * std::exp(-t * 3.5f);
        float shimmer = std::sin(2.f * PI * freq * 2.01f * t) * std::exp(-t * 5.f) * 0.3f;
        s[i] = (tone + shimmer) * 0.7f;
    }
    return bufferToSound(s);
}

// Low guttural grunt — man suppressing pain through clenched teeth.
// Built from three layers:
//   1. A low vocal fundamental (~100 Hz) with rapid tremolo (tense muscles)
//   2. Nasal formant (~500 Hz) that fades quickly — the "ngh" quality
//   3. Subtle breathed noise burst at the start — the sharp intake of breath
static Sound makeHumanPain() {
    std::mt19937 rng(99);
    float dur = 0.38f; int n = (int)(dur * SAMPLE_RATE);
    std::vector<float> s(n);
    for (int i = 0; i < n; ++i) {
        float t = (float)i / SAMPLE_RATE;

        // Envelope: very fast attack (0.01s), then exponential decay
        float env = envelope(t, dur, 0.01f, 0.15f);

        // 1. Low chest/throat fundamental — frequency drops slightly (jaw tightening)
        float f0 = 105.f - 25.f * (t / dur); // 105 -> 80 Hz
        float tremolo = 1.f + 0.18f * std::sin(2.f * PI * 14.f * t); // ~14 Hz tremolo
        float fundamental = std::sin(2.f * PI * f0 * t) * tremolo * 0.55f;

        // 2. Nasal "ng" formant at ~500 Hz — fades faster than fundamental
        float nasal = std::sin(2.f * PI * 500.f * t) * std::exp(-t * 22.f) * 0.30f;

        // 3. Brief breath noise at onset (sharp inhalation before clenching)
        float breath_env = std::exp(-t * 80.f); // gone by ~25ms
        float breath = noisef(rng) * breath_env * 0.20f;

        // 4. Second harmonic for vocal thickness
        float h2 = std::sin(2.f * PI * f0 * 2.f * t) * 0.15f;

        s[i] = (fundamental + nasal + breath + h2) * env * 0.85f;
    }
    return bufferToSound(s);
}

} // namespace RaylibSoundSynth


AudioManager& AudioManager::getInstance() {
    static AudioManager instance;
    return instance;
}

bool AudioManager::ensureInit() {
    if (!initialized) {
        InitAudioDevice();
        initialized = true;
    }
    return IsAudioDeviceReady();
}

bool AudioManager::loadMusicFromMemory(const std::string& name, const void* data, std::size_t size) {
    // Embedded assets outlive this adapter. Keep their immutable bytes, not
    // four simultaneously allocated decoder/stream buffers.
    if (!data || size == 0 || size > static_cast<std::size_t>(std::numeric_limits<int>::max())) return false;
    musicSources.insert_or_assign(name, MusicSource{static_cast<const unsigned char*>(data), static_cast<int>(size)});
    return true;
}

void AudioManager::playMusic(const std::string& name, bool loop) {
    if (name == currentTrack && currentlyPlaying) return;
    stopMusic();
    auto it = musicSources.find(name);
    if (it == musicSources.end() || !ensureInit()) return;
    activeMusic = LoadMusicStreamFromMemory(".ogg", it->second.bytes, it->second.size);
    if (activeMusic.stream.buffer == nullptr) return;
    activeMusic.looping = loop;
    PlayMusicStream(activeMusic);
    SetMusicVolume(activeMusic, musicVolume / 100.0f);
    currentTrack = name;
    currentlyPlaying = true;
}

void AudioManager::stopMusic() {
    if (currentlyPlaying) {
        StopMusicStream(activeMusic);
        UnloadMusicStream(activeMusic);
        activeMusic = {};
    }
    currentlyPlaying = false;
    currentTrack.clear();
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume = volume;
    if (currentlyPlaying) SetMusicVolume(activeMusic, musicVolume / 100.0f);
}

void AudioManager::updateMusic() {
    if (currentlyPlaying) UpdateMusicStream(activeMusic);
}

void AudioManager::playSound(const std::string& name) {
    if (soundVolume <= 0.0f || !ensureInit()) return;
    auto it = sounds.find(name);
    if (it == sounds.end()) {
        using namespace RaylibSoundSynth;
        using Factory = Sound (*)();
        static constexpr std::array<std::pair<std::string_view, Factory>, 28> factories{{
            {"airstrike_flyover", makeAirstrikeFlyover},
            {"footstep", makeFootstep},
            {"typing_key", makeTypingKey},
            {"typing_key_b", makeTypingKeyB},
            {"zombie_phase_pulse", makeZombiePhasePulse},
            {"zombie_hurt", makeZombieHurt},
            {"human_death", makeHumanDeath},
            {"pistol", makePistol},
            {"shotgun", makeShotgun},
            {"explosion", makeExplosion},
            {"grenade_land", makeGrenadeLand},
            {"mine_plant", makeMinePlant},
            {"zombie_bite", makeZombieBite},
            {"zombie_scratch", makeZombieScratch},
            {"lightning", makeLightning},
            {"fire", makeFire},
            {"wind", makeWind},
            {"electricity", makeElectricity},
            {"knife", makeKnife},
            {"molotov", makeMolotov},
            {"rain", makeRain},
            {"ice_pick", makeIcePick},
            {"warp_bolt", makeWarpBolt},
            {"zombie_death", makeZombieFall},
            {"zombie_loot", makeZombieLoot},
            {"loot_pickup", makeLootPickup},
            {"heal", makeHeal},
            {"human_pain", makeHumanPain},
        }};
        const auto factory = std::find_if(factories.begin(), factories.end(),
            [&name](const auto& entry) { return entry.first == name; });
        if (factory == factories.end()) return;
        Sound sound = factory->second();
        if (sound.stream.buffer == nullptr) return;
        it = sounds.emplace(name, sound).first;
    }
    SetSoundVolume(it->second, name=="zombie_phase_pulse" ? .85f : soundVolume / 100.0f);
    if ((name=="zombie_phase_pulse"||name=="zombie_hurt"||name=="zombie_death") && IsSoundPlaying(it->second)) return;
    PlaySound(it->second);
}

void AudioManager::updateZombieAmbience(bool active){
    auto it=sounds.find("zombie_phase_pulse");
    if(!active||soundVolume<=0.f){
        if(it!=sounds.end()&&IsSoundPlaying(it->second)) StopSound(it->second);
        zombieAmbienceDelay=0.f;
        return;
    }
    if(it!=sounds.end()){
        SetSoundVolume(it->second,.85f);
        if(IsSoundPlaying(it->second)) return;
    }
    zombieAmbienceDelay-=std::clamp(GetFrameTime(),0.f,.1f);
    if(zombieAmbienceDelay>0.f) return;
    playSound("zombie_phase_pulse");
    zombieAmbienceDelay=1.75f;
}

void AudioManager::setSoundVolume(float volume) { soundVolume = volume; }

void AudioManager::shutdown() {
    stopMusic();
    for (auto& kv : sounds) UnloadSound(kv.second);
    sounds.clear();
    musicSources.clear();
    if (initialized && IsAudioDeviceReady()) CloseAudioDevice();
    initialized = false;
}

AudioManager::~AudioManager() { shutdown(); }
