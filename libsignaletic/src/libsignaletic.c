#include <float.h>  // For FLT_MAX
#include <math.h>   // For powf, fmodf, sinf, roundf, fabsf
#include <stdlib.h> // For labs
#include <string.h> // For strcmp
#include <tlsf.h>   // Includes assert.h, limits.h, stddef.h
                    // stdio.h, stdlib.h, string.h (for errors etc.)
#include <libsignaletic.h>

// libsignaletic.h defines inline functions that can be inlined from any file.
// The extern inline declarations below make this the one file that provides each
// function's linkable definition, so calls that the compiler does not inline can
// still be linked.

extern inline float sig_fminf(float a, float b);

extern inline float sig_fmaxf(float a, float b);

extern inline float sig_clamp(float value, float min, float max);

extern inline float sig_detent(float value, float tolerance);

extern inline float sig_fastMod1f(float x);

extern inline float sig_flooredfmodf(float numer, float denom);

struct sig_Random* sig_Random_new(struct sig_Allocator* allocator,
    uint32_t seed, struct sig_Status* status) {
    struct sig_Random* self = sig_MALLOC(allocator, struct sig_Random);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_Random_init(self, seed);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_Random_init(struct sig_Random* self, uint32_t seed) {
    sig_Random_seed(self, seed);
}

void sig_Random_seed(struct sig_Random* self, uint32_t seed) {
    self->seed = seed;
    // Expand and diffuse the seed into four state words
    // using SplitMix32.
    // Implementation from Kaito Udagawa's CC0 splitmix32.c
    // https://github.com/umireon/my-random-stuff/blob/master/xorshift/splitmix32.c
    for (size_t i = 0; i < 4; i++) {
        seed += 0x9e3779b9;
        uint32_t z = seed;
        z = (z ^ (z >> 16)) * 0x85ebca6b;
        z = (z ^ (z >> 13)) * 0xc2b2ae35;
        self->state[i] = z ^ (z >> 16);
    }
}

uint32_t sig_Random_nextU32(struct sig_Random* self) {
    // Directly from Black & Vigna's public domain implementation:
    // https://prng.di.unimi.it/xoshiro128plus.c
    uint32_t* s = self->state;
    const uint32_t result = s[0] + s[3];
	const uint32_t t = s[1] << 9;

	s[2] ^= s[0];
	s[3] ^= s[1];
	s[1] ^= s[2];
	s[0] ^= s[3];
	s[2] ^= t;
	s[3] = (s[3] << 11) | (s[3] >> (32 - 11));

	return result;
}

float sig_Random_nextFloat(struct sig_Random* self) {
    // Only take the top 24 bits:
    // 1. because xoshiro128+ has low linear complexity in
    // the lowest four bits.
    // 2. so that every output is an exact multiple
    // of 2^-24, avoiding float rounding artifacts.
    return (sig_Random_nextU32(self) >> 8) * (1.0f / 16777216.0f);
}

float sig_Random_generate(struct sig_Random* self) {
    return (sig_Random_nextU32(self) >> 8) * (1.0f / 16777215.0f);
}

void sig_Random_destroy(struct sig_Allocator* allocator,
    struct sig_Random* self) {
    allocator->impl->free(allocator, self);
}

// The global default generator used by sig_randf.
static struct sig_Random sig_Random_GLOBAL_GENERATOR = {
    .seed = 1,
    .state = {0x5E2D1772, 0x14E498F0, 0xD20EA1FD, 0xB382F339}
};

float sig_randf(void) {
    return sig_Random_generate(&sig_Random_GLOBAL_GENERATOR);
}

void sig_randf_seed(uint32_t seed) {
    sig_Random_seed(&sig_Random_GLOBAL_GENERATOR, seed);
}

extern inline float sig_fastTanhf(float x);

extern inline float sig_linearMap(float value,
    float fromMin, float fromMax, float toMin, float toMax);

extern inline uint16_t sig_unipolarToUint12(float sample);

extern inline uint16_t sig_bipolarToUint12(float sample);

extern inline uint16_t sig_bipolarToInvUint12(float sample);

extern inline float sig_uint16ToBipolar(uint16_t sample);

extern inline float sig_uint16ToUnipolar(uint16_t sample);

extern inline float sig_invUint16ToBipolar(uint16_t sample);

float sig_midiToFreq(float midiNum) {
    return powf(2, (midiNum - 69.0f) / 12.0f) * 440.0f;
}

float sig_freqToMidi(float frequency) {
    return(12.0f * logf(frequency / 440.0f) / sig_LOG2) + 69.0f;
}

float sig_linearToFreq(float vOct, float middleFreq) {
    return middleFreq * powf(2, vOct);
}

float sig_freqToLinear(float freq, float middleFreq) {
    return (logf(freq / middleFreq) / sig_LOG2);
}

extern inline float sig_sum(float_array_ptr values,
    size_t length);

extern inline size_t sig_indexOfMin(float_array_ptr values,
    size_t length);

extern inline size_t sig_indexOfMax(float_array_ptr values,
    size_t length);

float sig_randomFill(size_t i, float_array_ptr array) {
    return sig_randf();
}

void sig_fill(float_array_ptr array, size_t length,
    sig_array_filler filler) {
    for (size_t i = 0; i < length; i++) {
        FLOAT_ARRAY(array)[i] = filler(i, array);
    }
}

void sig_fillWithValue(float_array_ptr array, size_t size,
    float value) {
    for (size_t i = 0; i < size; i++) {
        FLOAT_ARRAY(array)[i] = value;
    }
}

void sig_fillWithSilence(float_array_ptr array, size_t size) {
    sig_fillWithValue(array, size, 0.0f);
}

// TODO: Unit tests.
float sig_interpolate_linear(float idx, float_array_ptr table,
    size_t length) {
    int32_t idxIntegral = (int32_t) idx;
    float idxFractional = idx - (float) idxIntegral;
    size_t aIdx = (size_t) idxIntegral % length;
    float a = FLOAT_ARRAY(table)[aIdx];
    float b = FLOAT_ARRAY(table)[(aIdx + 1) % length];

    return a + (b - a) * idxFractional;
}

// TODO: Unit tests.
float sig_interpolate_cubic(float idx, float_array_ptr table,
    size_t length) {
    size_t idxIntegral = (size_t) idx;
    float idxFractional = idx - (float) idxIntegral;
    const size_t i0 = idxIntegral % length;
    const float xm1 = FLOAT_ARRAY(table)[i0 > 0 ? i0 - 1 : length - 1];
    const float x0 = FLOAT_ARRAY(table)[i0];
    const float x1 = FLOAT_ARRAY(table)[(i0 + 1) % length];
    const float x2 = FLOAT_ARRAY(table)[(i0 + 2) % length];
    const float c = (x1 - xm1) * 0.5f;
    const float v = x0 - x1;
    const float w = c + v;
    const float a = w + v + (x2 - x0) * 0.5f;
    const float bNeg = w + a;

    return (((a * idxFractional) - bNeg) * idxFractional + c) *
        idxFractional + x0;
}

extern inline float sig_filter_mean(float_array_ptr values,
    size_t length);

extern inline float sig_filter_meanExcludeMinMax(
    float_array_ptr values, size_t length);

extern inline float sig_filter_ema(float current, float previous,
    float a);

extern inline float sig_filter_onepole(float current, float previous,
    float a1);

extern inline float sig_filter_onepole_highPass(float current,
    float previousLow, float a1);

extern inline float sig_filter_onepole_calculateCoefficient(
    float frequency, float sampleRate);

extern inline float sig_filter_smooth_calculateCoefficient(
    float time, float sampleRate);

extern inline float sig_filter_dcBlock(float current,
    float previousInput, float previousOutput, float r);

extern inline float sig_filter_dcBlock_calculateCoefficient(
    float frequency, float sampleRate);

extern inline float sig_filter_svf_highPass(float input, float band,
    float low, float k);

extern inline float sig_filter_svf_notch(float input, float band,
    float low, float k);

extern inline float sig_filter_svf_peak(float input, float band,
    float low, float k);

extern inline float sig_filter_svf_allPass(float input, float band,
    float low, float k);

extern inline float sig_filter_allpass(float x, float previousX,
    float previousY, float a);

void sig_filter_Smooth_init(struct sig_filter_Smooth* self,
    float coeff) {
    self->coeff = coeff;
    self->previous = 0;
}

extern inline float sig_filter_Smooth_generate(
    struct sig_filter_Smooth* self, float value);

void sig_filter_DCBlock_init(struct sig_filter_DCBlock* self,
    float frequency, float sampleRate) {
    self->r = sig_filter_dcBlock_calculateCoefficient(frequency, sampleRate);
    self->previousInput = 0.0f;
    self->previousOutput = 0.0f;
}

extern inline float sig_filter_DCBlock_generate(
    struct sig_filter_DCBlock* self, float value);

void sig_filter_SVF_init(struct sig_filter_SVF* self) {
    self->k = 1.0f;
    self->a1 = 0.0f;
    self->a2 = 0.0f;
    self->a3 = 0.0f;
    self->ic1eq = 0.0f;
    self->ic2eq = 0.0f;
}

extern inline void sig_filter_SVF_calculateCoefficients(
    struct sig_filter_SVF* self, float frequency, float resonance,
    float sampleRate);

extern inline void sig_filter_SVF_generate(struct sig_filter_SVF* self,
    float value, struct sig_filter_SVF_Taps* taps);

void sig_filter_Ladder_init(struct sig_filter_Ladder* self,
    uint8_t interpolation) {
    self->interpolation = interpolation;
    self->interpolationRecip = 1.0f / interpolation;
    self->alpha = 1.0f;
    self->qAdjust = 1.0f;
    self->z0[0] = self->z0[1] = self->z0[2] = self->z0[3] = 0.0f;
    self->z1[0] = self->z1[1] = self->z1[2] = self->z1[3] = 0.0f;
    self->previousInput = 0.0f;
}

extern inline void sig_filter_Ladder_calculateCoefficients(
    struct sig_filter_Ladder* self, float frequency, float sampleRate);

extern inline float sig_filter_Ladder_calcStage(
    struct sig_filter_Ladder* self, float s, uint8_t i);

extern inline float sig_filter_Ladder_calcStageInput(
    struct sig_filter_Ladder* self, float value, float interp,
    float resonance, float passbandGain);

extern inline void sig_filter_Ladder_calcStages(
    struct sig_filter_Ladder* self, float u,
    struct sig_filter_Ladder_Taps* taps);

extern inline void sig_filter_Ladder_generate(struct sig_filter_Ladder* self,
    float value, float resonance, float passbandGain,
    struct sig_filter_Ladder_Taps* taps);

void sig_filter_halfbandFIR_interpolate(const float* SIG_RESTRICT taps,
    size_t numTaps, float_array_ptr SIG_RESTRICT line, size_t length,
    float_array_ptr SIG_RESTRICT out) {
    const float* SIG_RESTRICT x = FLOAT_ARRAY(line);
    float* SIG_RESTRICT y = FLOAT_ARRAY(out);

    for (size_t n = 0; n < length; n++) {
        // x[centre] is the input sample at n - M + 1.
        const size_t centre = n + numTaps;
        float sum = 0.0f;

        for (size_t k = 0; k < numTaps; k++) {
            sum += taps[k] * (x[centre - 1 - k] + x[centre + k]);
        }

        y[2 * n] = sum;
        y[2 * n + 1] = x[centre];
    }
}

void sig_filter_halfbandFIR_decimate(const float* SIG_RESTRICT taps,
    size_t numTaps, float_array_ptr SIG_RESTRICT evenLine,
    float_array_ptr SIG_RESTRICT oddLine, size_t length,
    float_array_ptr SIG_RESTRICT out) {
    const float* SIG_RESTRICT e = FLOAT_ARRAY(evenLine);
    const float* SIG_RESTRICT o = FLOAT_ARRAY(oddLine);
    float* SIG_RESTRICT w = FLOAT_ARRAY(out);

    for (size_t n = 0; n < length; n++) {
        // e[centre] is the even input sample at n - M + 1.
        // o[n] is the odd input sample at n - M.
        const size_t centre = n + numTaps;
        float sum = o[n];

        for (size_t k = 0; k < numTaps; k++) {
            sum += taps[k] * (e[centre - 1 - k] + e[centre + k]);
        }

        w[n] = 0.5f * sum;
    }
}

// Filters one sample with every second allpass section in a table, starting
// with the first. The state contains each section's previous input, followed
// by the last section's previous output.
static inline float sig_filter_halfbandIIR_branch(
    const float* SIG_RESTRICT coefficients, size_t numSections,
    float* SIG_RESTRICT state, float x) {
    for (size_t i = 0; i < numSections; i++) {
        float y = sig_filter_allpass(x, state[i], state[i + 1],
            coefficients[2 * i]);
        state[i] = x;
        x = y;
    }

    state[numSections] = x;

    return x;
}

void sig_filter_halfbandIIR_interpolate(
    const float* SIG_RESTRICT coefficients, size_t numCoefficients,
    float_array_ptr SIG_RESTRICT state, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out) {
    const size_t numEvenSections = (numCoefficients + 1) / 2;
    const size_t numOddSections = numCoefficients / 2;
    float* SIG_RESTRICT evenState = FLOAT_ARRAY(state);
    float* SIG_RESTRICT oddState = FLOAT_ARRAY(state) + numEvenSections + 1;
    const float* SIG_RESTRICT x = FLOAT_ARRAY(in);
    float* SIG_RESTRICT y = FLOAT_ARRAY(out);

    for (size_t n = 0; n < length; n++) {
        y[2 * n] = sig_filter_halfbandIIR_branch(coefficients,
            numEvenSections, evenState, x[n]);
        y[2 * n + 1] = sig_filter_halfbandIIR_branch(coefficients + 1,
            numOddSections, oddState, x[n]);
    }
}

void sig_filter_halfbandIIR_decimate(
    const float* SIG_RESTRICT coefficients, size_t numCoefficients,
    float_array_ptr SIG_RESTRICT state, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out) {
    const size_t numEvenSections = (numCoefficients + 1) / 2;
    const size_t numOddSections = numCoefficients / 2;
    float* SIG_RESTRICT evenState = FLOAT_ARRAY(state);
    float* SIG_RESTRICT oddState = FLOAT_ARRAY(state) + numEvenSections + 1;
    float* SIG_RESTRICT delayedOdd = FLOAT_ARRAY(state) + numCoefficients + 2;
    const float* SIG_RESTRICT x = FLOAT_ARRAY(in);
    float* SIG_RESTRICT w = FLOAT_ARRAY(out);
    float previousOdd = *delayedOdd;

    for (size_t n = 0; n < length; n++) {
        float even = sig_filter_halfbandIIR_branch(coefficients,
            numEvenSections, evenState, x[2 * n]);
        w[n] = 0.5f * (even + previousOdd);
        previousOdd = sig_filter_halfbandIIR_branch(coefficients + 1,
            numOddSections, oddState, x[2 * n + 1]);
    }

    *delayedOdd = previousOdd;
}

// Generated tables for the oversampling filter stages.
#include "oversampling-tables.inc"

#define sig_HALFBAND_STAGE(table) {table, sizeof(table) / sizeof(float)}

const struct sig_filter_OversamplingDesign sig_oversampling_fir60 = {
    .type = SIG_FILTER_HALFBAND_FIR,
    .stages = {
        sig_HALFBAND_STAGE(sig_oversampling_fir60_stage0),
        sig_HALFBAND_STAGE(sig_oversampling_fir60_stage1),
        sig_HALFBAND_STAGE(sig_oversampling_fir60_stage2),
        sig_HALFBAND_STAGE(sig_oversampling_fir60_stage3)
    }
};

const struct sig_filter_OversamplingDesign sig_oversampling_fir90 = {
    .type = SIG_FILTER_HALFBAND_FIR,
    .stages = {
        sig_HALFBAND_STAGE(sig_oversampling_fir90_stage0),
        sig_HALFBAND_STAGE(sig_oversampling_fir90_stage1),
        sig_HALFBAND_STAGE(sig_oversampling_fir90_stage2),
        sig_HALFBAND_STAGE(sig_oversampling_fir90_stage3)
    }
};

const struct sig_filter_OversamplingDesign sig_oversampling_iir60 = {
    .type = SIG_FILTER_HALFBAND_IIR,
    .stages = {
        sig_HALFBAND_STAGE(sig_oversampling_iir60_stage0),
        sig_HALFBAND_STAGE(sig_oversampling_iir60_stage1),
        sig_HALFBAND_STAGE(sig_oversampling_iir60_stage2),
        sig_HALFBAND_STAGE(sig_oversampling_iir60_stage3)
    }
};

const struct sig_filter_OversamplingDesign sig_oversampling_iir90 = {
    .type = SIG_FILTER_HALFBAND_IIR,
    .stages = {
        sig_HALFBAND_STAGE(sig_oversampling_iir90_stage0),
        sig_HALFBAND_STAGE(sig_oversampling_iir90_stage1),
        sig_HALFBAND_STAGE(sig_oversampling_iir90_stage2),
        sig_HALFBAND_STAGE(sig_oversampling_iir90_stage3)
    }
};

// TODO: Unit tests.
float sig_waveform_sine(float phase) {
    return sinf(phase);
}

// TODO: Unit tests.
float sig_waveform_square(float phase) {
    return phase <= sig_PI ? 1.0f : -1.0f;
}

// TODO: Unit tests.
float sig_waveform_saw(float phase) {
    return (2.0f * (phase * (1.0f / sig_TWOPI))) - 1.0f;
}

// TODO: Unit tests.
float sig_waveform_reverseSaw(float phase) {
    return 1.0f - 2.0f * (phase * (1.0f / sig_TWOPI));
}

// TODO: Unit tests.
float sig_waveform_triangle(float phase) {
    float val = sig_waveform_saw(phase);
    if (val < 0.0) {
        val = -val;
    }

    return 2.0f * (val - 0.5f);
}

float sig_waveform_sinePhaseTriangle(float phase) {
    float value = phase * (2.0f / sig_PI);

    if (value < 1.0f) {
        return value;
    }

    if (value < 3.0f) {
        return 2.0f - value;
    }

    return value - 4.0f;
}

float sig_waveform_sinePhaseSaw(float phase) {
    float value = phase * (1.0f / sig_PI);

    return value < 1.0f ? value : value - 2.0f;
}

float sig_waveform_sineHarmonicGain(size_t harmonic) {
    return harmonic == 1 ? 1.0f : 0.0f;
}

float sig_waveform_triangleHarmonicGain(size_t harmonic) {
    float k = (float) harmonic;

    return harmonic % 2 == 1 ? 8.0f / (sig_PI * sig_PI * k * k) : 0.0f;
}

float sig_waveform_sawHarmonicGain(size_t harmonic) {
    return -2.0f / (sig_PI * (float) harmonic);
}

float sig_waveform_squareHarmonicGain(size_t harmonic) {
    return harmonic % 2 == 1 ? 4.0f / (sig_PI * (float) harmonic) : 0.0f;
}

float sig_waveform_reverseSawHarmonicGain(size_t harmonic) {
    return -sig_waveform_sawHarmonicGain(harmonic);
}

// Delaying a triangle by a quarter cycle turns its cosine harmonics into
// sines, negating harmonics 3, 7, 11, ...
float sig_waveform_sinePhaseTriangleHarmonicGain(size_t harmonic) {
    float gain = sig_waveform_triangleHarmonicGain(harmonic);

    return harmonic % 4 == 3 ? -gain : gain;
}

// Delaying a saw by half a cycle negates its odd harmonics.
float sig_waveform_sinePhaseSawHarmonicGain(size_t harmonic) {
    float gain = sig_waveform_sawHarmonicGain(harmonic);

    return harmonic % 2 == 1 ? -gain : gain;
}

// Triangle harmonics are cosines, which start a quarter cycle into a sine.
const struct sig_WaveformShape
    sig_STANDARD_WAVEFORMS[sig_StandardWaveform_COUNT] = {
    {
        .generate = sig_waveform_sine,
        .harmonic = sig_waveform_sineHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_triangle,
        .harmonic = sig_waveform_triangleHarmonicGain,
        .harmonicPhase = 0.25f
    },
    {
        .generate = sig_waveform_saw,
        .harmonic = sig_waveform_sawHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_square,
        .harmonic = sig_waveform_squareHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_reverseSaw,
        .harmonic = sig_waveform_reverseSawHarmonicGain,
        .harmonicPhase = 0.0f
    }
};

const struct sig_WaveformShape
    sig_SINE_PHASE_WAVEFORMS[sig_StandardWaveform_COUNT] = {
    {
        .generate = sig_waveform_sine,
        .harmonic = sig_waveform_sineHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_sinePhaseTriangle,
        .harmonic = sig_waveform_sinePhaseTriangleHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_sinePhaseSaw,
        .harmonic = sig_waveform_sinePhaseSawHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_square,
        .harmonic = sig_waveform_squareHarmonicGain,
        .harmonicPhase = 0.0f
    },
    {
        .generate = sig_waveform_reverseSaw,
        .harmonic = sig_waveform_reverseSawHarmonicGain,
        .harmonicPhase = 0.0f
    }
};

float sig_waveform_harmonicGain(enum sig_StandardWaveform waveform,
    size_t harmonic) {
    return sig_STANDARD_WAVEFORMS[waveform].harmonic(harmonic);
}

float sig_waveform_harmonicPhase(enum sig_StandardWaveform waveform) {
    return sig_STANDARD_WAVEFORMS[waveform].harmonicPhase;
}

float sig_waveform_harmonicTaper(enum sig_HarmonicTaper taper,
    size_t harmonic, size_t numHarmonics) {
    if (taper != sig_HarmonicTaper_LANCZOS) {
        return 1.0f;
    }

    // The Lanczos sigma factor. Dividing by the fundamental's factor leaves the
    // fundamental unscaled.
    float step = sig_PI / (float) (numHarmonics + 1);
    float x = step * (float) harmonic;

    return (sinf(x) / x) / (sinf(step) / step);
}


void sig_osc_Oscillator_init(struct sig_osc_Oscillator* self) {
    self->phaseAccumulator = 0;
    self->eoc = 0.0f;
}

extern inline float sig_osc_Oscillator_wrapPhase(float phase);

extern inline float sig_osc_Oscillator_normalizedPhase(
    uint32_t phaseAccumulator);

extern inline uint32_t sig_osc_Oscillator_phaseIncrement(float cycles);

extern inline float sig_osc_Oscillator_accumulatePhase(
    uint32_t* phaseAccumulator, float frequency, float sampleRate);

void sig_osc_Wavetable_init(struct sig_osc_Wavetable* self,
    struct sig_Buffer* wavetable) {
    self->phaseAccumulator = 0;
    self->eoc = 0.0f;
    self->wavetable = wavetable;
}

extern inline float sig_osc_Wavetable_generate(
    struct sig_osc_Wavetable* self, float frequency,
    float phaseOffset, float sampleRate, float* eocOut);


void sig_osc_WavetableBank_init(struct sig_osc_WavetableBank* self,
    struct sig_WavetableBank* wavetables) {
    self->phaseAccumulator = 0;
    self->eoc = 0.0f;
    self->wavetables = wavetables;
}

float sig_osc_WavetableBank_tableIndex(size_t table, size_t numTables) {
    return (float) table / (float) numTables;
}

extern inline float sig_osc_WavetableBank_generate(
    struct sig_osc_WavetableBank* self,
    float frequency, float phaseOffset, float tableIndex,
    float sampleRate, float* eocOut);

void sig_osc_AdditiveWavetableBank_init(
    struct sig_osc_AdditiveWavetableBank* self,
    struct sig_AdditiveWavetableBank* wavetables) {
    self->phaseAccumulator = 0;
    self->eoc = 0.0f;
    self->wavetables = wavetables;
    self->previousFrequency = 0.0f;
    self->level = 0.0f;
}

extern inline float sig_osc_AdditiveWavetableBank_readAtPhase(
    struct sig_osc_AdditiveWavetableBank* self, float frequency, float phase,
    float tableIndex);

extern inline float sig_osc_AdditiveWavetableBank_generate(
    struct sig_osc_AdditiveWavetableBank* self, float frequency,
    float phaseOffset, float tableIndex, float sampleRate, float* eocOut);

void sig_osc_RatioPhasor_init(struct sig_osc_RatioPhasor* self) {
    self->phase = 0;
    self->previousReference = 0.0f;
    self->cycle = 0;
    self->period = 1;
    self->cycleInPeriod = 0;
    self->correction = 1.0f;
    self->maxIncrement = 0.5f;
    self->previousNumerator = 1.0f;
    self->previousDenominator = 1.0f;
    self->previousOctaves = 0.0f;
    self->ratio = 1.0f;
    self->locksToReference = true;
}

void sig_osc_RatioPhasor_calculateCoefficient(
    struct sig_osc_RatioPhasor* self, float glide, float sampleRate) {
    self->correction = glide > 0.0f ?
        1.0f - sig_filter_smooth_calculateCoefficient(glide, sampleRate) :
        1.0f;
}

void sig_osc_RatioPhasor_setMaxFrequency(struct sig_osc_RatioPhasor* self,
    float maxFrequency, float sampleRate) {
    self->maxIncrement = sig_clamp(maxFrequency / sampleRate, 0.0f, 0.5f);
}

void sig_osc_RatioPhasor_calculateRatio(struct sig_osc_RatioPhasor* self,
    float numerator, float denominator, float octaves) {
    self->previousNumerator = numerator;
    self->previousDenominator = denominator;
    self->previousOctaves = octaves;

    if (denominator <= 0.0f) {
        denominator = 1.0f;
    }

    // Only multiply when shifting by whole octaves.
    // Dividing can turn a whole umber into a fraction, which would prevent
    // the phasor from locking.
    if (octaves == roundf(octaves)) {
        if (octaves > 0.0f) {
            numerator = ldexpf(numerator, (int) octaves);
        } else if (octaves < 0.0f) {
            denominator = ldexpf(denominator, (int) -octaves);
        }
    } else {
        numerator *= exp2f(octaves);
    }

    // The period only matters when the denominator is a whole number, but it
    // can't be 0. 4294967040 is the largest float that fits in a uint32_t.
    const uint32_t period = denominator >= 1.0f &&
        denominator <= 4294967040.0f ? (uint32_t) denominator : 1;
    if (period != self->period) {
        // The cycle count is negative if the reference has run backward.
        int64_t remainder = (int64_t) (int32_t) self->cycle %
            (int64_t) period;
        self->cycleInPeriod = (uint32_t) (remainder < 0 ?
            remainder + (int64_t) period : remainder);
        self->period = period;
    }

    self->ratio = numerator / denominator;
    self->locksToReference = numerator == roundf(numerator) &&
        denominator == roundf(denominator);
}

extern inline float sig_osc_RatioPhasor_followReference(
    struct sig_osc_RatioPhasor* self, float reference);

extern inline void sig_osc_RatioPhasor_correctPhase(
    struct sig_osc_RatioPhasor* self, float reference);

extern inline float sig_osc_RatioPhasor_generate(
    struct sig_osc_RatioPhasor* self, float reference, float numerator,
    float denominator, float octaves);

void sig_osc_ClockPhasor_init(struct sig_osc_ClockPhasor* self) {
    self->phase = 0;
    self->increment = 0.0f;
    self->correction = 0.0f;
    self->correctionRemaining = 0;
    self->samplesSinceLastPulse = 0;
    self->hasPulsed = false;
    self->previousPulse = 0.0f;
}

extern inline float sig_osc_ClockPhasor_generate(
    struct sig_osc_ClockPhasor* self, float pulse, float threshold);

void sig_osc_PeakFrequency_init(struct sig_osc_PeakFrequency* self) {
    self->previousPhase = 0.0f;
    self->hasPreviousPhase = false;
    self->peak = 0.0f;
    self->release = 0.0f;
}

void sig_osc_PeakFrequency_calculateCoefficient(
    struct sig_osc_PeakFrequency* self, float release, float sampleRate) {
    self->release = release > 0.0f ?
        sig_filter_smooth_calculateCoefficient(release, sampleRate) : 0.0f;
}

extern inline float sig_osc_PeakFrequency_generate(
    struct sig_osc_PeakFrequency* self, float phase, float sampleRate);


void sig_osc_FastLFSine_init(struct sig_osc_FastLFSine* self,
    float sampleRate) {
    self->sampleRate = sampleRate;
    self->sinZ = 0.0f;
    self->cosZ = 1.0f;
    sig_osc_FastLFSine_setFrequency(self, 1.0f);
}

extern inline void sig_osc_FastLFSine_setFrequency(
    struct sig_osc_FastLFSine* self, float frequency);

extern inline void sig_osc_FastLFSine_setFrequencyFast(
    struct sig_osc_FastLFSine* self, float frequency);

extern inline void sig_osc_FastLFSine_generate(struct sig_osc_FastLFSine* self);


void sig_TLSFAllocator_init(struct sig_Allocator* allocator) {
    tlsf_t tlsf = tlsf_create_with_pool(allocator->heap->memory,
        allocator->heap->length);

    if (tlsf == NULL) {
        allocator->heap->length = 0;
    }
}

void* sig_TLSFAllocator_malloc(struct sig_Allocator* allocator,
    size_t size) {
    if (allocator->heap->length == 0) {
        return NULL;
    }

    return tlsf_malloc(allocator->heap->memory, size);
}

void sig_TLSFAllocator_free(struct sig_Allocator* allocator,
    void* obj) {
    tlsf_free(allocator->heap->memory, obj);
}

struct sig_AllocatorImpl sig_TLSFAllocatorImpl = {
    .init = sig_TLSFAllocator_init,
    .malloc = sig_TLSFAllocator_malloc,
    .free = sig_TLSFAllocator_free
};


struct sig_Status* sig_Status_new(struct sig_Allocator* allocator) {
    struct sig_Status* self = sig_MALLOC(allocator, struct sig_Status);
    if (self != NULL) {
        sig_Status_init(self);
    }

    return self;
}

void sig_Status_init(struct sig_Status* status) {
    sig_Status_reset(status);
}

void sig_Status_reset(struct sig_Status* status) {
    status->result = SIG_RESULT_NONE;
}

extern inline void sig_Status_reportResult(
    struct sig_Status* status, enum sig_Result result);


// TODO: Unit tests.
struct sig_List* sig_List_new(struct sig_Allocator* allocator,
    size_t capacity, struct sig_Status* status) {
    struct sig_List* self = sig_MALLOC(allocator, struct sig_List);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    void** items = (void**) allocator->impl->malloc(allocator,
        sizeof(void*) * capacity);
    sig_List_init(self, items, capacity);
    if (items == NULL && capacity > 0) {
        sig_List_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

// TODO: Unit tests.
void sig_List_init(struct sig_List* self, void** items,
    size_t capacity) {
    self->items = items;
    self->length = 0;
    self->capacity = capacity;
}

void sig_List_insert(struct sig_List* self,
    size_t index, void* item, struct sig_Status* status) {
    // We don't support sparse lists
    // or any kind of index wrapping.
    if (index > self->length) {
        sig_Status_reportResult(status, SIG_ERROR_INDEX_OUT_OF_BOUNDS);
        return;
    }

    if (index == self->length) {
        sig_List_append(self, item, status);
        return;
    }

    if (self->length >= self->capacity) {
        sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
        return;
    }

    for (size_t i = self->length; i > index; i--) {
        self->items[i] = self->items[i - 1];
    }

    self->items[index] = item;
    self->length++;

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

// TODO: Unit tests.
void sig_List_append(struct sig_List* self, void* item,
    struct sig_Status* status) {
    size_t index = self->length;

    if (index >= self->capacity) {
        sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
        return;
    }

    self->items[index] = item;
    self->length++;

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
    return;
}

// TODO: Unit tests.
void* sig_List_pop(struct sig_List* self,
    struct sig_Status* status) {
    if (self->length < 1) {
        sig_Status_reportResult(status, SIG_ERROR_INDEX_OUT_OF_BOUNDS);
        return NULL;
    }

    size_t index = self->length - 1;
    void* item = self->items[index];

    self->items[index] = NULL;
    self->length--;

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
    return item;
}

void* sig_List_remove(struct sig_List* self, size_t index,
    struct sig_Status* status) {
    if (index >= self->length) {
        sig_Status_reportResult(status, SIG_ERROR_INDEX_OUT_OF_BOUNDS);
        return NULL;
    }

    if (index == self->length - 1) {
        return sig_List_pop(self, status);
    }

    void* removedItem = self->items[index];

    for (size_t i = index + 1; i < self->length; i++) {
        void* item = self->items[i];
        self->items[i - 1] = item;
    }

    self->items[self->length - 1] = NULL;
    self->length--;

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
    return removedItem;
}

// TODO: Unit tests.
void sig_List_destroy(struct sig_Allocator* allocator,
    struct sig_List* self) {
    allocator->impl->free(allocator, self->items);
    allocator->impl->free(allocator, self);
}


struct sig_AudioSettings* sig_AudioSettings_new(
    struct sig_Allocator* allocator, struct sig_Status* status) {
    struct sig_AudioSettings* self = sig_MALLOC(allocator,
        struct sig_AudioSettings);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    *self = sig_DEFAULT_AUDIOSETTINGS;
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_AudioSettings_destroy(struct sig_Allocator* allocator,
    struct sig_AudioSettings* self) {
    allocator->impl->free(allocator, self);
}


struct sig_SignalContext* sig_SignalContext_new(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, struct sig_Status* status) {
    struct sig_SignalContext* self = sig_MALLOC(allocator,
        struct sig_SignalContext);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->allocator = allocator;
    self->chooseAllocator = NULL;
    self->hostData = NULL;
    self->audioSettings = audioSettings;
    self->emptyBuffer = sig_Buffer_new(allocator, 0, status);
    self->oneSampleDelayLine = sig_DelayLine_new(allocator, 1, status);
    self->silence = sig_dsp_ConstantValue_new(allocator, self, 0.0f, status);
    self->unity = sig_dsp_ConstantValue_new(allocator, self, 1.0f, status);
    self->oscillatorFrequency = sig_dsp_ConstantValue_new(allocator, self,
        sig_DEFAULT_OSCILLATOR_FREQUENCY, status);
    self->filterFrequency = sig_dsp_ConstantValue_new(allocator, self,
        sig_DEFAULT_FILTER_FREQUENCY, status);

    if (self->emptyBuffer == NULL || self->oneSampleDelayLine == NULL ||
        self->silence == NULL || self->unity == NULL ||
        self->oscillatorFrequency == NULL || self->filterFrequency == NULL) {
        sig_SignalContext_destroy(allocator, self);
        return NULL;
    }

    return self;
}

void sig_SignalContext_destroy(struct sig_Allocator* allocator,
    struct sig_SignalContext* self) {
    sig_Buffer_destroy(allocator, self->emptyBuffer);
    sig_DelayLine_destroy(allocator, self->oneSampleDelayLine);
    sig_dsp_ConstantValue_destroy(allocator, self->silence);
    sig_dsp_ConstantValue_destroy(allocator, self->unity);
    sig_dsp_ConstantValue_destroy(allocator, self->oscillatorFrequency);
    sig_dsp_ConstantValue_destroy(allocator, self->filterFrequency);
    allocator->impl->free(allocator, self);
}


// TODO: Unit tests.
size_t sig_secondsToSamples(struct sig_AudioSettings* audioSettings,
    float duration) {
    float numSamplesF = audioSettings->sampleRate * duration;
    long rounded = lroundf(numSamplesF);
    return (size_t) labs(rounded);
}


float_array_ptr sig_samples_new(struct sig_Allocator* allocator,
    size_t length, struct sig_Status* status) {
    float_array_ptr self = (float_array_ptr) allocator->impl->malloc(allocator,
        sizeof(float) * length);
    sig_Status_reportResult(status, self == NULL && length > 0 ?
        SIG_ERROR_OUT_OF_MEMORY : SIG_RESULT_SUCCESS);

    return self;
}

// TODO: Does an AudioBlock type need to be introduced?
float_array_ptr sig_AudioBlock_new(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, struct sig_Status* status) {
    return sig_samples_new(allocator, audioSettings->blockSize, status);
}

float_array_ptr sig_AudioBlock_newWithValue(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings,
    float value, struct sig_Status* status) {
    float_array_ptr block = sig_AudioBlock_new(allocator, audioSettings,
        status);
    if (block != NULL) {
        sig_fillWithValue(block, audioSettings->blockSize, value);
    }

    return block;
}

float_array_ptr sig_AudioBlock_newSilent(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, struct sig_Status* status) {
    return sig_AudioBlock_newWithValue(allocator, audioSettings, 0.0f, status);
}

void sig_AudioBlock_destroy(struct sig_Allocator* allocator,
    float_array_ptr self) {
    allocator->impl->free(allocator, self);
}

struct sig_Buffer* sig_Buffer_new(struct sig_Allocator* allocator,
    size_t length, struct sig_Status* status) {
    struct sig_Buffer* self = sig_MALLOC(allocator, struct sig_Buffer);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->length = length;
    self->samples = sig_samples_new(allocator, length, status);
    if (self->samples == NULL && length > 0) {
        sig_Buffer_destroy(allocator, self);
        return NULL;
    }

    return self;
}

void sig_Buffer_fill(struct sig_Buffer* self,
    sig_array_filler filler) {
    sig_fill(self->samples, self->length, filler);
}

void sig_Buffer_fillWithValue(struct sig_Buffer* self,
    float value) {
    sig_fillWithValue(self->samples, self->length, value);
}


void sig_Buffer_fillWithSilence(struct sig_Buffer* self) {
    sig_fillWithSilence(self->samples, self->length);
}

// TODO: Unit tests.
void sig_Buffer_fillWithWaveform(struct sig_Buffer* self,
    sig_waveform_generator generate, float sampleRate,
    float phase, float freq) {
    float phaseInc = freq * sig_TWOPI / sampleRate;
    for (size_t i = 0; i < self->length; i++) {
        FLOAT_ARRAY(self->samples)[i] = generate(phase);
        phase += phaseInc;
        if (phase >= sig_TWOPI) {
            phase -= sig_TWOPI;
        } else if (phase < 0.0f) {
            phase += sig_TWOPI;
        }
    }
}

float sig_Buffer_read(struct sig_Buffer* self, float idx) {
    return FLOAT_ARRAY(self->samples)[(size_t) idx % self->length];
}

float sig_Buffer_readLinear(struct sig_Buffer* self, float idx) {
    return sig_interpolate_linear(idx, self->samples, self->length);
}

extern inline float sig_Buffer_readLinearAtPhase(
    struct sig_Buffer* self,
    float phase);

float sig_Buffer_readCubic(struct sig_Buffer* self, float idx) {
    return sig_interpolate_cubic(idx, self->samples, self->length);
}

// Checks that the length is a power of two.
static bool sig_FFT_isValidLength(size_t length) {
    return length > 0 && (length & (length - 1)) == 0;
}

void sig_FFT_init(struct sig_FFT* self, size_t length,
    float_array_ptr cosines, float_array_ptr sines,
    struct sig_Status* status) {
    self->cosines = cosines;
    self->sines = sines;

    if (!sig_FFT_isValidLength(length)) {
        self->length = 0;
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return;
    }

    self->length = length;
    for (size_t m = 0; m < length / 2; m++) {
        double angle = 2.0 * 3.14159265358979323846 * (double) m /
            (double) length;
        FLOAT_ARRAY(cosines)[m] = (float) cos(angle);
        FLOAT_ARRAY(sines)[m] = (float) sin(angle);
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

struct sig_FFT* sig_FFT_new(struct sig_Allocator* allocator, size_t length,
    struct sig_Status* status) {
    if (!sig_FFT_isValidLength(length)) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_FFT* self = sig_MALLOC(allocator, struct sig_FFT);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->cosines = sig_samples_new(allocator, length / 2, NULL);
    self->sines = sig_samples_new(allocator, length / 2, NULL);
    if (length > 1 && (self->cosines == NULL || self->sines == NULL)) {
        sig_FFT_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_FFT_init(self, length, self->cosines, self->sines, status);

    return self;
}

// Reorders the samples by reversing the bits of each index.
// This order is required by the transform.
static void sig_FFT_bitReverse(size_t length, float* SIG_RESTRICT real,
    float* SIG_RESTRICT imaginary) {
    size_t j = 0;
    for (size_t i = 0; i < length - 1; i++) {
        if (i < j) {
            float swapReal = real[i];
            real[i] = real[j];
            real[j] = swapReal;
            float swapImaginary = imaginary[i];
            imaginary[i] = imaginary[j];
            imaginary[j] = swapImaginary;
        }

        size_t bit = length >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j |= bit;
    }
}

// A direction of -1.0 is the forward transform, and 1.0 is the inverse.
static void sig_FFT_transform(struct sig_FFT* self,
    float_array_ptr SIG_RESTRICT realIn,
    float_array_ptr SIG_RESTRICT imaginaryIn, float direction) {
    const size_t length = self->length;
    if (length < 2) {
        return;
    }

    const float* SIG_RESTRICT cosines = FLOAT_ARRAY(self->cosines);
    const float* SIG_RESTRICT sines = FLOAT_ARRAY(self->sines);
    float* SIG_RESTRICT real = FLOAT_ARRAY(realIn);
    float* SIG_RESTRICT imaginary = FLOAT_ARRAY(imaginaryIn);

    sig_FFT_bitReverse(length, real, imaginary);

    for (size_t size = 2; size <= length; size <<= 1) {
        const size_t half = size >> 1;
        const size_t twiddleStep = length / size;

        // Working through one group at a time accesses memory in order.
        for (size_t start = 0; start < length; start += size) {
            float* SIG_RESTRICT lowerReal = real + start;
            float* SIG_RESTRICT lowerImaginary = imaginary + start;
            float* SIG_RESTRICT upperReal = real + start + half;
            float* SIG_RESTRICT upperImaginary = imaginary + start + half;

            for (size_t j = 0; j < half; j++) {
                const float twiddleReal = cosines[j * twiddleStep];
                const float twiddleImaginary = direction *
                    sines[j * twiddleStep];
                const float upperR = upperReal[j];
                const float upperI = upperImaginary[j];
                const float lowerR = lowerReal[j];
                const float lowerI = lowerImaginary[j];
                const float productReal = twiddleReal * upperR -
                    twiddleImaginary * upperI;
                const float productImaginary = twiddleReal * upperI +
                    twiddleImaginary * upperR;
                upperReal[j] = lowerR - productReal;
                upperImaginary[j] = lowerI - productImaginary;
                lowerReal[j] = lowerR + productReal;
                lowerImaginary[j] = lowerI + productImaginary;
            }
        }
    }
}

void sig_FFT_forward(struct sig_FFT* self, float_array_ptr SIG_RESTRICT real,
    float_array_ptr SIG_RESTRICT imaginary) {
    sig_FFT_transform(self, real, imaginary, -1.0f);
}

void sig_FFT_inverse(struct sig_FFT* self, float_array_ptr SIG_RESTRICT real,
    float_array_ptr SIG_RESTRICT imaginary) {
    sig_FFT_transform(self, real, imaginary, 1.0f);
}

void sig_FFT_destroy(struct sig_Allocator* allocator, struct sig_FFT* self) {
    if (self == NULL) {
        return;
    }

    allocator->impl->free(allocator, self->cosines);
    allocator->impl->free(allocator, self->sines);
    allocator->impl->free(allocator, self);
}

void sig_Buffer_addHarmonic(struct sig_Buffer* self,
    struct sig_Buffer* sineTable, size_t harmonic, float gain, float phase) {
    const size_t length = self->length;
    float* SIG_RESTRICT samples = FLOAT_ARRAY(self->samples);
    const float* SIG_RESTRICT sine = FLOAT_ARRAY(sineTable->samples);
    size_t sineIdx = ((size_t) (phase * (float) length)) % length;

    for (size_t i = 0; i < length; i++) {
        samples[i] += gain * sine[sineIdx];
        sineIdx += harmonic;
        if (sineIdx >= length) {
            sineIdx -= length;
        }
    }
}

void sig_Buffer_fillWithHarmonics(struct sig_Buffer* self,
    struct sig_FFT* fft, float_array_ptr SIG_RESTRICT imaginary,
    const struct sig_WaveformShape* shape, size_t numHarmonics,
    enum sig_HarmonicTaper taper) {
    const size_t length = self->length;
    float* SIG_RESTRICT real = FLOAT_ARRAY(self->samples);
    float* SIG_RESTRICT imag = FLOAT_ARRAY(imaginary);

    // Leave out any harmonics that would alias.
    const size_t maxHarmonics = length < 2 ? 0 : length / 2 - 1;
    if (numHarmonics > maxHarmonics) {
        numHarmonics = maxHarmonics;
    }

    // A sine starting at phase p (in cycles) is the real part of the inverse
    // transform of a bin containing sin(2pi * p) - i * cos(2pi * p).
    const double angle = 2.0 * 3.14159265358979323846 *
        (double) shape->harmonicPhase;
    const float binReal = (float) sin(angle);
    const float binImaginary = (float) -cos(angle);

    sig_fillWithSilence(self->samples, length);
    sig_fillWithSilence(imaginary, length);
    for (size_t harmonic = 1; harmonic <= numHarmonics; harmonic++) {
        float gain = shape->harmonic(harmonic) *
            sig_waveform_harmonicTaper(taper, harmonic, numHarmonics);
        real[harmonic] = gain * binReal;
        imag[harmonic] = gain * binImaginary;
    }

    sig_FFT_inverse(fft, self->samples, imaginary);
}

void sig_Buffer_destroy(struct sig_Allocator* allocator,
    struct sig_Buffer* self) {
    if (self == NULL) {
        return;
    }

    allocator->impl->free(allocator, self->samples);
    allocator->impl->free(allocator, self);
};


struct sig_Buffer* sig_BufferView_new(
    struct sig_Allocator* allocator,
    struct sig_Buffer* buffer, size_t startIdx, size_t length,
    struct sig_Status* status) {
    if (startIdx > buffer->length || length > buffer->length - startIdx) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_Buffer* self = sig_MALLOC(allocator, struct sig_Buffer);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->samples = FLOAT_ARRAY(buffer->samples) + startIdx;
    self->length = length;
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_BufferView_destroy(struct sig_Allocator* allocator,
    struct sig_Buffer* self) {
    // Don't destroy the samples array;
    // it is shared with other Buffers.
    allocator->impl->free(allocator, self);
}


void sig_WavetableBank_init(struct sig_WavetableBank* self,
    struct sig_Buffer** waves, size_t numTables) {
    self->waves = waves;
    self->length = numTables;
}

struct sig_WavetableBank* sig_WavetableBank_new(
    struct sig_Allocator* allocator,
    size_t numTables, size_t tableLength, struct sig_Status* status) {
    struct sig_WavetableBank* self = sig_MALLOC(allocator,
        struct sig_WavetableBank);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    struct sig_Buffer** waves = (struct sig_Buffer**) allocator->impl->malloc(
        allocator, sizeof(struct sig_Buffer*) * numTables);
    sig_WavetableBank_init(self, waves, 0);
    if (waves == NULL && numTables > 0) {
        sig_WavetableBank_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    for (size_t i = 0; i < numTables; i++) {
        waves[i] = sig_Buffer_new(allocator, tableLength, status);
        if (waves[i] == NULL) {
            sig_WavetableBank_destroy(allocator, self);
            return NULL;
        }
        // The length only includes tables that exist so that the bank can
        // be destroyed at any point.
        self->length = i + 1;
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

extern inline float sig_WavetableBank_readLinearAtPhase(
    struct sig_WavetableBank* self,
    float tableIdx, float phase);

void sig_WavetableBank_destroy(struct sig_Allocator* allocator,
    struct sig_WavetableBank* self) {
    for (size_t i = 0; i < self->length; i++) {
        sig_Buffer_destroy(allocator, self->waves[i]);
        self->waves[i] = NULL;
    }

    allocator->impl->free(allocator, self->waves);
    self->waves = NULL;
    allocator->impl->free(allocator, self);
    self = NULL;
}

void sig_AdditiveWavetableBank_init(struct sig_AdditiveWavetableBank* self,
    const struct sig_WaveformShape* shapes, size_t numShapes,
    struct sig_WavetableBank** levels, size_t numLevels, size_t tableLength,
    float lowestFrequency, float maxHarmonicFrequency,
    enum sig_HarmonicTaper taper, struct sig_FFT* fft,
    float_array_ptr SIG_RESTRICT imaginary, struct sig_Status* status) {
    self->shapes = shapes;
    self->numShapes = numShapes;
    self->levels = levels;
    self->numLevels = numLevels;
    self->tableLength = tableLength;
    self->lowestFrequency = lowestFrequency;
    self->maxHarmonicFrequency = maxHarmonicFrequency;
    self->taper = taper;

    if (!sig_FFT_isValidLength(tableLength)) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return;
    }

    sig_AdditiveWavetableBank_fill(self, fft, imaginary);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

static bool sig_AdditiveWavetableBank_allocateMembers(
    struct sig_Allocator* allocator, struct sig_AdditiveWavetableBank* self,
    const struct sig_WaveformShape* shapes, size_t numShapes,
    size_t numLevels, size_t tableLength) {
    struct sig_WaveformShape* shapesCopy = (struct sig_WaveformShape*)
        allocator->impl->malloc(allocator,
            sizeof(struct sig_WaveformShape) * numShapes);
    self->shapes = shapesCopy;
    self->levels = (struct sig_WavetableBank**) allocator->impl->malloc(
        allocator, sizeof(struct sig_WavetableBank*) * numLevels);
    self->numLevels = 0;

    if ((shapesCopy == NULL && numShapes > 0) ||
        (self->levels == NULL && numLevels > 0)) {
        return false;
    }

    for (size_t i = 0; i < numShapes; i++) {
        shapesCopy[i] = shapes[i];
    }

    for (size_t level = 0; level < numLevels; level++) {
        self->levels[level] = sig_WavetableBank_new(allocator, numShapes,
            tableLength, NULL);
        if (self->levels[level] == NULL) {
            return false;
        }
        self->numLevels = level + 1;
    }

    return true;
}

struct sig_AdditiveWavetableBank* sig_AdditiveWavetableBank_new(
    struct sig_Allocator* allocator, const struct sig_WaveformShape* shapes,
    size_t numShapes, size_t numLevels, size_t tableLength,
    float lowestFrequency, float maxHarmonicFrequency,
    enum sig_HarmonicTaper taper, struct sig_Status* status) {
    if (!sig_FFT_isValidLength(tableLength)) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_AdditiveWavetableBank* self = sig_MALLOC(allocator,
        struct sig_AdditiveWavetableBank);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    bool didAllocate = sig_AdditiveWavetableBank_allocateMembers(allocator,
        self, shapes, numShapes, numLevels, tableLength);

    // These are allocated last to avoid fragmentation because they are freed below.
    struct sig_FFT* fft = sig_FFT_new(allocator, tableLength, NULL);
    float_array_ptr imaginary = sig_samples_new(allocator, tableLength, NULL);

    if (didAllocate && fft != NULL && imaginary != NULL) {
        sig_AdditiveWavetableBank_init(self, self->shapes, numShapes,
            self->levels, numLevels, tableLength, lowestFrequency,
            maxHarmonicFrequency, taper, fft, imaginary, status);
    } else {
        sig_AdditiveWavetableBank_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        self = NULL;
    }

    allocator->impl->free(allocator, imaginary);
    sig_FFT_destroy(allocator, fft);

    return self;
}

size_t sig_AdditiveWavetableBank_numHarmonics(
    struct sig_AdditiveWavetableBank* self, size_t level) {
    float topOfOctave = self->lowestFrequency *
        powf(2.0f, (float) (level + 1));
    size_t numHarmonics = (size_t) (self->maxHarmonicFrequency / topOfOctave);
    size_t maxHarmonics = self->tableLength / 2 - 1;

    if (numHarmonics < 1) {
        return 1;
    }

    return numHarmonics > maxHarmonics ? maxHarmonics : numHarmonics;
}

void sig_AdditiveWavetableBank_fill(
    struct sig_AdditiveWavetableBank* self, struct sig_FFT* fft,
    float_array_ptr SIG_RESTRICT imaginary) {
    for (size_t level = 0; level < self->numLevels; level++) {
        size_t numHarmonics = sig_AdditiveWavetableBank_numHarmonics(self,
            level);
        for (size_t shape = 0; shape < self->numShapes; shape++) {
            sig_Buffer_fillWithHarmonics(self->levels[level]->waves[shape],
                fft, imaginary, &self->shapes[shape], numHarmonics,
                self->taper);
        }
    }
}

extern inline float sig_AdditiveWavetableBank_levelForFrequency(
    struct sig_AdditiveWavetableBank* self, float frequency);

extern inline float sig_AdditiveWavetableBank_readLinearAtPhase(
    struct sig_AdditiveWavetableBank* self, float level, float tableIdx,
    float phase);

void sig_AdditiveWavetableBank_destroy(struct sig_Allocator* allocator,
    struct sig_AdditiveWavetableBank* self) {
    for (size_t level = 0; level < self->numLevels; level++) {
        sig_WavetableBank_destroy(allocator, self->levels[level]);
        self->levels[level] = NULL;
    }

    allocator->impl->free(allocator, self->levels);
    self->levels = NULL;
    allocator->impl->free(allocator, (void*) self->shapes);
    self->shapes = NULL;
    allocator->impl->free(allocator, self);
}

size_t sig_DelayLine_size(size_t maxDelayLength) {
    return sizeof(struct sig_DelayLine) + sizeof(struct sig_Buffer) +
        maxDelayLength * sizeof(float);
}

struct sig_DelayLine* sig_DelayLine_new(struct sig_Allocator* allocator,
    size_t maxDelayLength, struct sig_Status* status) {
    struct sig_Buffer* buffer = sig_Buffer_new(allocator, maxDelayLength,
        status);
    if (buffer == NULL) {
        return NULL;
    }

    struct sig_DelayLine* self = sig_DelayLine_newWithTransferredBuffer(
        allocator, buffer, status);
    if (self == NULL) {
        sig_Buffer_destroy(allocator, buffer);
    }

    return self;
}

struct sig_DelayLine* sig_DelayLine_newSeconds(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, float maxDelaySecs,
    struct sig_Status* status) {
    size_t maxDelayLength = (size_t) roundf(
        maxDelaySecs * audioSettings->sampleRate);

    return sig_DelayLine_new(allocator, maxDelayLength, status);
}

struct sig_DelayLine* sig_DelayLine_newWithTransferredBuffer(
    struct sig_Allocator* allocator, struct sig_Buffer* buffer,
    struct sig_Status* status) {
    struct sig_DelayLine* self = sig_MALLOC(allocator, struct sig_DelayLine);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->buffer = buffer;
    sig_DelayLine_init(self);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_DelayLine_init(struct sig_DelayLine* self) {
    self->writeIdx = 0;
    sig_Buffer_fillWithSilence(self->buffer); // Zero the delay line.
}

extern inline float sig_DelayLine_readAt(
    struct sig_DelayLine* self, size_t readPos);

extern inline float sig_DelayLine_linearReadAt(
    struct sig_DelayLine* self, float readPos);

extern inline float sig_DelayLine_cubicReadAt(
    struct sig_DelayLine* self, float readPos);

extern inline float sig_DelayLine_allpassReadAt(
    struct sig_DelayLine* self, float readPos,
    float previousSample);


extern inline float sig_DelayLine_readAtTime(
    struct sig_DelayLine* self, float source,
    float tapTime, float sampleRate);

extern inline float sig_DelayLine_linearReadAtTime(
    struct sig_DelayLine* self, float source, float tapTime,
    float sampleRate);

extern inline float sig_DelayLine_cubicReadAtTime(
    struct sig_DelayLine* self, float source, float tapTime,
    float sampleRate);

extern inline float sig_DelayLine_allpassReadAtTime(
    struct sig_DelayLine* self, float source, float tapTime,
    float sampleRate, float previousSample);


extern inline float sig_DelayLine_readAtTimes(
    struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale);

extern inline float sig_DelayLine_linearReadAtTimes(
    struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale);

extern inline float sig_DelayLine_cubicReadAtTimes(
    struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale);

extern inline void sig_DelayLine_write(struct sig_DelayLine* self,
    float sample);

extern inline float sig_DelayLine_calcFeedbackGain(float delayTime,
    float decayTime);

extern inline float sig_DelayLine_feedback(float sample,
    float read, float g);


extern inline float sig_DelayLine_comb(struct sig_DelayLine* self,
    float sample, size_t readPos, float g);

extern inline float sig_DelayLine_linearComb(
    struct sig_DelayLine* self, float sample, float readPos,
    float g);

extern inline float sig_DelayLine_cubicComb(
    struct sig_DelayLine* self, float sample, float readPos,
    float g);

extern inline float sig_DelayLine_allpass(
    struct sig_DelayLine* self, float sample, size_t readPos,
    float g);

extern inline float sig_DelayLine_linearAllpass(
    struct sig_DelayLine* self, float sample, float readPos,
    float g);

extern inline float sig_DelayLine_cubicAllpass(
    struct sig_DelayLine* self, float sample, float readPos,
    float g);

void sig_DelayLine_destroy(struct sig_Allocator* allocator,
    struct sig_DelayLine* self) {
    if (self == NULL) {
        return;
    }

    sig_Buffer_destroy(allocator, self->buffer);
    allocator->impl->free(allocator, self);
}

// Returns the number of half-band stages needed for a given oversampling
// factor. Returns 0 if the factor is not 2, 4, 8, or 16.
static inline size_t sig_oversampling_numStages(uint8_t factor) {
    for (size_t i = 1; i <= sig_OVERSAMPLING_MAX_STAGES; i++) {
        if (factor == 1 << i) {
            return i;
        }
    }

    return 0;
}

// Returns the delay at DC of a half-band stage in one direction,
// in samples at the stage's higher rate.
static inline float sig_oversampling_stageDelay(
    const struct sig_filter_OversamplingDesign* design, size_t stageIdx) {
    const struct sig_filter_HalfbandStage* stage = &design->stages[stageIdx];

    if (design->type == SIG_FILTER_HALFBAND_FIR) {
        return (float) (2 * stage->numCoefficients - 1);
    }

    float delay = 0.5f;
    for (size_t i = 0; i < stage->numCoefficients; i++) {
        const float a = stage->coefficients[i];
        delay += (1.0f - a) / (1.0f + a);
    }

    return delay;
}

// Returns the delay at DC of a cascade's first stages in one direction,
// in samples at the lowest rate.
static inline float sig_oversampling_cascadeDelay(
    const struct sig_filter_OversamplingDesign* design, size_t numStages) {
    float delay = 0.0f;

    for (size_t i = 0; i < numStages; i++) {
        delay += sig_oversampling_stageDelay(design, i) /
            (float) ((size_t) 2 << i);
    }

    return delay;
}

// Returns the delay, in samples, to apply to the input of an FIR upsampler's
// last stage. It makes the latency of a round trip a whole number of samples
// at the lowest rate.
static inline size_t sig_oversampling_lastStageDelay(
    const struct sig_filter_OversamplingDesign* design, size_t numStages) {
    if (design->type != SIG_FILTER_HALFBAND_FIR) {
        return 0;
    }

    // The round trip's latency without the delay, in samples at the last
    // stage's input rate.
    const size_t unit = (size_t) 1 << (numStages - 1);
    size_t latency = 0;
    for (size_t i = 0; i < numStages; i++) {
        latency += (2 * design->stages[i].numCoefficients - 1) *
            (unit >> i);
    }

    return (unit - latency % unit) % unit;
}

static inline size_t sig_oversampling_lineLength(size_t historyLength,
    size_t filterHistoryLength, size_t blockLength) {
    return historyLength + (blockLength > filterHistoryLength ? blockLength :
        filterHistoryLength);
}

static inline void sig_oversampling_clearBuffers(float_array_ptr* buffers) {
    for (size_t i = 0; i < sig_OVERSAMPLING_MAX_STAGES; i++) {
        buffers[i] = NULL;
    }
}

static inline void sig_oversampling_freeBuffers(
    struct sig_Allocator* allocator, float_array_ptr* buffers) {
    for (size_t i = 0; i < sig_OVERSAMPLING_MAX_STAGES; i++) {
        if (buffers[i] != NULL) {
            allocator->impl->free(allocator, buffers[i]);
        }
    }
}

static inline size_t sig_filter_Upsampler_historyLength(
    struct sig_filter_Upsampler* self, size_t stageIdx) {
    const size_t filterHistoryLength =
        2 * self->design->stages[stageIdx].numCoefficients - 1;

    return (size_t) 2 << stageIdx == self->factor ?
        filterHistoryLength + self->lastStageDelay : filterHistoryLength;
}

static inline size_t sig_filter_Upsampler_stateLength(
    struct sig_filter_Upsampler* self, size_t stageIdx) {
    const size_t numCoefficients =
        self->design->stages[stageIdx].numCoefficients;

    if (self->design->type == SIG_FILTER_HALFBAND_IIR) {
        return numCoefficients + 2;
    }

    return sig_oversampling_lineLength(sig_filter_Upsampler_historyLength(self,
        stageIdx), 2 * numCoefficients - 1, self->maxBlockSize << stageIdx);
}

static inline bool sig_filter_Upsampler_allocateBuffers(
    struct sig_Allocator* allocator, struct sig_filter_Upsampler* self) {
    const size_t numStages = sig_oversampling_numStages(self->factor);

    for (size_t i = 0; i < numStages; i++) {
        self->state[i] = sig_samples_new(allocator,
            sig_filter_Upsampler_stateLength(self, i), NULL);
        if (self->state[i] == NULL) {
            return false;
        }

        if (i == numStages - 1) {
            break;
        }

        self->blocks[i] = sig_samples_new(allocator,
            self->maxBlockSize << (i + 1), NULL);
        if (self->blocks[i] == NULL) {
            return false;
        }
    }

    return true;
}

struct sig_filter_OversamplingDesign* sig_filter_OversamplingDesign_new(
    struct sig_Allocator* allocator, struct sig_Status* status) {
    struct sig_filter_OversamplingDesign* self = sig_MALLOC(allocator,
        struct sig_filter_OversamplingDesign);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->type = SIG_FILTER_HALFBAND_FIR;
    for (size_t i = 0; i < sig_OVERSAMPLING_MAX_STAGES; i++) {
        self->stages[i].coefficients = NULL;
        self->stages[i].numCoefficients = 0;
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_filter_OversamplingDesign_destroy(struct sig_Allocator* allocator,
    struct sig_filter_OversamplingDesign* self) {
    allocator->impl->free(allocator, self);
}

struct sig_filter_Upsampler* sig_filter_Upsampler_new(
    struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    const size_t numStages = sig_oversampling_numStages(factor);
    if (design == NULL || numStages == 0 || maxBlockSize == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_filter_Upsampler* self = sig_MALLOC(allocator,
        struct sig_filter_Upsampler);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->design = design;
    self->factor = factor;
    self->maxBlockSize = maxBlockSize;
    self->lastStageDelay = sig_oversampling_lastStageDelay(design, numStages);
    self->latency = sig_oversampling_cascadeDelay(design, numStages) +
        (float) self->lastStageDelay / (float) (factor / 2);
    sig_oversampling_clearBuffers(self->state);
    sig_oversampling_clearBuffers(self->blocks);

    if (!sig_filter_Upsampler_allocateBuffers(allocator, self)) {
        sig_filter_Upsampler_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_filter_Upsampler_init(self);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_filter_Upsampler_init(struct sig_filter_Upsampler* self) {
    const size_t numStages = sig_oversampling_numStages(self->factor);

    for (size_t i = 0; i < numStages; i++) {
        sig_fillWithSilence(self->state[i],
            sig_filter_Upsampler_stateLength(self, i));
        self->historyStart[i] = 0;
    }

    self->samplesSinceDenormalCheck = 0;
}

// Makes room for a block of new samples after the history in an FIR line. If
// the block doesn't fit, the history is moved to the front of the line.
static inline void sig_oversampling_ensureContiguousSpace(float* line,
    size_t historyLength, size_t freeLength, size_t* historyStart,
    size_t length) {
    if (*historyStart + length <= freeLength) {
        return;
    }

    const float* history = line + *historyStart;
    for (size_t i = 0; i < historyLength; i++) {
        line[i] = history[i];
    }
    *historyStart = 0;
}

static inline void sig_oversampling_copy(const float* SIG_RESTRICT source,
    size_t length, float* SIG_RESTRICT destination) {
    for (size_t i = 0; i < length; i++) {
        destination[i] = source[i];
    }
}

#define sig_OVERSAMPLING_DENORMAL_CHECK_INTERVAL 64

// Zeroes any values in an IIR stage's filter memory with a magnitude below
// 1e-15. Otherwise, silent input makes them decay into denormal values, which
// some processors handle slowly.
static inline void sig_oversampling_flushState(float* SIG_RESTRICT state,
    size_t length) {
    const float threshold = 1e-15f;

    for (size_t i = 0; i < length; i++) {
        if (state[i] < threshold && state[i] > -threshold) {
            state[i] = 0.0f;
        }
    }
}

static inline bool sig_oversampling_isDenormalCheckDue(
    size_t* samplesSinceDenormalCheck, size_t length) {
    *samplesSinceDenormalCheck += length;
    if (*samplesSinceDenormalCheck <
        sig_OVERSAMPLING_DENORMAL_CHECK_INTERVAL) {
        return false;
    }

    *samplesSinceDenormalCheck = 0;

    return true;
}


typedef void (*sig_filter_Upsampler_generateStageFn)(
    struct sig_filter_Upsampler* self, size_t stageIdx, float_array_ptr in,
    size_t length, float_array_ptr out);

static inline void sig_filter_Upsampler_generateFIRStage(
    struct sig_filter_Upsampler* self, size_t stageIdx,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out) {
    const struct sig_filter_HalfbandStage* stage =
        &self->design->stages[stageIdx];
    const size_t historyLength = sig_filter_Upsampler_historyLength(self,
        stageIdx);
    const size_t freeLength = sig_filter_Upsampler_stateLength(self, stageIdx) -
        historyLength;
    float* line = FLOAT_ARRAY(self->state[stageIdx]);

    sig_oversampling_ensureContiguousSpace(line, historyLength, freeLength,
        &self->historyStart[stageIdx], length);
    const size_t historyStart = self->historyStart[stageIdx];
    sig_oversampling_copy(FLOAT_ARRAY(in), length,
        line + historyStart + historyLength);
    sig_filter_halfbandFIR_interpolate(stage->coefficients,
        stage->numCoefficients, line + historyStart, length, out);
    self->historyStart[stageIdx] = historyStart + length;
}

static inline void sig_filter_Upsampler_generateIIRStage(
    struct sig_filter_Upsampler* self, size_t stageIdx,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out) {
    const struct sig_filter_HalfbandStage* stage =
        &self->design->stages[stageIdx];

    sig_filter_halfbandIIR_interpolate(stage->coefficients,
        stage->numCoefficients, self->state[stageIdx], in, length, out);
}

static inline void sig_filter_Upsampler_generateStages(
    struct sig_filter_Upsampler* self, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out,
    sig_filter_Upsampler_generateStageFn generateStage) {
    const size_t numStages = sig_oversampling_numStages(self->factor);
    float_array_ptr stageIn = in;

    for (size_t i = 0; i < numStages; i++) {
        float_array_ptr stageOut = i == numStages - 1 ? out :
            self->blocks[i];

        generateStage(self, i, stageIn, length << i, stageOut);
        stageIn = stageOut;
    }
}

static inline void sig_filter_Upsampler_flushState(
    struct sig_filter_Upsampler* self) {
    const size_t numStages = sig_oversampling_numStages(self->factor);

    for (size_t i = 0; i < numStages; i++) {
        sig_oversampling_flushState(FLOAT_ARRAY(self->state[i]),
            sig_filter_Upsampler_stateLength(self, i));
    }
}

static inline void sig_filter_Upsampler_generateIIR(
    struct sig_filter_Upsampler* self, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out) {
    const size_t factor = self->factor;
    const size_t interval = sig_OVERSAMPLING_DENORMAL_CHECK_INTERVAL;

    for (size_t i = 0; i < length; i += interval) {
        const size_t remaining = length - i;
        const size_t partLength = remaining < interval ? remaining : interval;

        sig_filter_Upsampler_generateStages(self, FLOAT_ARRAY(in) + i,
            partLength, FLOAT_ARRAY(out) + i * factor,
            sig_filter_Upsampler_generateIIRStage);
        if (sig_oversampling_isDenormalCheckDue(
            &self->samplesSinceDenormalCheck, partLength)) {
            sig_filter_Upsampler_flushState(self);
        }
    }
}

void sig_filter_Upsampler_generate(struct sig_filter_Upsampler* self,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out, struct sig_Status* status) {
    if (length > self->maxBlockSize) {
        sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
        return;
    }

    if (self->design->type == SIG_FILTER_HALFBAND_FIR) {
        sig_filter_Upsampler_generateStages(self, in, length, out,
            sig_filter_Upsampler_generateFIRStage);
    } else {
        sig_filter_Upsampler_generateIIR(self, in, length, out);
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

void sig_filter_Upsampler_destroy(struct sig_Allocator* allocator,
    struct sig_filter_Upsampler* self) {
    sig_oversampling_freeBuffers(allocator, self->state);
    sig_oversampling_freeBuffers(allocator, self->blocks);
    allocator->impl->free(allocator, self);
}

static inline size_t sig_filter_Downsampler_evenLineLength(
    struct sig_filter_Downsampler* self, size_t stageIdx) {
    const size_t historyLength =
        2 * self->design->stages[stageIdx].numCoefficients - 1;

    return sig_oversampling_lineLength(historyLength, historyLength,
        self->maxBlockSize << stageIdx);
}

static inline size_t sig_filter_Downsampler_oddLineLength(
    struct sig_filter_Downsampler* self, size_t stageIdx) {
    const size_t historyLength =
        self->design->stages[stageIdx].numCoefficients;

    return sig_oversampling_lineLength(historyLength, historyLength,
        self->maxBlockSize << stageIdx);
}

// Returns the number of samples in a stage's filter memory. For an FIR stage,
// it contains a line of even samples, followed by a line of odd samples.
static inline size_t sig_filter_Downsampler_stateLength(
    struct sig_filter_Downsampler* self, size_t stageIdx) {
    if (self->design->type == SIG_FILTER_HALFBAND_IIR) {
        return self->design->stages[stageIdx].numCoefficients + 3;
    }

    return sig_filter_Downsampler_evenLineLength(self, stageIdx) +
        sig_filter_Downsampler_oddLineLength(self, stageIdx);
}

static inline bool sig_filter_Downsampler_allocateBuffers(
    struct sig_Allocator* allocator, struct sig_filter_Downsampler* self) {
    const size_t numStages = sig_oversampling_numStages(self->factor);

    for (size_t i = 0; i < numStages; i++) {
        self->state[i] = sig_samples_new(allocator,
            sig_filter_Downsampler_stateLength(self, i), NULL);
        if (self->state[i] == NULL) {
            return false;
        }

        if (i == 0) {
            continue;
        }

        self->blocks[i] = sig_samples_new(allocator, self->maxBlockSize << i,
            NULL);
        if (self->blocks[i] == NULL) {
            return false;
        }
    }

    return true;
}

struct sig_filter_Downsampler* sig_filter_Downsampler_new(
    struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    const size_t numStages = sig_oversampling_numStages(factor);
    if (design == NULL || numStages == 0 || maxBlockSize == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_filter_Downsampler* self = sig_MALLOC(allocator,
        struct sig_filter_Downsampler);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->design = design;
    self->factor = factor;
    self->maxBlockSize = maxBlockSize;
    self->latency = sig_oversampling_cascadeDelay(design, numStages);
    sig_oversampling_clearBuffers(self->state);
    sig_oversampling_clearBuffers(self->blocks);

    if (!sig_filter_Downsampler_allocateBuffers(allocator, self)) {
        sig_filter_Downsampler_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_filter_Downsampler_init(self);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_filter_Downsampler_init(struct sig_filter_Downsampler* self) {
    const size_t numStages = sig_oversampling_numStages(self->factor);

    for (size_t i = 0; i < numStages; i++) {
        sig_fillWithSilence(self->state[i],
            sig_filter_Downsampler_stateLength(self, i));
        self->evenHistoryStart[i] = 0;
        self->oddHistoryStart[i] = 0;
    }

    self->samplesSinceDenormalCheck = 0;
}

typedef void (*sig_filter_Downsampler_generateStageFn)(
    struct sig_filter_Downsampler* self, size_t stageIdx, float_array_ptr in,
    size_t length, float_array_ptr out);

static inline void sig_filter_Downsampler_generateFIRStage(
    struct sig_filter_Downsampler* self, size_t stageIdx,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out) {
    const struct sig_filter_HalfbandStage* stage =
        &self->design->stages[stageIdx];
    const size_t evenHistoryLength = 2 * stage->numCoefficients - 1;
    const size_t oddHistoryLength = stage->numCoefficients;
    const size_t evenLineLength = sig_filter_Downsampler_evenLineLength(self,
        stageIdx);
    const size_t oddLineLength = sig_filter_Downsampler_oddLineLength(self,
        stageIdx);
    float* evenLine = FLOAT_ARRAY(self->state[stageIdx]);
    float* oddLine = evenLine + evenLineLength;

    sig_oversampling_ensureContiguousSpace(evenLine, evenHistoryLength,
        evenLineLength - evenHistoryLength,
        &self->evenHistoryStart[stageIdx], length);
    sig_oversampling_ensureContiguousSpace(oddLine, oddHistoryLength,
        oddLineLength - oddHistoryLength, &self->oddHistoryStart[stageIdx],
        length);

    const size_t evenHistoryStart = self->evenHistoryStart[stageIdx];
    const size_t oddHistoryStart = self->oddHistoryStart[stageIdx];
    const float* SIG_RESTRICT source = FLOAT_ARRAY(in);
    float* SIG_RESTRICT evenBlock = evenLine + evenHistoryStart +
        evenHistoryLength;
    float* SIG_RESTRICT oddBlock = oddLine + oddHistoryStart +
        oddHistoryLength;
    for (size_t i = 0; i < length; i++) {
        evenBlock[i] = source[2 * i];
        oddBlock[i] = source[2 * i + 1];
    }

    sig_filter_halfbandFIR_decimate(stage->coefficients,
        stage->numCoefficients, evenLine + evenHistoryStart,
        oddLine + oddHistoryStart, length, out);
    self->evenHistoryStart[stageIdx] = evenHistoryStart + length;
    self->oddHistoryStart[stageIdx] = oddHistoryStart + length;
}

static inline void sig_filter_Downsampler_generateIIRStage(
    struct sig_filter_Downsampler* self, size_t stageIdx,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out) {
    const struct sig_filter_HalfbandStage* stage =
        &self->design->stages[stageIdx];

    sig_filter_halfbandIIR_decimate(stage->coefficients,
        stage->numCoefficients, self->state[stageIdx], in, length, out);
}

static inline void sig_filter_Downsampler_generateStages(
    struct sig_filter_Downsampler* self, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out,
    sig_filter_Downsampler_generateStageFn generateStage) {
    const size_t numStages = sig_oversampling_numStages(self->factor);
    float_array_ptr stageIn = in;

    for (size_t i = numStages; i > 0; i--) {
        const size_t stageIdx = i - 1;
        float_array_ptr stageOut = stageIdx == 0 ? out :
            self->blocks[stageIdx];

        generateStage(self, stageIdx, stageIn, length << stageIdx, stageOut);
        stageIn = stageOut;
    }
}

static inline void sig_filter_Downsampler_flushState(
    struct sig_filter_Downsampler* self) {
    const size_t numStages = sig_oversampling_numStages(self->factor);

    for (size_t i = 0; i < numStages; i++) {
        sig_oversampling_flushState(FLOAT_ARRAY(self->state[i]),
            sig_filter_Downsampler_stateLength(self, i));
    }
}

static inline void sig_filter_Downsampler_generateIIR(
    struct sig_filter_Downsampler* self, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out) {
    const size_t factor = self->factor;
    const size_t interval = sig_OVERSAMPLING_DENORMAL_CHECK_INTERVAL;

    for (size_t i = 0; i < length; i += interval) {
        const size_t remaining = length - i;
        const size_t partLength = remaining < interval ? remaining : interval;

        sig_filter_Downsampler_generateStages(self, FLOAT_ARRAY(
            in) + i * factor, partLength, FLOAT_ARRAY(out) + i,
            sig_filter_Downsampler_generateIIRStage);
        if (sig_oversampling_isDenormalCheckDue(
            &self->samplesSinceDenormalCheck, partLength)) {
            sig_filter_Downsampler_flushState(self);
        }
    }
}

void sig_filter_Downsampler_generate(struct sig_filter_Downsampler* self,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out, struct sig_Status* status) {
    if (length > self->maxBlockSize) {
        sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
        return;
    }

    if (self->design->type == SIG_FILTER_HALFBAND_FIR) {
        sig_filter_Downsampler_generateStages(self, in, length, out,
            sig_filter_Downsampler_generateFIRStage);
    } else {
        sig_filter_Downsampler_generateIIR(self, in, length, out);
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

void sig_filter_Downsampler_destroy(struct sig_Allocator* allocator,
    struct sig_filter_Downsampler* self) {
    sig_oversampling_freeBuffers(allocator, self->state);
    sig_oversampling_freeBuffers(allocator, self->blocks);
    allocator->impl->free(allocator, self);
}

static inline bool sig_filter_Oversampler_allocateMembers(
    struct sig_Allocator* allocator, struct sig_filter_Oversampler* self,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    self->upsampler = sig_filter_Upsampler_new(allocator, design, factor,
        maxBlockSize, status);
    if (self->upsampler == NULL) {
        return false;
    }

    self->downsampler = sig_filter_Downsampler_new(allocator, design, factor,
        maxBlockSize, status);
    if (self->downsampler == NULL) {
        return false;
    }

    self->block = sig_samples_new(allocator, maxBlockSize * factor, NULL);

    return self->block != NULL;
}

struct sig_filter_Oversampler* sig_filter_Oversampler_new(
    struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    if (design == NULL || sig_oversampling_numStages(factor) == 0 ||
        maxBlockSize == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_filter_Oversampler* self = sig_MALLOC(allocator,
        struct sig_filter_Oversampler);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->upsampler = NULL;
    self->downsampler = NULL;
    self->block = NULL;

    bool didAllocate = sig_filter_Oversampler_allocateMembers(allocator, self,
        design, factor, maxBlockSize, status);

    if (!didAllocate) {
        sig_filter_Oversampler_destroy(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    self->latency = self->upsampler->latency + self->downsampler->latency;
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_filter_Oversampler_init(struct sig_filter_Oversampler* self) {
    sig_filter_Upsampler_init(self->upsampler);
    sig_filter_Downsampler_init(self->downsampler);
}

void sig_filter_Oversampler_destroy(struct sig_Allocator* allocator,
    struct sig_filter_Oversampler* self) {
    if (self->upsampler != NULL) {
        sig_filter_Upsampler_destroy(allocator, self->upsampler);
    }

    if (self->downsampler != NULL) {
        sig_filter_Downsampler_destroy(allocator, self->downsampler);
    }

    if (self->block != NULL) {
        allocator->impl->free(allocator, self->block);
    }

    allocator->impl->free(allocator, self);
}

struct sig_Allocator* sig_SignalContext_chooseAllocator(
    struct sig_SignalContext* self, const struct sig_MemoryRequest* request,
    struct sig_Status* status) {
    struct sig_Allocator* allocator = self->allocator;
    if (self->chooseAllocator != NULL) {
        allocator = self->chooseAllocator(self->hostData, request);
    }

    if (allocator == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
    }

    return allocator;
}

struct sig_SignalContext* sig_SignalContext_newOversampled(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    uint8_t factor, struct sig_Status* status) {
    if (sig_oversampling_numStages(factor) == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_AudioSettings* audioSettings = sig_MALLOC(allocator,
        struct sig_AudioSettings);
    if (audioSettings == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    audioSettings->sampleRate = context->audioSettings->sampleRate *
        (float) factor;
    audioSettings->numChannels = context->audioSettings->numChannels;
    audioSettings->blockSize = context->audioSettings->blockSize * factor;

    struct sig_SignalContext* self = sig_SignalContext_new(allocator,
        audioSettings, status);
    if (self == NULL) {
        sig_AudioSettings_destroy(allocator, audioSettings);
        return NULL;
    }

    self->allocator = context->allocator;
    self->chooseAllocator = context->chooseAllocator;
    self->hostData = context->hostData;

    return self;
}

void sig_SignalContext_destroyOversampled(struct sig_Allocator* allocator,
    struct sig_SignalContext* self) {
    struct sig_AudioSettings* audioSettings = self->audioSettings;

    sig_SignalContext_destroy(allocator, self);
    sig_AudioSettings_destroy(allocator, audioSettings);
}

extern inline float sig_mix_linearXFade(float left, float right,
    float mix);

extern inline float sig_shape_sineWavefolder(float x, float gain,
    float factor);

extern inline float sig_shape_softClip(float x, float threshold);

const struct sig_spec_Port* sig_spec_findPort(
    const struct sig_spec_Port* ports, size_t numPorts, const char* name) {
    for (size_t i = 0; i < numPorts; i++) {
        if (strcmp(ports[i].name, name) == 0) {
            return &ports[i];
        }
    }

    return NULL;
}

const struct sig_spec_Port* sig_spec_findInput(
    const struct sig_spec_Signal* spec, const char* name) {
    return sig_spec_findPort(spec->inputs, spec->numInputs, name);
}

const struct sig_spec_Port* sig_spec_findOutput(
    const struct sig_spec_Signal* spec, const char* name) {
    return sig_spec_findPort(spec->outputs, spec->numOutputs, name);
}

float* sig_spec_valueAt(void* signal, const struct sig_spec_Port* port) {
    return (float*) ((char*) signal + port->offset);
}

float_array_ptr* sig_spec_blockAt(void* signal,
    const struct sig_spec_Port* port) {
    return (float_array_ptr*) ((char*) signal + port->offset);
}

void sig_Signal_silenceOutputs(void* signal) {
    struct sig_Signal* self = (struct sig_Signal*) signal;
    for (size_t i = 0; i < self->spec->numOutputs; i++) {
        sig_fillWithSilence(
            *sig_spec_blockAt(signal, &self->spec->outputs[i]),
            self->audioSettings->blockSize);
    }
}

static void sig_spec_newOutputs(struct sig_Allocator* allocator,
    void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;
    for (size_t i = 0; i < spec->numOutputs; i++) {
        float_array_ptr block = sig_AudioBlock_new(allocator,
            context->audioSettings, status);
        if (block == NULL) {
            return;
        }

        sig_fillWithSilence(block, context->audioSettings->blockSize);
        *sig_spec_blockAt(signal, &spec->outputs[i]) = block;
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

static float_array_ptr sig_spec_defaultBlock(
    struct sig_SignalContext* context, float defaultValue) {
    if (defaultValue == 0.0f) {
        return context->silence->outputs.main;
    } else if (defaultValue == 1.0f) {
        return context->unity->outputs.main;
    } else if (defaultValue == sig_DEFAULT_OSCILLATOR_FREQUENCY) {
        return context->oscillatorFrequency->outputs.main;
    } else if (defaultValue == sig_DEFAULT_FILTER_FREQUENCY) {
        return context->filterFrequency->outputs.main;
    }

    return NULL;
}

void sig_Signal_init(void* signal, struct sig_SignalContext* context,
    const struct sig_spec_Signal* spec, struct sig_Status* status) {
    memset(signal, 0, spec->size);

    struct sig_Signal* self = (struct sig_Signal*) signal;
    self->audioSettings = context->audioSettings;
    self->generate = spec->generate;
    self->spec = spec;

    sig_Signal_setDefaults(signal, context, status);
    sig_Signal_reset(signal, context);
}

void sig_Signal_reset(void* signal, struct sig_SignalContext* context) {
    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;
    if (spec->reset != NULL) {
        spec->reset(signal, context);
    }
}

static void sig_Signal_release(void* signal) {
    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;
    if (spec->release != NULL) {
        spec->release(signal);
    }
}

void sig_Signal_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    if (signal == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return;
    }

    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;
    if (spec->prepare != NULL) {
        sig_Signal_release(signal);
        spec->prepare(signal, context, status);
        sig_Signal_reset(signal, context);
    }

    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

void sig_Signal_setDefaults(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;
    enum sig_Result result = SIG_RESULT_SUCCESS;

    for (size_t i = 0; i < spec->numInputs; i++) {
        const struct sig_spec_Port* input = &spec->inputs[i];

        if (input->rate == SIG_SPEC_PORT_RATE_CONTROL) {
            *sig_spec_valueAt(signal, input) = input->defaultValue;
            continue;
        }

        float_array_ptr block = sig_spec_defaultBlock(context,
            input->defaultValue);
        if (block == NULL) {
            result = SIG_ERROR_INVALID_ARGUMENT;
            block = context->silence->outputs.main;
        }
        *sig_spec_blockAt(signal, input) = block;
    }

    sig_Status_reportResult(status, result);
}

static const struct sig_spec_Port* sig_Signal_checkPort(
    const struct sig_spec_Port* port, enum sig_spec_PortRate rate,
    struct sig_Status* status) {
    if (port == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_NAME_NOT_FOUND);
    } else if (port->rate != rate) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        port = NULL;
    }

    return port;
}

static const struct sig_spec_Signal* sig_Signal_checkSpec(void* signal,
    struct sig_Status* status) {
    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;
    if (spec == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
    }

    return spec;
}

void sig_Signal_set(void* signal, const char* name, float value,
    struct sig_Status* status) {
    const struct sig_spec_Signal* spec = sig_Signal_checkSpec(signal, status);
    if (spec == NULL) {
        return;
    }

    const struct sig_spec_Port* parameter = sig_Signal_checkPort(
        sig_spec_findInput(spec, name), SIG_SPEC_PORT_RATE_CONTROL, status);
    if (parameter == NULL) {
        return;
    }

    *sig_spec_valueAt(signal, parameter) = value;
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

void sig_Signal_connect(void* source, const char* outputName,
    void* reader, const char* inputName, struct sig_Status* status) {
    const struct sig_spec_Signal* sourceSpec = sig_Signal_checkSpec(source,
        status);
    if (sourceSpec == NULL) {
        return;
    }

    const struct sig_spec_Port* output = sig_Signal_checkPort(
        sig_spec_findOutput(sourceSpec, outputName), SIG_SPEC_PORT_RATE_AUDIO,
        status);
    if (output == NULL) {
        return;
    }

    const struct sig_spec_Signal* readerSpec = sig_Signal_checkSpec(reader,
        status);
    if (readerSpec == NULL) {
        return;
    }

    const struct sig_spec_Port* input = sig_Signal_checkPort(
        sig_spec_findInput(readerSpec, inputName), SIG_SPEC_PORT_RATE_AUDIO,
        status);
    if (input == NULL) {
        return;
    }

    *sig_spec_blockAt(reader, input) = *sig_spec_blockAt(source, output);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

void* sig_Signal_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, const struct sig_spec_Signal* spec,
    struct sig_Status* status) {
    void* self = allocator->impl->malloc(allocator, spec->size);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);

        return NULL;
    }

    struct sig_Status result;
    sig_Status_init(&result);
    sig_Signal_init(self, context, spec, &result);
    if (result.result == SIG_RESULT_SUCCESS) {
        sig_spec_newOutputs(allocator, self, context, &result);
    }

    sig_Status_reportResult(status, result.result);
    if (result.result != SIG_RESULT_SUCCESS) {
        sig_Signal_destroy(allocator, self);

        return NULL;
    }

    return self;
}

void sig_Signal_destroy(struct sig_Allocator* allocator, void* signal) {
    if (signal == NULL) {
        return;
    }

    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;

    for (size_t i = 0; i < spec->numOutputs; i++) {
        float_array_ptr block = *sig_spec_blockAt(signal, &spec->outputs[i]);
        if (block != NULL) {
            sig_AudioBlock_destroy(allocator, block);
        }
    }

    sig_Signal_release(signal);
    allocator->impl->free(allocator, signal);
}



extern inline void sig_evaluateSignals(
    struct sig_List* signalList) {
    for (size_t i = 0; i < signalList->length; i++) {
        struct sig_Signal* signal =
            (struct sig_Signal*) signalList->items[i];
        signal->generate(signal);
    }
}

void sig_prepareSignals(struct sig_List* signalList,
    struct sig_SignalContext* context, struct sig_Status* status) {
    for (size_t i = 0; i < signalList->length; i++) {
        sig_Signal_prepare(signalList->items[i], context, status);
    }
}

struct sig_SignalListEvaluator* sig_SignalListEvaluator_new(
    struct sig_Allocator* allocator, struct sig_List* signalList,
    struct sig_Status* status) {
    struct sig_SignalListEvaluator* self = sig_MALLOC(allocator,
        struct sig_SignalListEvaluator);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_SignalListEvaluator_init(self, signalList);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_SignalListEvaluator_init(
    struct sig_SignalListEvaluator* self,
    struct sig_List* signalList) {
    self->evaluate = sig_SignalListEvaluator_evaluate;
    self->signalList = signalList;
}

void sig_SignalListEvaluator_evaluate(
    struct sig_SignalEvaluator* evaluator) {
    struct sig_SignalListEvaluator* self =
        (struct sig_SignalListEvaluator*) evaluator;

    sig_evaluateSignals(self->signalList);
}

void sig_SignalListEvaluator_destroy(
    struct sig_Allocator* allocator,
    struct sig_SignalListEvaluator* self) {
    allocator->impl->free(allocator, self);
}

static const struct sig_spec_Port sig_dsp_Value_inputs[] = {
    sig_spec_PARAMETER(sig_dsp_Value, value, 1.0f)
};

static const struct sig_spec_Port sig_dsp_Value_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Value, main)
};

const struct sig_spec_Signal sig_dsp_Value_spec = {
    .name = "sig.dsp.value",
    .size = sizeof(struct sig_dsp_Value),
    .inputs = sig_dsp_Value_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Value_inputs),
    .outputs = sig_dsp_Value_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Value_outputs),
    .reset = sig_dsp_Value_reset,
    .generate = sig_dsp_Value_generate
};

struct sig_dsp_Value* sig_dsp_Value_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Value_spec, status);
}

void sig_dsp_Value_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Value* self = (struct sig_dsp_Value*) signal;

    self->lastSample = NAN;
}

void sig_dsp_Value_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Value* self) {
    sig_Signal_destroy(allocator, self);
}

void sig_dsp_Value_generate(void* signal) {
    struct sig_dsp_Value* self = (struct sig_dsp_Value*) signal;

    if (self->parameters.value == self->lastSample) {
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float value = self->parameters.value;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = value;
    }

    self->lastSample = self->parameters.value;
}


static const struct sig_spec_Port sig_dsp_ConstantValue_inputs[] = {
    sig_spec_PARAMETER(sig_dsp_ConstantValue, value, 0.0f)
};

static const struct sig_spec_Port sig_dsp_ConstantValue_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ConstantValue, main)
};

const struct sig_spec_Signal sig_dsp_ConstantValue_spec = {
    .name = "sig.dsp.constantValue",
    .size = sizeof(struct sig_dsp_ConstantValue),
    .inputs = sig_dsp_ConstantValue_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ConstantValue_inputs),
    .outputs = sig_dsp_ConstantValue_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ConstantValue_outputs),
    .generate = sig_dsp_ConstantValue_generate
};

struct sig_dsp_ConstantValue* sig_dsp_ConstantValue_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context,
    float value, struct sig_Status* status) {
    struct sig_dsp_ConstantValue* self = sig_Signal_new(allocator, context,
        &sig_dsp_ConstantValue_spec, status);
    if (self == NULL) {
        return NULL;
    }

    self->parameters.value = value;
    sig_dsp_ConstantValue_generate(self);

    return self;
}

void sig_dsp_ConstantValue_generate(void* signal) {
    struct sig_dsp_ConstantValue* self =
        (struct sig_dsp_ConstantValue*) signal;

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize, self->parameters.value);
}

void sig_dsp_ConstantValue_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ConstantValue* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Abs_inputs[] = {
    sig_spec_INPUT(sig_dsp_Abs, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Abs_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Abs, main)
};

const struct sig_spec_Signal sig_dsp_Abs_spec = {
    .name = "sig.dsp.abs",
    .size = sizeof(struct sig_dsp_Abs),
    .inputs = sig_dsp_Abs_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Abs_inputs),
    .outputs = sig_dsp_Abs_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Abs_outputs),
    .generate = sig_dsp_Abs_generate
};

struct sig_dsp_Abs* sig_dsp_Abs_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Abs_spec, status);
}

void sig_dsp_Abs_generate(void* signal) {
    struct sig_dsp_Abs* self = (struct sig_dsp_Abs*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = fabsf(in[i]);
    }
}

void sig_dsp_Abs_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Abs* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Clamp_inputs[] = {
    sig_spec_INPUT(sig_dsp_Clamp, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Clamp, min, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Clamp, max, 1.0f)
};

static const struct sig_spec_Port sig_dsp_Clamp_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Clamp, main)
};

const struct sig_spec_Signal sig_dsp_Clamp_spec = {
    .name = "sig.dsp.clamp",
    .size = sizeof(struct sig_dsp_Clamp),
    .inputs = sig_dsp_Clamp_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Clamp_inputs),
    .outputs = sig_dsp_Clamp_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Clamp_outputs),
    .generate = sig_dsp_Clamp_generate
};

struct sig_dsp_Clamp* sig_dsp_Clamp_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Clamp_spec, status);
}

void sig_dsp_Clamp_generate(void* signal) {
    struct sig_dsp_Clamp* self = (struct sig_dsp_Clamp*) signal;
    const float min = self->parameters.min;
    const float max = self->parameters.max;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_clamp(in[i], min, max);
    }
}

void sig_dsp_Clamp_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Clamp* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_Detent_inputs[] = {
    sig_spec_INPUT(sig_dsp_Detent, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Detent, tolerance, 0.01f)
};

static const struct sig_spec_Port sig_dsp_Detent_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Detent, main)
};

const struct sig_spec_Signal sig_dsp_Detent_spec = {
    .name = "sig.dsp.detent",
    .size = sizeof(struct sig_dsp_Detent),
    .inputs = sig_dsp_Detent_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Detent_inputs),
    .outputs = sig_dsp_Detent_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Detent_outputs),
    .generate = sig_dsp_Detent_generate
};

struct sig_dsp_Detent* sig_dsp_Detent_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Detent_spec, status);
}

void sig_dsp_Detent_generate(void* signal) {
    struct sig_dsp_Detent* self = (struct sig_dsp_Detent*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float tolerance = self->parameters.tolerance;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_detent(source[i], tolerance);
    }
}

void sig_dsp_Detent_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Detent* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_ScaleOffset_inputs[] = {
    sig_spec_INPUT(sig_dsp_ScaleOffset, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_ScaleOffset, scale, 1.0f),
    sig_spec_PARAMETER(sig_dsp_ScaleOffset, offset, 0.0f)
};

static const struct sig_spec_Port sig_dsp_ScaleOffset_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ScaleOffset, main)
};

const struct sig_spec_Signal sig_dsp_ScaleOffset_spec = {
    .name = "sig.dsp.scaleOffset",
    .size = sizeof(struct sig_dsp_ScaleOffset),
    .inputs = sig_dsp_ScaleOffset_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ScaleOffset_inputs),
    .outputs = sig_dsp_ScaleOffset_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ScaleOffset_outputs),
    .generate = sig_dsp_ScaleOffset_generate
};

struct sig_dsp_ScaleOffset* sig_dsp_ScaleOffset_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_ScaleOffset_spec,
        status);
}

void sig_dsp_ScaleOffset_generate(void* signal) {
    struct sig_dsp_ScaleOffset* self = (struct sig_dsp_ScaleOffset*) signal;

    const float scale = self->parameters.scale;
    const float offset = self->parameters.offset;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = in[i] * scale + offset;
    }
}

void sig_dsp_ScaleOffset_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ScaleOffset* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Sine_inputs[] = {
    sig_spec_INPUT(sig_dsp_Sine, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Sine_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Sine, main)
};

const struct sig_spec_Signal sig_dsp_Sine_spec = {
    .name = "sig.dsp.sine",
    .size = sizeof(struct sig_dsp_Sine),
    .inputs = sig_dsp_Sine_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Sine_inputs),
    .outputs = sig_dsp_Sine_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Sine_outputs),
    .generate = sig_dsp_Sine_generate
};

struct sig_dsp_Sine* sig_dsp_Sine_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Sine_spec, status);
}

void sig_dsp_Sine_generate(void* signal) {
    struct sig_dsp_Sine* self = (struct sig_dsp_Sine*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sinf(in[i]);
    }
}

void sig_dsp_Sine_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Sine* self) {
    sig_Signal_destroy(allocator, self);
}


void sig_dsp_BinaryOp_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_BinaryOp_inputs[] = {
    sig_spec_INPUT(sig_dsp_BinaryOp, left, 0.0f),
    sig_spec_INPUT(sig_dsp_BinaryOp, right, 0.0f)
};

// Mul and Div don't scale the left input if the right input is disconnected.
static const struct sig_spec_Port sig_dsp_BinaryOp_scalingInputs[] = {
    sig_spec_INPUT(sig_dsp_BinaryOp, left, 0.0f),
    sig_spec_INPUT(sig_dsp_BinaryOp, right, 1.0f)
};

static const struct sig_spec_Port sig_dsp_BinaryOp_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_BinaryOp, main)
};

const struct sig_spec_Signal sig_dsp_Add_spec = {
    .name = "sig.dsp.add",
    .size = sizeof(struct sig_dsp_BinaryOp),
    .inputs = sig_dsp_BinaryOp_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_inputs),
    .outputs = sig_dsp_BinaryOp_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_outputs),
    .generate = sig_dsp_Add_generate
};

struct sig_dsp_BinaryOp* sig_dsp_Add_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Add_spec, status);
}

void sig_dsp_Add_generate(void* signal) {
    struct sig_dsp_BinaryOp* self = (struct sig_dsp_BinaryOp*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT left = FLOAT_ARRAY(self->inputs.left);
    const float* SIG_RESTRICT right = FLOAT_ARRAY(self->inputs.right);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = left[i] + right[i];
    }
}

void sig_dsp_Add_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self) {
    sig_dsp_BinaryOp_destroy(allocator, self);
}


const struct sig_spec_Signal sig_dsp_Sub_spec = {
    .name = "sig.dsp.sub",
    .size = sizeof(struct sig_dsp_BinaryOp),
    .inputs = sig_dsp_BinaryOp_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_inputs),
    .outputs = sig_dsp_BinaryOp_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_outputs),
    .generate = sig_dsp_Sub_generate
};

struct sig_dsp_BinaryOp* sig_dsp_Sub_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Sub_spec, status);
}

void sig_dsp_Sub_generate(void* signal) {
    struct sig_dsp_BinaryOp* self = (struct sig_dsp_BinaryOp*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT left = FLOAT_ARRAY(self->inputs.left);
    const float* SIG_RESTRICT right = FLOAT_ARRAY(self->inputs.right);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = left[i] - right[i];
    }
}

void sig_dsp_Sub_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self) {
    sig_dsp_BinaryOp_destroy(allocator, self);
}


const struct sig_spec_Signal sig_dsp_Mul_spec = {
    .name = "sig.dsp.mul",
    .size = sizeof(struct sig_dsp_BinaryOp),
    .inputs = sig_dsp_BinaryOp_scalingInputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_scalingInputs),
    .outputs = sig_dsp_BinaryOp_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_outputs),
    .generate = sig_dsp_Mul_generate
};

struct sig_dsp_BinaryOp* sig_dsp_Mul_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Mul_spec, status);
}

void sig_dsp_Mul_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self) {
    sig_dsp_BinaryOp_destroy(allocator, self);
};

void sig_dsp_Mul_generate(void* signal) {
    struct sig_dsp_BinaryOp* self = (struct sig_dsp_BinaryOp*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT left = FLOAT_ARRAY(self->inputs.left);
    const float* SIG_RESTRICT right = FLOAT_ARRAY(self->inputs.right);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = left[i] * right[i];
    }
}


const struct sig_spec_Signal sig_dsp_Div_spec = {
    .name = "sig.dsp.div",
    .size = sizeof(struct sig_dsp_BinaryOp),
    .inputs = sig_dsp_BinaryOp_scalingInputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_scalingInputs),
    .outputs = sig_dsp_BinaryOp_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_BinaryOp_outputs),
    .generate = sig_dsp_Div_generate
};

struct sig_dsp_BinaryOp* sig_dsp_Div_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Div_spec, status);
}

void sig_dsp_Div_generate(void* signal) {
    struct sig_dsp_BinaryOp* self = (struct sig_dsp_BinaryOp*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT left = FLOAT_ARRAY(self->inputs.left);
    const float* SIG_RESTRICT right = FLOAT_ARRAY(self->inputs.right);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = left[i] / right[i];
    }
}

void sig_dsp_Div_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self) {
    sig_dsp_BinaryOp_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Invert_inputs[] = {
    sig_spec_INPUT(sig_dsp_Invert, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Invert_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Invert, main)
};

const struct sig_spec_Signal sig_dsp_Invert_spec = {
    .name = "sig.dsp.invert",
    .size = sizeof(struct sig_dsp_Invert),
    .inputs = sig_dsp_Invert_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Invert_inputs),
    .outputs = sig_dsp_Invert_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Invert_outputs),
    .generate = sig_dsp_Invert_generate
};

struct sig_dsp_Invert* sig_dsp_Invert_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Invert_spec, status);
}

void sig_dsp_Invert_generate(void* signal) {
    struct sig_dsp_Invert* self = (struct sig_dsp_Invert*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = -in[i];
    }
}

void sig_dsp_Invert_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Invert* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Accumulate_inputs[] = {
    sig_spec_INPUT(sig_dsp_Accumulate, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Accumulate, reset, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Accumulate, accumulatorStart, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Accumulate, wrap, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Accumulate, maxValue, 1.0f)
};

static const struct sig_spec_Port sig_dsp_Accumulate_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Accumulate, main)
};

const struct sig_spec_Signal sig_dsp_Accumulate_spec = {
    .name = "sig.dsp.accumulate",
    .size = sizeof(struct sig_dsp_Accumulate),
    .inputs = sig_dsp_Accumulate_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Accumulate_inputs),
    .outputs = sig_dsp_Accumulate_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Accumulate_outputs),
    .reset = sig_dsp_Accumulate_reset,
    .generate = sig_dsp_Accumulate_generate
};

struct sig_dsp_Accumulate* sig_dsp_Accumulate_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Accumulate_spec,
        status);
}

void sig_dsp_Accumulate_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Accumulate* self = (struct sig_dsp_Accumulate*) signal;

    self->accumulator = 0.0f;
    self->previousReset = 0.0f;
    self->hasStarted = false;
}

// TODO: Implement an audio rate version of this signal.
void sig_dsp_Accumulate_generate(void* signal) {
    struct sig_dsp_Accumulate* self =
        (struct sig_dsp_Accumulate*) signal;

    if (!self->hasStarted) {
        self->accumulator = self->parameters.accumulatorStart;
        self->hasStarted = true;
    }

    self->accumulator += FLOAT_ARRAY(self->inputs.source)[0];

    float reset = FLOAT_ARRAY(self->inputs.reset)[0];
    const float wrap = self->parameters.wrap;
    const float maxValue = self->parameters.maxValue;

    // Reset the accumulator if we received a trigger
    // or if we're wrapping and we've gone past the min/max value.
    if (reset > 0.0f && self->previousReset <= 0.0f) {
        self->accumulator = self->parameters.accumulatorStart;
    } else if (wrap > 0.0f) {
        if (self->accumulator > maxValue) {
            self->accumulator = self->parameters.accumulatorStart;
        } else if (self->accumulator < self->parameters.accumulatorStart) {
            self->accumulator = self->parameters.maxValue;
        }
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = self->accumulator;
    }

    self->previousReset = reset;
}

void sig_dsp_Accumulate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Accumulate* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_GatedTimer_inputs[] = {
    sig_spec_INPUT(sig_dsp_GatedTimer, gate, 0.0f),
    sig_spec_INPUT(sig_dsp_GatedTimer, duration, 0.0f),
    sig_spec_INPUT(sig_dsp_GatedTimer, loop, 0.0f)
};

static const struct sig_spec_Port sig_dsp_GatedTimer_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_GatedTimer, main)
};

const struct sig_spec_Signal sig_dsp_GatedTimer_spec = {
    .name = "sig.dsp.gatedTimer",
    .size = sizeof(struct sig_dsp_GatedTimer),
    .inputs = sig_dsp_GatedTimer_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_GatedTimer_inputs),
    .outputs = sig_dsp_GatedTimer_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_GatedTimer_outputs),
    .reset = sig_dsp_GatedTimer_reset,
    .generate = sig_dsp_GatedTimer_generate
};

struct sig_dsp_GatedTimer* sig_dsp_GatedTimer_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_GatedTimer_spec,
        status);
}

void sig_dsp_GatedTimer_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_GatedTimer* self = (struct sig_dsp_GatedTimer*) signal;

    self->timer = 0;
    self->hasFired = false;
    self->prevGate = 0.0f;
}

void sig_dsp_GatedTimer_generate(void* signal) {
    struct sig_dsp_GatedTimer* self =
        (struct sig_dsp_GatedTimer*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT durationIn = FLOAT_ARRAY(self->inputs.duration);
    const float* SIG_RESTRICT gateIn = FLOAT_ARRAY(self->inputs.gate);
    const float* SIG_RESTRICT loopIn = FLOAT_ARRAY(self->inputs.loop);

    uint32_t timer = self->timer;
    bool hasFired = self->hasFired;
    float prevGate = self->prevGate;

    for (size_t i = 0; i < blockSize; i++) {
        float gate = gateIn[i];
        float outputSample = 0.0f;

        if (gate > 0.0f) {
            // Gate is open.
            if (!hasFired ||
                loopIn[i] > 0.0f) {
                timer++;

                const int32_t durationSamps = (int32_t) lroundf(
                    durationIn[i] * sampleRate);
                if ((int32_t) timer >= durationSamps) {
                    // We reached the duration time.
                    outputSample = 1.0f;

                    // Reset the timer counter and note
                    // that we've already fired while
                    // this gate was open.
                    timer = 0;
                    hasFired = true;
                }
            }
        } else if (gate <= 0.0f && prevGate > 0.0f) {
            // Gate just closed. Reset all timer state.
            timer = 0;
            hasFired = false;
        }

        out[i] = outputSample;
        prevGate = gate;
    }

    self->timer = timer;
    self->hasFired = hasFired;
    self->prevGate = prevGate;
}

void sig_dsp_GatedTimer_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_GatedTimer* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_TimedTriggerCounter_inputs[] = {
    sig_spec_INPUT(sig_dsp_TimedTriggerCounter, source, 0.0f),
    sig_spec_INPUT(sig_dsp_TimedTriggerCounter, duration, 0.0f),
    sig_spec_INPUT(sig_dsp_TimedTriggerCounter, count, 0.0f)
};

static const struct sig_spec_Port sig_dsp_TimedTriggerCounter_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_TimedTriggerCounter, main)
};

const struct sig_spec_Signal sig_dsp_TimedTriggerCounter_spec = {
    .name = "sig.dsp.timedTriggerCounter",
    .size = sizeof(struct sig_dsp_TimedTriggerCounter),
    .inputs = sig_dsp_TimedTriggerCounter_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_TimedTriggerCounter_inputs),
    .outputs = sig_dsp_TimedTriggerCounter_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_TimedTriggerCounter_outputs),
    .reset = sig_dsp_TimedTriggerCounter_reset,
    .generate = sig_dsp_TimedTriggerCounter_generate
};

struct sig_dsp_TimedTriggerCounter* sig_dsp_TimedTriggerCounter_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_TimedTriggerCounter_spec, status);
}

void sig_dsp_TimedTriggerCounter_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_TimedTriggerCounter* self =
        (struct sig_dsp_TimedTriggerCounter*) signal;

    self->numTriggers = 0;
    self->timer = 0;
    self->isTimerActive = false;
    self->previousSource = 0.0f;
}

void sig_dsp_TimedTriggerCounter_generate(void* signal) {
    struct sig_dsp_TimedTriggerCounter* self =
        (struct sig_dsp_TimedTriggerCounter*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT sourceIn = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT durationIn = FLOAT_ARRAY(self->inputs.duration);
    const float* SIG_RESTRICT countIn = FLOAT_ARRAY(self->inputs.count);

    int32_t numTriggers = self->numTriggers;
    int32_t timer = self->timer;
    bool isTimerActive = self->isTimerActive;
    float previousSource = self->previousSource;

    for (size_t i = 0; i < blockSize; i++) {
        float source = sourceIn[i];
        float outputSample = 0.0f;

        if (source > 0.0f && previousSource <= 0.0f) {
            // Received the rising edge of a trigger.
            if (!isTimerActive) {
                // It's the first trigger,
                // so start the timer.
                isTimerActive = true;
            }
        }

        if (isTimerActive) {
            // The timer is running.
            if (source <= 0.0f && previousSource > 0.0f) {
                // Received the falling edge of a trigger,
                // so count it.
                numTriggers++;
            }

            timer++;

            const int32_t durSamps = (int32_t) lroundf(durationIn[i] *
                sampleRate);

            if (timer >= durSamps) {
                // Time's up.
                // Fire a trigger if we've the right number of
                // incoming triggers, otherwise just reset.
                if (numTriggers ==
                    (int32_t) countIn[i]) {
                    outputSample = 1.0f;
                }

                isTimerActive = false;
                numTriggers = 0;
                timer = 0;
            }
        }

        previousSource = source;
        out[i] = outputSample;
    }

    self->numTriggers = numTriggers;
    self->timer = timer;
    self->isTimerActive = isTimerActive;
    self->previousSource = previousSource;
}

void sig_dsp_TimedTriggerCounter_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TimedTriggerCounter* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_ToggleGate_inputs[] = {
    sig_spec_INPUT(sig_dsp_ToggleGate, trigger, 0.0f)
};

static const struct sig_spec_Port sig_dsp_ToggleGate_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ToggleGate, main)
};

const struct sig_spec_Signal sig_dsp_ToggleGate_spec = {
    .name = "sig.dsp.toggleGate",
    .size = sizeof(struct sig_dsp_ToggleGate),
    .inputs = sig_dsp_ToggleGate_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ToggleGate_inputs),
    .outputs = sig_dsp_ToggleGate_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ToggleGate_outputs),
    .reset = sig_dsp_ToggleGate_reset,
    .generate = sig_dsp_ToggleGate_generate
};

struct sig_dsp_ToggleGate* sig_dsp_ToggleGate_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_ToggleGate_spec,
        status);
}

void sig_dsp_ToggleGate_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_ToggleGate* self = (struct sig_dsp_ToggleGate*) signal;

    self->isGateOpen = false;
    self->prevTrig = 0.0f;
}

void sig_dsp_ToggleGate_generate(void* signal) {
    struct sig_dsp_ToggleGate* self =
        (struct sig_dsp_ToggleGate*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT trigger = FLOAT_ARRAY(self->inputs.trigger);

    bool isGateOpen = self->isGateOpen;
    float prevTrig = self->prevTrig;

    for (size_t i = 0; i < blockSize; i++) {
        float trig = trigger[i];
        if (trig > 0.0f && prevTrig <= 0.0f) {
            // Received a trigger, toggle the gate.
            isGateOpen = !isGateOpen;
        }

        out[i] = (float) isGateOpen;

        prevTrig = trig;
    }

    self->isGateOpen = isGateOpen;
    self->prevTrig = prevTrig;
}

void sig_dsp_ToggleGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ToggleGate* self) {
    sig_Signal_destroy(allocator, self);
}

void sig_dsp_Oscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_Oscillator_inputs[] = {
    sig_spec_INPUT(sig_dsp_Oscillator, frequency,
        sig_DEFAULT_OSCILLATOR_FREQUENCY),
    sig_spec_INPUT(sig_dsp_Oscillator, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_Oscillator, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_Oscillator, add, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Oscillator_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Oscillator, main),
    sig_spec_OUTPUT(sig_dsp_Oscillator, eoc)
};

const struct sig_spec_Signal sig_dsp_SineOscillator_spec = {
    .name = "sig.dsp.sineOscillator",
    .size = sizeof(struct sig_dsp_Oscillator),
    .inputs = sig_dsp_Oscillator_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Oscillator_inputs),
    .outputs = sig_dsp_Oscillator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Oscillator_outputs),
    .reset = sig_dsp_SineOscillator_reset,
    .generate = sig_dsp_SineOscillator_generate
};

struct sig_dsp_Oscillator* sig_dsp_SineOscillator_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_SineOscillator_spec, status);
}

void sig_dsp_SineOscillator_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_Oscillator* self = (struct sig_dsp_Oscillator*) signal;
    sig_osc_Oscillator_init(&self->state);
}

void sig_dsp_SineOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* self) {
    sig_dsp_Oscillator_destroy(allocator, self);
}

void sig_dsp_SineOscillator_generate(void* signal) {
    struct sig_dsp_Oscillator* self = (struct sig_dsp_Oscillator*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(self->inputs.phaseOffset);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT mainOutput = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT eocOutput = FLOAT_ARRAY(self->outputs.eoc);

    uint32_t phaseAccumulator = self->state.phaseAccumulator;
    float eoc = self->state.eoc;

    for (size_t i = 0; i < blockSize; i++) {
        float modulatedPhase = sig_osc_Oscillator_normalizedPhase(
            phaseAccumulator) + phaseOffset[i];
        modulatedPhase = sig_osc_Oscillator_wrapPhase(modulatedPhase);

        float angularPhase = modulatedPhase * sig_TWOPI;
        float sample = sinf(angularPhase);
        float scaledSample = sample * mul[i] + add[i];

        mainOutput[i] = scaledSample;
        eocOutput[i] = eoc;

        eoc = sig_osc_Oscillator_accumulatePhase(&phaseAccumulator,
            frequency[i], sampleRate);
    }

    self->state.phaseAccumulator = phaseAccumulator;
    self->state.eoc = eoc;
}


static const struct sig_spec_Port sig_dsp_FastLFSineOscillator_inputs[] = {
    sig_spec_INPUT(sig_dsp_FastLFSineOscillator, frequency, 1.0f),
    sig_spec_INPUT(sig_dsp_FastLFSineOscillator, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_FastLFSineOscillator, add, 0.0f)
};

static const struct sig_spec_Port sig_dsp_FastLFSineOscillator_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_FastLFSineOscillator, main)
};

const struct sig_spec_Signal sig_dsp_FastLFSineOscillator_spec = {
    .name = "sig.dsp.fastLFSineOscillator",
    .size = sizeof(struct sig_dsp_FastLFSineOscillator),
    .inputs = sig_dsp_FastLFSineOscillator_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_FastLFSineOscillator_inputs),
    .outputs = sig_dsp_FastLFSineOscillator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_FastLFSineOscillator_outputs),
    .reset = sig_dsp_FastLFSineOscillator_reset,
    .generate = sig_dsp_FastLFSineOscillator_generate
};

struct sig_dsp_FastLFSineOscillator* sig_dsp_FastLFSineOscillator_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_FastLFSineOscillator_spec, status);
}

void sig_dsp_FastLFSineOscillator_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_FastLFSineOscillator* self =
        (struct sig_dsp_FastLFSineOscillator*) signal;
    sig_osc_FastLFSine_init(&self->state, context->audioSettings->sampleRate);
}

void sig_dsp_FastLFSineOscillator_generate(void* signal) {
    struct sig_dsp_FastLFSineOscillator* self =
        (struct sig_dsp_FastLFSineOscillator*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT mainOutput = FLOAT_ARRAY(self->outputs.main);

    struct sig_osc_FastLFSine state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        sig_osc_FastLFSine_setFrequencyFast(&state, frequency[i]);
        sig_osc_FastLFSine_generate(&state);
        float sample = state.sinZ;
        float scaledSample = sample * mul[i] + add[i];
        mainOutput[i] = scaledSample;
    }

    self->state = state;
}

void sig_dsp_FastLFSineOscillator_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_FastLFSineOscillator* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_LFTriangle_inputs[] = {
    sig_spec_INPUT(sig_dsp_Oscillator, frequency, 1.0f),
    sig_spec_INPUT(sig_dsp_Oscillator, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_Oscillator, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_Oscillator, add, 0.0f)
};

const struct sig_spec_Signal sig_dsp_LFTriangle_spec = {
    .name = "sig.dsp.lfTriangle",
    .size = sizeof(struct sig_dsp_Oscillator),
    .inputs = sig_dsp_LFTriangle_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_LFTriangle_inputs),
    .outputs = sig_dsp_Oscillator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Oscillator_outputs),
    .reset = sig_dsp_LFTriangle_reset,
    .generate = sig_dsp_LFTriangle_generate
};

struct sig_dsp_Oscillator* sig_dsp_LFTriangle_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_LFTriangle_spec, status);
}

void sig_dsp_LFTriangle_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Oscillator* self = (struct sig_dsp_Oscillator*) signal;
    sig_osc_Oscillator_init(&self->state);
}

void sig_dsp_LFTriangle_generate(void* signal) {
    struct sig_dsp_Oscillator* self = (struct sig_dsp_Oscillator*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(self->inputs.phaseOffset);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT mainOutput = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT eocOutput = FLOAT_ARRAY(self->outputs.eoc);

    uint32_t phaseAccumulator = self->state.phaseAccumulator;
    float eoc = self->state.eoc;

    for (size_t i = 0; i < blockSize; i++) {
        float modulatedPhase = sig_osc_Oscillator_normalizedPhase(
            phaseAccumulator) + phaseOffset[i];
        modulatedPhase = sig_osc_Oscillator_wrapPhase(modulatedPhase) *
            sig_TWOPI;

        float sample = -1.0f + (2.0f * (modulatedPhase * sig_RECIP_TWOPI));
        sample = 2.0f * (fabsf(sample) - 0.5f); // Rectify and scale/offset
        float scaledSample = sample * mul[i] + add[i];

        mainOutput[i] = scaledSample;
        eocOutput[i] = eoc;
        eoc = sig_osc_Oscillator_accumulatePhase(&phaseAccumulator,
            frequency[i], sampleRate);
    }

    self->state.phaseAccumulator = phaseAccumulator;
    self->state.eoc = eoc;
}

void sig_dsp_LFTriangle_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* self) {
    sig_dsp_Oscillator_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_WavetableOscillator_inputs[] = {
    sig_spec_INPUT(sig_dsp_WavetableOscillator, frequency,
        sig_DEFAULT_OSCILLATOR_FREQUENCY),
    sig_spec_INPUT(sig_dsp_WavetableOscillator, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableOscillator, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_WavetableOscillator, add, 0.0f)
};

static const struct sig_spec_Port sig_dsp_WavetableOscillator_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_WavetableOscillator, main),
    sig_spec_OUTPUT(sig_dsp_WavetableOscillator, eoc)
};

const struct sig_spec_Signal sig_dsp_WavetableOscillator_spec = {
    .name = "sig.dsp.wavetableOscillator",
    .size = sizeof(struct sig_dsp_WavetableOscillator),
    .inputs = sig_dsp_WavetableOscillator_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_WavetableOscillator_inputs),
    .outputs = sig_dsp_WavetableOscillator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_WavetableOscillator_outputs),
    .reset = sig_dsp_WavetableOscillator_reset,
    .generate = sig_dsp_WavetableOscillator_generate
};

struct sig_dsp_WavetableOscillator* sig_dsp_WavetableOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_WavetableOscillator_spec, status);
}

void sig_dsp_WavetableOscillator_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_WavetableOscillator* self =
        (struct sig_dsp_WavetableOscillator*) signal;
    sig_osc_Wavetable_init(&self->state, self->wavetable);
}

void sig_dsp_WavetableOscillator_generate(void* signal) {
    struct sig_dsp_WavetableOscillator* self =
        (struct sig_dsp_WavetableOscillator*) signal;
    if (self->wavetable == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(self->inputs.phaseOffset);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT eocOutput = FLOAT_ARRAY(self->outputs.eoc);
    float* SIG_RESTRICT mainOutput = FLOAT_ARRAY(self->outputs.main);

    // TODO: This has to be assigned because we don't know when
    // it is been updated by the user.
    self->state.wavetable = self->wavetable;

    struct sig_osc_Wavetable state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        float sample = sig_osc_Wavetable_generate(&state,
            frequency[i], phaseOffset[i], sampleRate, &eocOutput[i]);
        float scaledSample = sample * mul[i] + add[i];

        mainOutput[i] = scaledSample;
    }

    self->state = state;
}

void sig_dsp_WavetableOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableOscillator* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_WavetableBankOscillator_inputs[] = {
    sig_spec_INPUT(sig_dsp_WavetableBankOscillator, frequency,
        sig_DEFAULT_OSCILLATOR_FREQUENCY),
    sig_spec_INPUT(sig_dsp_WavetableBankOscillator, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankOscillator, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankOscillator, add, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankOscillator, tableIndex, 0.0f)
};

static const struct sig_spec_Port sig_dsp_WavetableBankOscillator_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_WavetableBankOscillator, main),
    sig_spec_OUTPUT(sig_dsp_WavetableBankOscillator, eoc)
};

const struct sig_spec_Signal sig_dsp_WavetableBankOscillator_spec = {
    .name = "sig.dsp.wavetableBankOscillator",
    .size = sizeof(struct sig_dsp_WavetableBankOscillator),
    .inputs = sig_dsp_WavetableBankOscillator_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_WavetableBankOscillator_inputs),
    .outputs = sig_dsp_WavetableBankOscillator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_WavetableBankOscillator_outputs),
    .reset = sig_dsp_WavetableBankOscillator_reset,
    .generate = sig_dsp_WavetableBankOscillator_generate
};

struct sig_dsp_WavetableBankOscillator* sig_dsp_WavetableBankOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_WavetableBankOscillator_spec, status);
}

void sig_dsp_WavetableBankOscillator_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_WavetableBankOscillator* self =
        (struct sig_dsp_WavetableBankOscillator*) signal;
    sig_osc_WavetableBank_init(&self->state, self->wavetables);
}

extern inline void sig_dsp_WavetableBankOscillator_generate(
    void* signal) {
    struct sig_dsp_WavetableBankOscillator* self =
        (struct sig_dsp_WavetableBankOscillator*) signal;
    if (self->wavetables == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    self->state.wavetables = self->wavetables;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(self->inputs.phaseOffset);
    const float* SIG_RESTRICT tableIndex = FLOAT_ARRAY(self->inputs.tableIndex);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT eocOutput = FLOAT_ARRAY(self->outputs.eoc);
    float* SIG_RESTRICT mainOutput = FLOAT_ARRAY(self->outputs.main);

    struct sig_osc_WavetableBank state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        float sample = sig_osc_WavetableBank_generate(&state,
            frequency[i], phaseOffset[i], tableIndex[i], sampleRate,
            &eocOutput[i]);
        float scaledSample = sample * mul[i] + add[i];

        mainOutput[i] = scaledSample;
    }

    self->state = state;
}

void sig_dsp_WavetableBankOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableBankOscillator* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port
    sig_dsp_AdditiveWavetableBankOscillator_inputs[] = {
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankOscillator, frequency,
        sig_DEFAULT_OSCILLATOR_FREQUENCY),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankOscillator, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankOscillator, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankOscillator, add, 0.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankOscillator, tableIndex, 0.0f)
};

static const struct sig_spec_Port
    sig_dsp_AdditiveWavetableBankOscillator_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_AdditiveWavetableBankOscillator, main),
    sig_spec_OUTPUT(sig_dsp_AdditiveWavetableBankOscillator, eoc)
};

const struct sig_spec_Signal sig_dsp_AdditiveWavetableBankOscillator_spec = {
    .name = "sig.dsp.additiveWavetableBankOscillator",
    .size = sizeof(struct sig_dsp_AdditiveWavetableBankOscillator),
    .inputs = sig_dsp_AdditiveWavetableBankOscillator_inputs,
    .numInputs = sig_spec_NUM_PORTS(
        sig_dsp_AdditiveWavetableBankOscillator_inputs),
    .outputs = sig_dsp_AdditiveWavetableBankOscillator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(
        sig_dsp_AdditiveWavetableBankOscillator_outputs),
    .reset = sig_dsp_AdditiveWavetableBankOscillator_reset,
    .generate = sig_dsp_AdditiveWavetableBankOscillator_generate
};

struct sig_dsp_AdditiveWavetableBankOscillator*
    sig_dsp_AdditiveWavetableBankOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_AdditiveWavetableBankOscillator_spec, status);
}

void sig_dsp_AdditiveWavetableBankOscillator_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_AdditiveWavetableBankOscillator* self =
        (struct sig_dsp_AdditiveWavetableBankOscillator*) signal;
    sig_osc_AdditiveWavetableBank_init(&self->state, self->wavetables);
}

extern inline void sig_dsp_AdditiveWavetableBankOscillator_generate(
    void* signal) {
    struct sig_dsp_AdditiveWavetableBankOscillator* self =
        (struct sig_dsp_AdditiveWavetableBankOscillator*) signal;
    if (self->wavetables == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(self->inputs.phaseOffset);
    const float* SIG_RESTRICT tableIndex = FLOAT_ARRAY(self->inputs.tableIndex);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT eocOutput = FLOAT_ARRAY(self->outputs.eoc);
    float* SIG_RESTRICT mainOutput = FLOAT_ARRAY(self->outputs.main);

    // Read the wavetables on every block. They are assigned after construction.
    self->state.wavetables = self->wavetables;

    struct sig_osc_AdditiveWavetableBank state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        float sample = sig_osc_AdditiveWavetableBank_generate(&state,
            frequency[i], phaseOffset[i], tableIndex[i], sampleRate,
            &eocOutput[i]);
        mainOutput[i] = sample * mul[i] + add[i];
    }

    self->state = state;
}

void sig_dsp_AdditiveWavetableBankOscillator_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_AdditiveWavetableBankOscillator* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_Phasor_inputs[] = {
    sig_spec_INPUT(sig_dsp_Phasor, frequency, 1.0f)
};

static const struct sig_spec_Port sig_dsp_Phasor_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Phasor, main)
};

const struct sig_spec_Signal sig_dsp_Phasor_spec = {
    .name = "sig.dsp.phasor",
    .size = sizeof(struct sig_dsp_Phasor),
    .inputs = sig_dsp_Phasor_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Phasor_inputs),
    .outputs = sig_dsp_Phasor_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Phasor_outputs),
    .reset = sig_dsp_Phasor_reset,
    .generate = sig_dsp_Phasor_generate
};

struct sig_dsp_Phasor* sig_dsp_Phasor_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Phasor_spec, status);
}

void sig_dsp_Phasor_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Phasor* self = (struct sig_dsp_Phasor*) signal;
    sig_osc_Oscillator_init(&self->state);
}

void sig_dsp_Phasor_generate(void* signal) {
    struct sig_dsp_Phasor* self = (struct sig_dsp_Phasor*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    uint32_t phaseAccumulator = self->state.phaseAccumulator;

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_osc_Oscillator_normalizedPhase(phaseAccumulator);
        sig_osc_Oscillator_accumulatePhase(&phaseAccumulator, frequency[i],
            sampleRate);
    }

    self->state.phaseAccumulator = phaseAccumulator;
}

void sig_dsp_Phasor_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Phasor* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_RatioPhasor_inputs[] = {
    sig_spec_INPUT(sig_dsp_RatioPhasor, reference, 0.0f),
    sig_spec_INPUT(sig_dsp_RatioPhasor, numerator, 1.0f),
    sig_spec_INPUT(sig_dsp_RatioPhasor, denominator, 1.0f),
    sig_spec_INPUT(sig_dsp_RatioPhasor, octaves, 0.0f),
    sig_spec_PARAMETER(sig_dsp_RatioPhasor, glide, 0.0f),
    sig_spec_PARAMETER(sig_dsp_RatioPhasor, maxFrequency, FLT_MAX)
};

static const struct sig_spec_Port sig_dsp_RatioPhasor_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_RatioPhasor, main)
};

const struct sig_spec_Signal sig_dsp_RatioPhasor_spec = {
    .name = "sig.dsp.ratioPhasor",
    .size = sizeof(struct sig_dsp_RatioPhasor),
    .inputs = sig_dsp_RatioPhasor_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_RatioPhasor_inputs),
    .outputs = sig_dsp_RatioPhasor_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_RatioPhasor_outputs),
    .reset = sig_dsp_RatioPhasor_reset,
    .generate = sig_dsp_RatioPhasor_generate
};

struct sig_dsp_RatioPhasor* sig_dsp_RatioPhasor_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_RatioPhasor_spec, status);
}

void sig_dsp_RatioPhasor_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_RatioPhasor* self = (struct sig_dsp_RatioPhasor*) signal;
    sig_osc_RatioPhasor_init(&self->state);
    sig_osc_RatioPhasor_calculateCoefficient(&self->state,
        self->parameters.glide, context->audioSettings->sampleRate);
    sig_osc_RatioPhasor_setMaxFrequency(&self->state,
        self->parameters.maxFrequency, context->audioSettings->sampleRate);
    self->previousGlide = self->parameters.glide;
    self->previousMaxFrequency = self->parameters.maxFrequency;
}

void sig_dsp_RatioPhasor_generate(void* signal) {
    struct sig_dsp_RatioPhasor* self = (struct sig_dsp_RatioPhasor*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float glide = self->parameters.glide;
    const float maxFrequency = self->parameters.maxFrequency;
    const float* SIG_RESTRICT reference = FLOAT_ARRAY(self->inputs.reference);
    const float* SIG_RESTRICT numerator = FLOAT_ARRAY(self->inputs.numerator);
    const float* SIG_RESTRICT denominator = FLOAT_ARRAY(
        self->inputs.denominator);
    const float* SIG_RESTRICT octaves = FLOAT_ARRAY(self->inputs.octaves);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    if (glide != self->previousGlide) {
        sig_osc_RatioPhasor_calculateCoefficient(&self->state, glide,
            sampleRate);
        self->previousGlide = glide;
    }

    if (maxFrequency != self->previousMaxFrequency) {
        sig_osc_RatioPhasor_setMaxFrequency(&self->state, maxFrequency,
            sampleRate);
        self->previousMaxFrequency = maxFrequency;
    }

    struct sig_osc_RatioPhasor state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_osc_RatioPhasor_generate(&state, reference[i],
            numerator[i], denominator[i], octaves[i]);
    }

    self->state = state;
}

void sig_dsp_RatioPhasor_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_RatioPhasor* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_WavetableReader_inputs[] = {
    sig_spec_INPUT(sig_dsp_WavetableReader, phase, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableReader, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableReader, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_WavetableReader, add, 0.0f)
};

static const struct sig_spec_Port sig_dsp_WavetableReader_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_WavetableReader, main)
};

const struct sig_spec_Signal sig_dsp_WavetableReader_spec = {
    .name = "sig.dsp.wavetableReader",
    .size = sizeof(struct sig_dsp_WavetableReader),
    .inputs = sig_dsp_WavetableReader_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_WavetableReader_inputs),
    .outputs = sig_dsp_WavetableReader_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_WavetableReader_outputs),
    .generate = sig_dsp_WavetableReader_generate
};

struct sig_dsp_WavetableReader* sig_dsp_WavetableReader_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_WavetableReader_spec, status);
}

void sig_dsp_WavetableReader_generate(void* signal) {
    struct sig_dsp_WavetableReader* self =
        (struct sig_dsp_WavetableReader*) signal;
    if (self->wavetable == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    struct sig_Buffer* wavetable = self->wavetable;
    const float* SIG_RESTRICT phase = FLOAT_ARRAY(self->inputs.phase);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(
        self->inputs.phaseOffset);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        float readPhase = sig_osc_Oscillator_wrapPhase(
            phase[i] + phaseOffset[i]);
        out[i] = sig_Buffer_readLinearAtPhase(wavetable, readPhase) * mul[i] +
            add[i];
    }
}

void sig_dsp_WavetableReader_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableReader* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_WavetableBankReader_inputs[] = {
    sig_spec_INPUT(sig_dsp_WavetableBankReader, phase, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankReader, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankReader, tableIndex, 0.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankReader, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_WavetableBankReader, add, 0.0f)
};

static const struct sig_spec_Port sig_dsp_WavetableBankReader_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_WavetableBankReader, main)
};

const struct sig_spec_Signal sig_dsp_WavetableBankReader_spec = {
    .name = "sig.dsp.wavetableBankReader",
    .size = sizeof(struct sig_dsp_WavetableBankReader),
    .inputs = sig_dsp_WavetableBankReader_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_WavetableBankReader_inputs),
    .outputs = sig_dsp_WavetableBankReader_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_WavetableBankReader_outputs),
    .generate = sig_dsp_WavetableBankReader_generate
};

struct sig_dsp_WavetableBankReader* sig_dsp_WavetableBankReader_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_WavetableBankReader_spec, status);
}

void sig_dsp_WavetableBankReader_generate(void* signal) {
    struct sig_dsp_WavetableBankReader* self =
        (struct sig_dsp_WavetableBankReader*) signal;
    if (self->wavetables == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    struct sig_WavetableBank* wavetables = self->wavetables;
    const float numTables = (float) wavetables->length;
    const float* SIG_RESTRICT phase = FLOAT_ARRAY(self->inputs.phase);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(
        self->inputs.phaseOffset);
    const float* SIG_RESTRICT tableIndex = FLOAT_ARRAY(
        self->inputs.tableIndex);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        float readPhase = sig_osc_Oscillator_wrapPhase(
            phase[i] + phaseOffset[i]);
        float sample = sig_WavetableBank_readLinearAtPhase(wavetables,
            tableIndex[i] * numTables, readPhase);
        out[i] = sample * mul[i] + add[i];
    }
}

void sig_dsp_WavetableBankReader_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableBankReader* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port
    sig_dsp_AdditiveWavetableBankReader_inputs[] = {
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankReader, phase, 0.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankReader, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankReader, tableIndex, 0.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankReader, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_AdditiveWavetableBankReader, add, 0.0f),
    sig_spec_PARAMETER(sig_dsp_AdditiveWavetableBankReader, peakRelease, 0.0f)
};

static const struct sig_spec_Port
    sig_dsp_AdditiveWavetableBankReader_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_AdditiveWavetableBankReader, main)
};

const struct sig_spec_Signal sig_dsp_AdditiveWavetableBankReader_spec = {
    .name = "sig.dsp.additiveWavetableBankReader",
    .size = sizeof(struct sig_dsp_AdditiveWavetableBankReader),
    .inputs = sig_dsp_AdditiveWavetableBankReader_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_AdditiveWavetableBankReader_inputs),
    .outputs = sig_dsp_AdditiveWavetableBankReader_outputs,
    .numOutputs = sig_spec_NUM_PORTS(
        sig_dsp_AdditiveWavetableBankReader_outputs),
    .reset = sig_dsp_AdditiveWavetableBankReader_reset,
    .generate = sig_dsp_AdditiveWavetableBankReader_generate
};

struct sig_dsp_AdditiveWavetableBankReader*
    sig_dsp_AdditiveWavetableBankReader_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_AdditiveWavetableBankReader_spec, status);
}

void sig_dsp_AdditiveWavetableBankReader_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_AdditiveWavetableBankReader* self =
        (struct sig_dsp_AdditiveWavetableBankReader*) signal;
    sig_osc_AdditiveWavetableBank_init(&self->state, self->wavetables);
    sig_osc_PeakFrequency_init(&self->peakFrequency);
    self->previousPeakRelease = 0.0f;
    self->levelFrequency = 0.0f;
}

void sig_dsp_AdditiveWavetableBankReader_generate(void* signal) {
    struct sig_dsp_AdditiveWavetableBankReader* self =
        (struct sig_dsp_AdditiveWavetableBankReader*) signal;
    if (self->wavetables == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float peakRelease = self->parameters.peakRelease;
    const float* SIG_RESTRICT phase = FLOAT_ARRAY(self->inputs.phase);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(
        self->inputs.phaseOffset);
    const float* SIG_RESTRICT tableIndex = FLOAT_ARRAY(
        self->inputs.tableIndex);
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    if (peakRelease != self->previousPeakRelease) {
        sig_osc_PeakFrequency_calculateCoefficient(&self->peakFrequency,
            peakRelease, sampleRate);
        self->previousPeakRelease = peakRelease;
    }

    // Read the wavetables on every block. They are assigned after construction.
    struct sig_osc_AdditiveWavetableBank state = self->state;
    state.wavetables = self->wavetables;
    struct sig_osc_PeakFrequency peakFrequency = self->peakFrequency;
    float levelFrequency = self->levelFrequency;

    for (size_t i = 0; i < blockSize; i++) {
        float readPhase = sig_osc_Oscillator_wrapPhase(
            phase[i] + phaseOffset[i]);
        float peak = sig_osc_PeakFrequency_generate(&peakFrequency,
            readPhase, sampleRate);
        if (peak > levelFrequency * 1.01f || peak < levelFrequency * 0.99f) {
            levelFrequency = peak;
        }

        float sample = sig_osc_AdditiveWavetableBank_readAtPhase(&state,
            levelFrequency, readPhase, tableIndex[i]);
        out[i] = sample * mul[i] + add[i];
    }

    self->state = state;
    self->peakFrequency = peakFrequency;
    self->levelFrequency = levelFrequency;
}

void sig_dsp_AdditiveWavetableBankReader_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_AdditiveWavetableBankReader* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Smooth_inputs[] = {
    sig_spec_INPUT(sig_dsp_Smooth, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Smooth, time, 0.01f)
};

static const struct sig_spec_Port sig_dsp_Smooth_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Smooth, main)
};

const struct sig_spec_Signal sig_dsp_Smooth_spec = {
    .name = "sig.dsp.smooth",
    .size = sizeof(struct sig_dsp_Smooth),
    .inputs = sig_dsp_Smooth_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Smooth_inputs),
    .outputs = sig_dsp_Smooth_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Smooth_outputs),
    .reset = sig_dsp_Smooth_reset,
    .generate = sig_dsp_Smooth_generate
};

void sig_dsp_Smooth_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Smooth* self = (struct sig_dsp_Smooth*) signal;

    self->a1 = 0.0f;
    self->previousTime = -1.0f;
    self->previousSample = 0.0f;
}

struct sig_dsp_Smooth* sig_dsp_Smooth_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Smooth_spec, status);
}

void sig_dsp_Smooth_generate(void* signal) {
    struct sig_dsp_Smooth* self = (struct sig_dsp_Smooth*) signal;

    float previousSample = self->previousSample;
    float a1 = self->a1;
    float time = self->parameters.time;

    if (self->previousTime != time) {
        self->a1 = a1 = sig_filter_smooth_calculateCoefficient(time,
            self->signal.audioSettings->sampleRate);
        self->previousTime = time;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = previousSample =
            sig_filter_onepole(
                in[i], previousSample, a1);
    }

    self->previousSample = previousSample;
}

void sig_dsp_Smooth_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Smooth* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_DCBlock_inputs[] = {
    sig_spec_INPUT(sig_dsp_DCBlock, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_DCBlock, frequency, 2.0f)
};

static const struct sig_spec_Port sig_dsp_DCBlock_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_DCBlock, main)
};

const struct sig_spec_Signal sig_dsp_DCBlock_spec = {
    .name = "sig.dsp.dcBlock",
    .size = sizeof(struct sig_dsp_DCBlock),
    .inputs = sig_dsp_DCBlock_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_DCBlock_inputs),
    .outputs = sig_dsp_DCBlock_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_DCBlock_outputs),
    .reset = sig_dsp_DCBlock_reset,
    .generate = sig_dsp_DCBlock_generate
};

void sig_dsp_DCBlock_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_DCBlock* self = (struct sig_dsp_DCBlock*) signal;

    self->previousFrequency = 0.0f;
    sig_filter_DCBlock_init(&self->state, self->parameters.frequency,
        context->audioSettings->sampleRate);
}

struct sig_dsp_DCBlock* sig_dsp_DCBlock_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_DCBlock_spec, status);
}

void sig_dsp_DCBlock_generate(void* signal) {
    struct sig_dsp_DCBlock* self = (struct sig_dsp_DCBlock*) signal;

    if (self->parameters.frequency != self->previousFrequency) {
        self->state.r = sig_filter_dcBlock_calculateCoefficient(
            self->parameters.frequency,
            self->signal.audioSettings->sampleRate);
        self->previousFrequency = self->parameters.frequency;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    struct sig_filter_DCBlock state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_filter_DCBlock_generate(&state, in[i]);
    }

    self->state = state;
}

void sig_dsp_DCBlock_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DCBlock* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_OnePole_inputs[] = {
    sig_spec_INPUT(sig_dsp_OnePole, source, 0.0f),
    sig_spec_INPUT(sig_dsp_OnePole, frequency, sig_DEFAULT_FILTER_FREQUENCY)
};

static const struct sig_spec_Port sig_dsp_OnePole_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_OnePole, main)
};

const struct sig_spec_Signal sig_dsp_OnePoleLowPass_spec = {
    .name = "sig.dsp.onePoleLowPass",
    .size = sizeof(struct sig_dsp_OnePole),
    .inputs = sig_dsp_OnePole_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_OnePole_inputs),
    .outputs = sig_dsp_OnePole_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_OnePole_outputs),
    .reset = sig_dsp_OnePoleLowPass_reset,
    .generate = sig_dsp_OnePoleLowPass_generate
};

struct sig_dsp_OnePole* sig_dsp_OnePoleLowPass_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_OnePoleLowPass_spec, status);
}

void sig_dsp_OnePoleLowPass_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_OnePole* self = (struct sig_dsp_OnePole*) signal;
    self->a1 = 0.0f;
    self->previousFrequency = -1.0f;
    self->previousLow = 0.0f;
}

void sig_dsp_OnePoleLowPass_generate(void* signal) {
    struct sig_dsp_OnePole* self = (struct sig_dsp_OnePole*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);

    float a1 = self->a1;
    float previousFrequency = self->previousFrequency;
    float previousLow = self->previousLow;

    for (size_t i = 0; i < blockSize; i++) {
        if (frequency[i] != previousFrequency) {
            previousFrequency = frequency[i];
            a1 = sig_filter_onepole_calculateCoefficient(previousFrequency,
                sampleRate);
        }

        previousLow = sig_filter_onepole(source[i], previousLow, a1);
        out[i] = previousLow;
    }

    self->a1 = a1;
    self->previousFrequency = previousFrequency;
    self->previousLow = previousLow;
}

void sig_dsp_OnePoleLowPass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_OnePole* self) {
    sig_Signal_destroy(allocator, self);
}


const struct sig_spec_Signal sig_dsp_OnePoleHighPass_spec = {
    .name = "sig.dsp.onePoleHighPass",
    .size = sizeof(struct sig_dsp_OnePole),
    .inputs = sig_dsp_OnePole_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_OnePole_inputs),
    .outputs = sig_dsp_OnePole_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_OnePole_outputs),
    .reset = sig_dsp_OnePoleHighPass_reset,
    .generate = sig_dsp_OnePoleHighPass_generate
};

struct sig_dsp_OnePole* sig_dsp_OnePoleHighPass_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_OnePoleHighPass_spec, status);
}

void sig_dsp_OnePoleHighPass_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_OnePole* self = (struct sig_dsp_OnePole*) signal;
    self->a1 = 0.0f;
    self->previousFrequency = -1.0f;
    self->previousLow = 0.0f;
}

void sig_dsp_OnePoleHighPass_generate(void* signal) {
    struct sig_dsp_OnePole* self = (struct sig_dsp_OnePole*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);

    float a1 = self->a1;
    float previousFrequency = self->previousFrequency;
    float previousLow = self->previousLow;

    for (size_t i = 0; i < blockSize; i++) {
        if (frequency[i] != previousFrequency) {
            previousFrequency = frequency[i];
            a1 = sig_filter_onepole_calculateCoefficient(previousFrequency,
                sampleRate);
        }

        out[i] = sig_filter_onepole_highPass(source[i], previousLow, a1);
        previousLow = sig_filter_onepole(source[i], previousLow, a1);
    }

    self->a1 = a1;
    self->previousFrequency = previousFrequency;
    self->previousLow = previousLow;
}

void sig_dsp_OnePoleHighPass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_OnePole* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_EMA_inputs[] = {
    sig_spec_INPUT(sig_dsp_EMA, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_EMA, alpha, 0.1f)
};

static const struct sig_spec_Port sig_dsp_EMA_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_EMA, main)
};

const struct sig_spec_Signal sig_dsp_EMA_spec = {
    .name = "sig.dsp.ema",
    .size = sizeof(struct sig_dsp_EMA),
    .inputs = sig_dsp_EMA_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_EMA_inputs),
    .outputs = sig_dsp_EMA_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_EMA_outputs),
    .reset = sig_dsp_EMA_reset,
    .generate = sig_dsp_EMA_generate
};

void sig_dsp_EMA_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_EMA* self = (struct sig_dsp_EMA*) signal;

    self->previousSample = 0.0f;
}

struct sig_dsp_EMA* sig_dsp_EMA_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_EMA_spec, status);
}
void sig_dsp_EMA_generate(void* signal) {
    struct sig_dsp_EMA* self = (struct sig_dsp_EMA*) signal;
    float previousSample = self->previousSample;
    const float alpha = self->parameters.alpha;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        float sample = sig_filter_ema(in[i], previousSample, alpha);
        out[i] = sample;
        previousSample = sample;
    }

    self->previousSample = previousSample;
}

void sig_dsp_EMA_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_EMA* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Tanh_inputs[] = {
    sig_spec_INPUT(sig_dsp_Tanh, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Tanh_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Tanh, main)
};

const struct sig_spec_Signal sig_dsp_Tanh_spec = {
    .name = "sig.dsp.tanh",
    .size = sizeof(struct sig_dsp_Tanh),
    .inputs = sig_dsp_Tanh_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Tanh_inputs),
    .outputs = sig_dsp_Tanh_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Tanh_outputs),
    .generate = sig_dsp_Tanh_generate
};

struct sig_dsp_Tanh* sig_dsp_Tanh_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Tanh_spec, status);
}

void sig_dsp_Tanh_generate(void* signal) {
    struct sig_dsp_Tanh* self = (struct sig_dsp_Tanh*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = tanhf(in[i]);
    }
}

void sig_dsp_Tanh_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Tanh* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_SoftClip_inputs[] = {
    sig_spec_INPUT(sig_dsp_SoftClip, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_SoftClip, threshold, 0.8f)
};

static const struct sig_spec_Port sig_dsp_SoftClip_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_SoftClip, main)
};

const struct sig_spec_Signal sig_dsp_SoftClip_spec = {
    .name = "sig.dsp.softClip",
    .size = sizeof(struct sig_dsp_SoftClip),
    .inputs = sig_dsp_SoftClip_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_SoftClip_inputs),
    .outputs = sig_dsp_SoftClip_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_SoftClip_outputs),
    .generate = sig_dsp_SoftClip_generate
};

struct sig_dsp_SoftClip* sig_dsp_SoftClip_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_SoftClip_spec, status);
}

struct sig_dsp_SoftClip* sig_dsp_SoftClip_newOversampled(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    struct sig_Status* status) {
    struct sig_dsp_SoftClip* self = sig_Signal_new(allocator, context,
        &sig_dsp_SoftClip_spec, status);
    if (self == NULL) {
        return NULL;
    }

    self->oversampler = sig_filter_Oversampler_new(allocator, design, factor,
        context->audioSettings->blockSize, status);
    if (self->oversampler == NULL) {
        sig_dsp_SoftClip_destroy(allocator, self);
        return NULL;
    }

    return self;
}

static inline void sig_dsp_SoftClip_generateOversampled(
    struct sig_dsp_SoftClip* self) {
    const float threshold = self->parameters.threshold;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    struct sig_filter_Oversampler* oversampler = self->oversampler;
    const size_t oversampledBlockSize = blockSize *
        oversampler->upsampler->factor;
    float* SIG_RESTRICT block = FLOAT_ARRAY(oversampler->block);

    sig_filter_Upsampler_generate(oversampler->upsampler, self->inputs.source,
        blockSize, oversampler->block, NULL);
    for (size_t i = 0; i < oversampledBlockSize; i++) {
        block[i] = sig_shape_softClip(block[i], threshold);
    }
    sig_filter_Downsampler_generate(oversampler->downsampler,
        oversampler->block, blockSize, self->outputs.main, NULL);
}

void sig_dsp_SoftClip_generate(void* signal) {
    struct sig_dsp_SoftClip* self = (struct sig_dsp_SoftClip*) signal;
    if (self->oversampler != NULL) {
        sig_dsp_SoftClip_generateOversampled(self);
        return;
    }

    const float threshold = self->parameters.threshold;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_shape_softClip(in[i], threshold);
    }
}

void sig_dsp_SoftClip_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SoftClip* self) {
    if (self->oversampler != NULL) {
        sig_filter_Oversampler_destroy(allocator, self->oversampler);
    }

    sig_Signal_destroy(allocator, self);
}


// Returns the ratio between the two contexts' block sizes and sample rates.
// Returns 0 if they don't have the same ratio, or if it isn't 2, 4, 8, or 16.
static inline uint8_t sig_dsp_oversamplingFactor(
    struct sig_SignalContext* context,
    struct sig_SignalContext* oversampledContext) {
    const struct sig_AudioSettings* base = context->audioSettings;
    const struct sig_AudioSettings* oversampled =
        oversampledContext->audioSettings;

    for (uint8_t factor = 2; factor <= 16; factor *= 2) {
        if (oversampled->blockSize == base->blockSize * factor &&
            oversampled->sampleRate == base->sampleRate * (float) factor) {
            return factor;
        }
    }

    return 0;
}

static const struct sig_spec_Port sig_dsp_Upsample_inputs[] = {
    sig_spec_INPUT(sig_dsp_Upsample, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Upsample_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Upsample, main)
};

const struct sig_spec_Signal sig_dsp_Upsample_spec = {
    .name = "sig.dsp.upsample",
    .size = sizeof(struct sig_dsp_Upsample),
    .inputs = sig_dsp_Upsample_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Upsample_inputs),
    .outputs = sig_dsp_Upsample_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Upsample_outputs),
    .generate = sig_dsp_Upsample_generate
};

struct sig_dsp_Upsample* sig_dsp_Upsample_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_SignalContext* oversampledContext,
    const struct sig_filter_OversamplingDesign* design,
    struct sig_Status* status) {
    const uint8_t factor = sig_dsp_oversamplingFactor(context,
        oversampledContext);
    if (factor == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_dsp_Upsample* self = sig_Signal_new(allocator,
        oversampledContext, &sig_dsp_Upsample_spec, status);
    if (self == NULL) {
        return NULL;
    }

    sig_CONNECT_TO_SILENCE(self, source, context);
    self->upsampler = sig_filter_Upsampler_new(allocator, design, factor,
        context->audioSettings->blockSize, status);
    if (self->upsampler == NULL) {
        sig_dsp_Upsample_destroy(allocator, self);
        return NULL;
    }

    return self;
}

void sig_dsp_Upsample_generate(void* signal) {
    struct sig_dsp_Upsample* self = (struct sig_dsp_Upsample*) signal;
    if (self->upsampler == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t sourceBlockSize = self->signal.audioSettings->blockSize /
        self->upsampler->factor;
    sig_filter_Upsampler_generate(self->upsampler, self->inputs.source,
        sourceBlockSize, self->outputs.main, NULL);
}

void sig_dsp_Upsample_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Upsample* self) {
    if (self->upsampler != NULL) {
        sig_filter_Upsampler_destroy(allocator, self->upsampler);
    }

    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Downsample_inputs[] = {
    sig_spec_INPUT(sig_dsp_Downsample, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Downsample_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Downsample, main)
};

const struct sig_spec_Signal sig_dsp_Downsample_spec = {
    .name = "sig.dsp.downsample",
    .size = sizeof(struct sig_dsp_Downsample),
    .inputs = sig_dsp_Downsample_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Downsample_inputs),
    .outputs = sig_dsp_Downsample_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Downsample_outputs),
    .generate = sig_dsp_Downsample_generate
};

struct sig_dsp_Downsample* sig_dsp_Downsample_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_SignalContext* oversampledContext,
    const struct sig_filter_OversamplingDesign* design,
    struct sig_Status* status) {
    const uint8_t factor = sig_dsp_oversamplingFactor(context,
        oversampledContext);
    if (factor == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_dsp_Downsample* self = sig_Signal_new(allocator,
        context, &sig_dsp_Downsample_spec, status);
    if (self == NULL) {
        return NULL;
    }

    sig_CONNECT_TO_SILENCE(self, source, oversampledContext);
    self->downsampler = sig_filter_Downsampler_new(allocator, design, factor,
        context->audioSettings->blockSize, status);
    if (self->downsampler == NULL) {
        sig_dsp_Downsample_destroy(allocator, self);
        return NULL;
    }

    return self;
}

void sig_dsp_Downsample_generate(void* signal) {
    struct sig_dsp_Downsample* self = (struct sig_dsp_Downsample*) signal;
    if (self->downsampler == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    sig_filter_Downsampler_generate(self->downsampler, self->inputs.source,
        self->signal.audioSettings->blockSize, self->outputs.main, NULL);
}

void sig_dsp_Downsample_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Downsample* self) {
    if (self->downsampler != NULL) {
        sig_filter_Downsampler_destroy(allocator, self->downsampler);
    }

    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Dust_inputs[] = {
    sig_spec_INPUT(sig_dsp_Dust, density, 1.0f),
    sig_spec_PARAMETER(sig_dsp_Dust, bipolar, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Dust_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Dust, main)
};

const struct sig_spec_Signal sig_dsp_Dust_spec = {
    .name = "sig.dsp.dust",
    .size = sizeof(struct sig_dsp_Dust),
    .inputs = sig_dsp_Dust_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Dust_inputs),
    .outputs = sig_dsp_Dust_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Dust_outputs),
    .reset = sig_dsp_Dust_reset,
    .generate = sig_dsp_Dust_generate
};

void sig_dsp_Dust_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Dust* self = (struct sig_dsp_Dust*) signal;

    self->sampleDuration = 1.0 / context->audioSettings->sampleRate;
    self->previousDensity = 0.0;
    self->threshold = 0.0;
}

struct sig_dsp_Dust* sig_dsp_Dust_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Dust_spec, status);
}

void sig_dsp_Dust_generate(void* signal) {
    struct sig_dsp_Dust* self = (struct sig_dsp_Dust*) signal;

    const float range = self->parameters.bipolar > 0.0f ? 2.0f : 1.0f;
    const float min = self->parameters.bipolar > 0.0f ? -1.0f : 0.0f;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT densityIn = FLOAT_ARRAY(self->inputs.density);

    float previousDensity = self->previousDensity;
    float threshold = self->threshold;
    float scale = self->scale;

    for (size_t i = 0; i < blockSize; i++) {
        float density = densityIn[i];

        if (density != previousDensity) {
            previousDensity = density;
            threshold = density * self->sampleDuration;
            scale = threshold > 0.0f ? 1.0f / threshold : 0.0f;
        }

        float rand = sig_randf();
        float val = rand < threshold ?
            rand * (scale * range) + min : 0.0f;
        out[i] = val;
    }

    self->previousDensity = previousDensity;
    self->threshold = threshold;
    self->scale = scale;
}

void sig_dsp_Dust_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Dust* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_TimedGate_inputs[] = {
    sig_spec_INPUT(sig_dsp_TimedGate, trigger, 0.0f),
    sig_spec_INPUT(sig_dsp_TimedGate, duration, 0.0f),
    sig_spec_PARAMETER(sig_dsp_TimedGate, resetOnTrigger, 0.0f),
    sig_spec_PARAMETER(sig_dsp_TimedGate, bipolar, 0.0f)
};

static const struct sig_spec_Port sig_dsp_TimedGate_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_TimedGate, main)
};

const struct sig_spec_Signal sig_dsp_TimedGate_spec = {
    .name = "sig.dsp.timedGate",
    .size = sizeof(struct sig_dsp_TimedGate),
    .inputs = sig_dsp_TimedGate_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_TimedGate_inputs),
    .outputs = sig_dsp_TimedGate_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_TimedGate_outputs),
    .reset = sig_dsp_TimedGate_reset,
    .generate = sig_dsp_TimedGate_generate
};

void sig_dsp_TimedGate_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_TimedGate* self = (struct sig_dsp_TimedGate*) signal;

    self->previousTrigger = 0.0f;
    self->previousDuration = 0.0f;
    self->gateValue = 0.0f;
    self->durationSamps = 0;
    self->samplesRemaining = 0;
}

struct sig_dsp_TimedGate* sig_dsp_TimedGate_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_TimedGate_spec,
        status);
}

static inline void sig_dsp_TimedGate_outputHigh(
    struct sig_dsp_TimedGate* self, float* SIG_RESTRICT out,
    size_t index) {
    out[index] = self->gateValue;
    self->samplesRemaining--;
}

static inline void sig_dsp_TimedGate_outputLow(
    struct sig_dsp_TimedGate* self, float* SIG_RESTRICT out,
    size_t index) {
    out[index] = 0.0f;
}

void sig_dsp_TimedGate_generate(void* signal) {
    struct sig_dsp_TimedGate* self = (struct sig_dsp_TimedGate*)
        signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT triggerIn = FLOAT_ARRAY(self->inputs.trigger);
    const float* SIG_RESTRICT durationIn = FLOAT_ARRAY(self->inputs.duration);

    for (size_t i = 0; i < blockSize; i++) {
        float currentTrigger = triggerIn[i];
        float duration = durationIn[i];

        if ((currentTrigger > 0.0f && self->previousTrigger <= 0.0f) ||
            (self->parameters.bipolar > 0.0 && currentTrigger < 0.0f && self->previousTrigger >= 0.0f)) {
            // A new trigger was received.
            self->gateValue = currentTrigger;

            if (duration != self->previousDuration) {
                // The duration input has changed.
                self->durationSamps = lroundf(duration *
                    sampleRate);
                self->previousDuration = duration;
            }

            if (self->parameters.resetOnTrigger > 0.0f &&
                self->samplesRemaining > 0) {
                // Gate is open and needs to be reset.
                // Close the gate for one sample,
                // and don't count down the duration
                // until next time.
                sig_dsp_TimedGate_outputLow(self, out, i);
                self->samplesRemaining = self->durationSamps;
            } else {
                self->samplesRemaining = self->durationSamps;
                sig_dsp_TimedGate_outputHigh(self, out, i);
            }
        } else if (self->samplesRemaining > 0) {
            sig_dsp_TimedGate_outputHigh(self, out, i);
        } else {
            sig_dsp_TimedGate_outputLow(self, out, i);
        }

        self->previousTrigger = currentTrigger;
    }
}

void sig_dsp_TimedGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TimedGate* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_DustGate_inputs[] = {
    sig_spec_INPUT(sig_dsp_DustGate, density, 1.0f),
    sig_spec_INPUT(sig_dsp_DustGate, durationPercentage, 0.0f),
    sig_spec_PARAMETER(sig_dsp_DustGate, bipolar, 0.0f)
};

static const struct sig_spec_Port sig_dsp_DustGate_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_DustGate, main)
};

const struct sig_spec_Signal sig_dsp_DustGate_spec = {
    .name = "sig.dsp.dustGate",
    .size = sizeof(struct sig_dsp_DustGate),
    .inputs = sig_dsp_DustGate_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_DustGate_inputs),
    .outputs = sig_dsp_DustGate_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_DustGate_outputs),
    .reset = sig_dsp_DustGate_reset,
    .generate = sig_dsp_DustGate_generate
};

struct sig_dsp_DustGate* sig_dsp_DustGate_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_DustGate_spec, status);
}

void sig_dsp_DustGate_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_DustGate* self = (struct sig_dsp_DustGate*) signal;

    self->previousDensity = 0.0f;
    self->threshold = 0.0f;
    self->previousPulse = 0.0f;
    self->gateValue = 0.0f;
    self->samplesRemaining = 0;
}

void sig_dsp_DustGate_generate(void* signal) {
    struct sig_dsp_DustGate* self = (struct sig_dsp_DustGate*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float sampleDuration = 1.0f / sampleRate;
    const bool isBipolar = self->parameters.bipolar > 0.0f;
    const float range = isBipolar ? 2.0f : 1.0f;
    const float min = isBipolar ? -1.0f : 0.0f;
    const float* SIG_RESTRICT densityIn = FLOAT_ARRAY(self->inputs.density);
    const float* SIG_RESTRICT durationPercentage = FLOAT_ARRAY(
        self->inputs.durationPercentage);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    float previousDensity = self->previousDensity;
    float threshold = self->threshold;
    float previousPulse = self->previousPulse;
    float gateValue = self->gateValue;
    int32_t samplesRemaining = self->samplesRemaining;

    for (size_t i = 0; i < blockSize; i++) {
        const float density = densityIn[i];
        if (density != previousDensity) {
            threshold = density * sampleDuration;
            previousDensity = density;
        }

        const float random = sig_randf();
        const float pulse = random < threshold ?
            random * (1.0f / threshold * range) + min : 0.0f;
        const bool isTriggered = (pulse > 0.0f && previousPulse <= 0.0f) ||
            (isBipolar && pulse < 0.0f && previousPulse >= 0.0f);
        previousPulse = pulse;

        if (isTriggered) {
            const float duration = 1.0f / density * durationPercentage[i];
            gateValue = pulse;
            samplesRemaining = (int32_t) lroundf(duration * sampleRate);
        }

        const bool isOpen = isTriggered || samplesRemaining > 0;
        out[i] = isOpen ? gateValue : 0.0f;
        samplesRemaining -= isOpen ? 1 : 0;
    }

    self->previousDensity = previousDensity;
    self->threshold = threshold;
    self->previousPulse = previousPulse;
    self->gateValue = gateValue;
    self->samplesRemaining = samplesRemaining;
}

void sig_dsp_DustGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DustGate* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_ClockSource_inputs[] = {
    sig_spec_INPUT(sig_dsp_ClockSource, pulse, 0.0f),
    sig_spec_INPUT(sig_dsp_ClockSource, tap, 0.0f),
    // 0.2V, assuming 10Vpp.
    sig_spec_PARAMETER(sig_dsp_ClockSource, threshold, 0.04f)
};

static const struct sig_spec_Port sig_dsp_ClockSource_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ClockSource, main)
};

const struct sig_spec_Signal sig_dsp_ClockSource_spec = {
    .name = "sig.dsp.clockSource",
    .size = sizeof(struct sig_dsp_ClockSource),
    .inputs = sig_dsp_ClockSource_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ClockSource_inputs),
    .outputs = sig_dsp_ClockSource_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ClockSource_outputs),
    .reset = sig_dsp_ClockSource_reset,
    .generate = sig_dsp_ClockSource_generate
};

void sig_dsp_ClockSource_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_ClockSource* self = (struct sig_dsp_ClockSource*) signal;

    self->previousTapValue = 0.0f;
    self->tapCount = 0;
    self->tempoDurationSamples = 0;
    self->numHighSamples = 0;
    self->samplesSinceLastTap = 0;
    self->isLatching = false;
    self->latchedTapSamplesRemaining = 0;
}

struct sig_dsp_ClockSource* sig_dsp_ClockSource_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_ClockSource_spec,
        status);
}

static inline void startBeat(struct sig_dsp_ClockSource* self) {
    self->latchedTapSamplesRemaining = self->tempoDurationSamples;
    self->numHighSamples = (uint32_t) (
        (float) self->tempoDurationSamples * 0.25f);
}

static inline void handleTap(struct sig_dsp_ClockSource* self) {
    self->tapCount++;
    if (self->tapCount == 2) {
        // Two taps is enough to output a tempo clock.
        self->tempoDurationSamples = self->samplesSinceLastTap;
        startBeat(self);
        self->isLatching = true;
    } else if (self->tapCount > 2) {
        // The second duration should be averaged with the first,
        // assuming it's within 50%.
        uint32_t shortestDuration = (uint32_t) (
            (float) self->tempoDurationSamples / 1.5f);
        uint32_t longestDuration = (uint32_t) (
            (float) self->tempoDurationSamples * 1.5f);

        if (self->samplesSinceLastTap >= shortestDuration &&
            self->samplesSinceLastTap <= longestDuration) {
            float prevTempoDuration = self->tempoDurationSamples;
            uint32_t averagedTempoDuration = (uint32_t) (
                (float) (prevTempoDuration + self->samplesSinceLastTap) / 2.0f);
            self->tempoDurationSamples = averagedTempoDuration;

            // Recalculate the tap duration.
            if (self->tempoDurationSamples < prevTempoDuration) {
                if (self->latchedTapSamplesRemaining >
                    self->tempoDurationSamples) {
                    // The current duration is shorter than
                    // the previous time remaining.
                    self->latchedTapSamplesRemaining = self->tempoDurationSamples;
                }
            } else if (self->tempoDurationSamples > prevTempoDuration) {
                // Add the additional time to the duration remaining.
                self->latchedTapSamplesRemaining += (
                    self->tempoDurationSamples - prevTempoDuration);
            }

            self->tapCount = 0;
        } else {
            self->tapCount = 1;
        }
    }

    self->samplesSinceLastTap = 0;
}

void sig_dsp_ClockSource_generate(void* signal) {
    struct sig_dsp_ClockSource* self = (struct sig_dsp_ClockSource*) signal;
    const float threshold = self->parameters.threshold;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT pulse = FLOAT_ARRAY(self->inputs.pulse);
    const float* SIG_RESTRICT tap = FLOAT_ARRAY(self->inputs.tap);

    for (size_t i = 0; i < blockSize; i++) {
        float pulseValue = pulse[i];
        float tapValue = tap[i];

        float sample = 0.0f;
        if (pulseValue >= threshold) {
            self->isLatching = false;
            self->tapCount = 0;
            sample = 1.0f;
        } else if (pulseValue < threshold) {
            if (self->tapCount > 0) {
                self->samplesSinceLastTap++;
            }

            if (tapValue >= threshold && self->previousTapValue < threshold) {
                handleTap(self);
            }

            if (self->isLatching) {
                if (self->latchedTapSamplesRemaining >
                    self->tempoDurationSamples - self->numHighSamples) {
                    // The beat has just started.
                    sample = 1.0f;
                }

                self->latchedTapSamplesRemaining--;
                if (self->latchedTapSamplesRemaining <= 0) {
                    startBeat(self);
                }
            }
        }

        out[i] = sample;
        self->previousTapValue = tapValue;
    }
}

void sig_dsp_ClockSource_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ClockSource* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_ClockDetector_inputs[] = {
    sig_spec_INPUT(sig_dsp_ClockDetector, source, 0.0f),
    // 0.2V, assuming 10Vpp.
    sig_spec_PARAMETER(sig_dsp_ClockDetector, threshold, 0.04f)
};

static const struct sig_spec_Port sig_dsp_ClockDetector_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ClockDetector, main),
    sig_spec_OUTPUT(sig_dsp_ClockDetector, bpm)
};

const struct sig_spec_Signal sig_dsp_ClockDetector_spec = {
    .name = "sig.dsp.clockDetector",
    .size = sizeof(struct sig_dsp_ClockDetector),
    .inputs = sig_dsp_ClockDetector_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ClockDetector_inputs),
    .outputs = sig_dsp_ClockDetector_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ClockDetector_outputs),
    .reset = sig_dsp_ClockDetector_reset,
    .generate = sig_dsp_ClockDetector_generate
};

void sig_dsp_ClockDetector_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_ClockDetector* self = (struct sig_dsp_ClockDetector*) signal;

    self->previousTrigger = 0.0f;
    self->isRisingEdge = false;
    self->numPulsesDetected = 0;
    self->samplesSinceLastPulse = (uint32_t)
        self->signal.audioSettings->sampleRate;
    self->clockFreq = 0.0f;
    self->pulseDurSamples = 0;
}

struct sig_dsp_ClockDetector* sig_dsp_ClockDetector_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_ClockDetector_spec,
        status);
}

static inline float sig_dsp_ClockDetector_calcClockFreq(
    float sampleRate, uint32_t samplesSinceLastPulse,
    float prevFreq) {
    float freq = sampleRate / (float) samplesSinceLastPulse;

    return freq;
}

void sig_dsp_ClockDetector_generate(void* signal) {
    struct sig_dsp_ClockDetector* self =
        (struct sig_dsp_ClockDetector*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float threshold = self->parameters.threshold;
    float* SIG_RESTRICT mainOut = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT bpmOut = FLOAT_ARRAY(self->outputs.bpm);
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);

    float previousTrigger = self->previousTrigger;
    float clockFreq = self->clockFreq;
    bool isRisingEdge = self->isRisingEdge;
    uint32_t numPulsesDetected = self->numPulsesDetected;
    uint32_t samplesSinceLastPulse = self->samplesSinceLastPulse;
    uint32_t pulseDurSamples = self->pulseDurSamples;

    for (size_t i = 0; i < blockSize; i++) {
        samplesSinceLastPulse++;

        float sourceSamp = source[i];
        if (sourceSamp > 0.0f && previousTrigger < threshold) {
            // Start of rising edge.
            isRisingEdge = true;
        } else if (sourceSamp < previousTrigger) {
            // Failed to reach the threshold before
            // the signal fell again.
            isRisingEdge = false;
        }

        if (isRisingEdge && sourceSamp >= threshold) {
            // Signal is rising and threshold has been reached,
            // so this is a pulse.
            numPulsesDetected++;
            if (numPulsesDetected > 1) {
                // Need to have found at least two pulses before
                // the frequency can be reliably determined.
                clockFreq = sig_dsp_ClockDetector_calcClockFreq(
                    sampleRate, samplesSinceLastPulse, clockFreq);
                numPulsesDetected = 1;
            }
            pulseDurSamples = samplesSinceLastPulse;
            samplesSinceLastPulse = 0;
            isRisingEdge = false;
        }

        mainOut[i] = clockFreq;
        bpmOut[i] = clockFreq * 60.0f;

        previousTrigger = sourceSamp;
    }

    self->previousTrigger = previousTrigger;
    self->clockFreq = clockFreq;
    self->isRisingEdge = isRisingEdge;
    self->numPulsesDetected = numPulsesDetected;
    self->samplesSinceLastPulse = samplesSinceLastPulse;
    self->pulseDurSamples = pulseDurSamples;
}

void sig_dsp_ClockDetector_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ClockDetector* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_ClockPhasor_inputs[] = {
    sig_spec_INPUT(sig_dsp_ClockPhasor, pulse, 0.0f),
    // 0.2V, assuming 10Vpp.
    sig_spec_PARAMETER(sig_dsp_ClockPhasor, threshold, 0.04f)
};

static const struct sig_spec_Port sig_dsp_ClockPhasor_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ClockPhasor, main)
};

const struct sig_spec_Signal sig_dsp_ClockPhasor_spec = {
    .name = "sig.dsp.clockPhasor",
    .size = sizeof(struct sig_dsp_ClockPhasor),
    .inputs = sig_dsp_ClockPhasor_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ClockPhasor_inputs),
    .outputs = sig_dsp_ClockPhasor_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ClockPhasor_outputs),
    .reset = sig_dsp_ClockPhasor_reset,
    .generate = sig_dsp_ClockPhasor_generate
};

struct sig_dsp_ClockPhasor* sig_dsp_ClockPhasor_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_ClockPhasor_spec,
        status);
}

void sig_dsp_ClockPhasor_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_ClockPhasor* self = (struct sig_dsp_ClockPhasor*) signal;

    sig_osc_ClockPhasor_init(&self->state);
}

void sig_dsp_ClockPhasor_generate(void* signal) {
    struct sig_dsp_ClockPhasor* self = (struct sig_dsp_ClockPhasor*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float threshold = self->parameters.threshold;
    const float* SIG_RESTRICT pulse = FLOAT_ARRAY(self->inputs.pulse);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    struct sig_osc_ClockPhasor state = self->state;

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_osc_ClockPhasor_generate(&state, pulse[i], threshold);
    }

    self->state = state;
}

void sig_dsp_ClockPhasor_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ClockPhasor* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_LinearToFreq_inputs[] = {
    sig_spec_INPUT(sig_dsp_LinearToFreq, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_LinearToFreq, middleFreq, sig_FREQ_C4)
};

static const struct sig_spec_Port sig_dsp_LinearToFreq_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_LinearToFreq, main)
};

const struct sig_spec_Signal sig_dsp_LinearToFreq_spec = {
    .name = "sig.dsp.linearToFreq",
    .size = sizeof(struct sig_dsp_LinearToFreq),
    .inputs = sig_dsp_LinearToFreq_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_LinearToFreq_inputs),
    .outputs = sig_dsp_LinearToFreq_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_LinearToFreq_outputs),
    .generate = sig_dsp_LinearToFreq_generate
};

struct sig_dsp_LinearToFreq* sig_dsp_LinearToFreq_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_LinearToFreq_spec,
        status);
}

void sig_dsp_LinearToFreq_generate(void* signal) {
    struct sig_dsp_LinearToFreq* self = (struct sig_dsp_LinearToFreq*) signal;
    const float middleFreq = self->parameters.middleFreq;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_linearToFreq(in[i], middleFreq);
    }
}

void sig_dsp_LinearToFreq_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_LinearToFreq* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Branch_inputs[] = {
    sig_spec_INPUT(sig_dsp_Branch, off, 0.0f),
    sig_spec_INPUT(sig_dsp_Branch, on, 0.0f),
    sig_spec_INPUT(sig_dsp_Branch, condition, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Branch_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Branch, main)
};

const struct sig_spec_Signal sig_dsp_Branch_spec = {
    .name = "sig.dsp.branch",
    .size = sizeof(struct sig_dsp_Branch),
    .inputs = sig_dsp_Branch_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Branch_inputs),
    .outputs = sig_dsp_Branch_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Branch_outputs),
    .generate = sig_dsp_Branch_generate
};

struct sig_dsp_Branch* sig_dsp_Branch_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Branch_spec, status);
}

void sig_dsp_Branch_generate(void* signal) {
    struct sig_dsp_Branch* self = (struct sig_dsp_Branch*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT condition = FLOAT_ARRAY(self->inputs.condition);
    const float* SIG_RESTRICT off = FLOAT_ARRAY(self->inputs.off);
    const float* SIG_RESTRICT on = FLOAT_ARRAY(self->inputs.on);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = condition[i] > 0.0f ? on[i] : off[i];
    }
}

void sig_dsp_Branch_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Branch* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_List_inputs[] = {
    sig_spec_INPUT(sig_dsp_List, index, 0.0f),
    sig_spec_PARAMETER(sig_dsp_List, wrap, 1.0f),
    sig_spec_PARAMETER(sig_dsp_List, normalizeIndex, 1.0f),
    sig_spec_PARAMETER(sig_dsp_List, interpolate, 0.0f)
};

static const struct sig_spec_Port sig_dsp_List_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_List, main),
    sig_spec_OUTPUT(sig_dsp_List, index),
    sig_spec_OUTPUT(sig_dsp_List, length)
};

const struct sig_spec_Signal sig_dsp_List_spec = {
    .name = "sig.dsp.list",
    .size = sizeof(struct sig_dsp_List),
    .inputs = sig_dsp_List_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_List_inputs),
    .outputs = sig_dsp_List_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_List_outputs),
    .generate = sig_dsp_List_generate
};

struct sig_dsp_List* sig_dsp_List_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_List_spec, status);
}

extern inline float sig_dsp_List_constrain(bool shouldWrap,
    float index, float lastIndex, float listLength) {
    if (lastIndex <= 0.0f) {
        index = 0.0f;
    } else if (shouldWrap) {
        while (index < 0.0f) {
            index = listLength + index;
        }

        while (index > lastIndex) {
            index -= lastIndex;
        }
    } else {
        index = sig_clamp(index, 0.0f, lastIndex);
    }

    return index;
}

void sig_dsp_List_generate(void* signal) {
    struct sig_dsp_List* self = (struct sig_dsp_List*) signal;
    struct sig_Buffer* list = self->list;
    const size_t blockSize = self->signal.audioSettings->blockSize;

    // List buffers can only be updated at control rate.
    // TODO: Cache these and only recalculate when
    // the list buffer changes.
    size_t listLength = self->list != NULL ? list->length : 0;
    float listLengthF = (float) listLength;
    size_t lastIndex = listLength - 1;
    float lastIndexF = (float) lastIndex;
    bool shouldWrap = self->parameters.wrap > 0.0f;
    bool shouldInterpolate = self->parameters.interpolate > 0.0f;
    bool shouldNormalize = self->parameters.normalizeIndex > 0.0f;

    float* SIG_RESTRICT mainOut = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT indexOut = FLOAT_ARRAY(self->outputs.index);
    float* SIG_RESTRICT lengthOut = FLOAT_ARRAY(self->outputs.length);
    const float* SIG_RESTRICT indexIn = FLOAT_ARRAY(self->inputs.index);

    if (listLength < 1) {
        // There's nothing in the list; just output silence.
        for (size_t i = 0; i < blockSize; i++) {
            mainOut[i] = 0.0f;
            indexOut[i] = -1.0f;
            lengthOut[i] = listLengthF;
        }
    } else {
        for (size_t i = 0; i < blockSize; i++) {
            float index = indexIn[i];
            float sample = 0.0f;

            if (shouldNormalize) {
                index = index * lastIndexF;
            }

            if (shouldInterpolate) {
                index = sig_dsp_List_constrain(shouldWrap, index, lastIndexF,
                    listLengthF);
                sample = sig_interpolate_linear(index, list->samples,
                    listLength);
            } else {
                index = roundf(index);
                index = sig_dsp_List_constrain(shouldWrap, index, lastIndexF,
                    listLengthF);
                sample = FLOAT_ARRAY(list->samples)[(size_t) index];
            }

            mainOut[i] = sample;
            indexOut[i] = index;
            lengthOut[i] = listLengthF;
        }
    }
}

void sig_dsp_List_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_List* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Sequencer_inputs[] = {
    sig_spec_INPUT(sig_dsp_Sequencer, mul, 1.0f),
    sig_spec_INPUT(sig_dsp_Sequencer, add, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Sequencer, loop, 1.0f),
    sig_spec_PARAMETER(sig_dsp_Sequencer, resetOnNext, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Sequencer, holdLastValue, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Sequencer_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Sequencer, main),
    sig_spec_OUTPUT(sig_dsp_Sequencer, index)
};

const struct sig_spec_Signal sig_dsp_Sequencer_spec = {
    .name = "sig.dsp.sequencer",
    .size = sizeof(struct sig_dsp_Sequencer),
    .inputs = sig_dsp_Sequencer_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Sequencer_inputs),
    .outputs = sig_dsp_Sequencer_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Sequencer_outputs),
    .reset = sig_dsp_Sequencer_reset,
    .generate = sig_dsp_Sequencer_generate
};

struct sig_dsp_Sequencer* sig_dsp_Sequencer_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_Sequencer_spec, status);
}

void sig_dsp_Sequencer_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Sequencer* self = (struct sig_dsp_Sequencer*) signal;
    self->samplesRemaining = 0;
    self->stepIndex = -1;
    self->lastValue = 0.0f;
}

extern inline float sig_dsp_Sequencer_startStage(
    struct sig_dsp_Sequencer* self) {
    float duration = FLOAT_ARRAY(self->durations->samples)[self->stepIndex];
    float numSamples = floorf(duration *
        self->signal.audioSettings->sampleRate);
    // Every stage lasts for at least one sample, which is output now.
    self->samplesRemaining = numSamples > 1.0f ?
        (size_t) numSamples - 1 : 0;

    return self->parameters.resetOnNext ?
        0.0f : FLOAT_ARRAY(self->values->samples)[self->stepIndex];
};

void sig_dsp_Sequencer_generate(void* signal) {
    struct sig_dsp_Sequencer* self = (struct sig_dsp_Sequencer*) signal;
    const float* SIG_RESTRICT mul = FLOAT_ARRAY(self->inputs.mul);
    const float* SIG_RESTRICT add = FLOAT_ARRAY(self->inputs.add);
    struct sig_Buffer* durations = self->durations;
    struct sig_Buffer* values = self->values;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const size_t valuesLength = values != NULL ? values->length : 0;
    const size_t durationsLength = durations != NULL ? durations->length : 0;
    const bool hasValidSequence = valuesLength == durationsLength &&
        durationsLength > 0 && valuesLength > 0;
    float* SIG_RESTRICT mainOut = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT indexOut = FLOAT_ARRAY(self->outputs.index);

    for (size_t i = 0; i < blockSize; i++) {
        float sample = 0.0f;
        if (hasValidSequence) {
            if (self->samplesRemaining == 0) {
                // We're at the start or end of a stage.
                if (self->stepIndex < 0 ||
                    (size_t)self->stepIndex < durationsLength - 1) {
                    // Continue to the next value/duration pair.
                    self->stepIndex++;
                    sample = sig_dsp_Sequencer_startStage(self);
                } else if (self->parameters.loop > 0.0f) {
                    // Loop back to the first value/duration pair.
                    self->stepIndex = 0;
                    sample = sig_dsp_Sequencer_startStage(self);
                } else {
                    // Nothing left to do.
                    sample = self->parameters.holdLastValue ?
                        self->lastValue : 0.0;
                }
            } else {
                // Still in the midst of a stage.
                sample = FLOAT_ARRAY(values->samples)[self->stepIndex];
                self->samplesRemaining--;
            }
        }

        self->lastValue = sample;
        mainOut[i] = sample * mul[i] + add[i];
        indexOut[i] = (float) self->stepIndex;
    }
}

void sig_dsp_Sequencer_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Sequencer* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_LinearMap_inputs[] = {
    sig_spec_INPUT(sig_dsp_LinearMap, source, 0.0f),
    sig_spec_PARAMETER(sig_dsp_LinearMap, fromMin, -1.0f),
    sig_spec_PARAMETER(sig_dsp_LinearMap, fromMax, 1.0f),
    sig_spec_PARAMETER(sig_dsp_LinearMap, toMin, -1.0f),
    sig_spec_PARAMETER(sig_dsp_LinearMap, toMax, 1.0f)
};

static const struct sig_spec_Port sig_dsp_LinearMap_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_LinearMap, main)
};

const struct sig_spec_Signal sig_dsp_LinearMap_spec = {
    .name = "sig.dsp.linearMap",
    .size = sizeof(struct sig_dsp_LinearMap),
    .inputs = sig_dsp_LinearMap_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_LinearMap_inputs),
    .outputs = sig_dsp_LinearMap_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_LinearMap_outputs),
    .generate = sig_dsp_LinearMap_generate
};

struct sig_dsp_LinearMap* sig_dsp_LinearMap_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_LinearMap_spec,
        status);
}

void sig_dsp_LinearMap_generate(void* signal) {
    struct sig_dsp_LinearMap* self = (struct sig_dsp_LinearMap*) signal;

    const float fromMin = self->parameters.fromMin;
    const float fromMax = self->parameters.fromMax;
    const float toMin = self->parameters.toMin;
    const float toMax = self->parameters.toMax;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_linearMap(in[i], fromMin, fromMax, toMin, toMax);
    }
}

void sig_dsp_LinearMap_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_LinearMap* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_TwoOpFM_inputs[] = {
    sig_spec_INPUT(sig_dsp_TwoOpFM, frequency,
        sig_DEFAULT_OSCILLATOR_FREQUENCY),
    sig_spec_INPUT(sig_dsp_TwoOpFM, index, 0.0f),
    sig_spec_INPUT(sig_dsp_TwoOpFM, ratio, 1.0f),
    sig_spec_INPUT(sig_dsp_TwoOpFM, phaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_TwoOpFM, modulatorPhaseOffset, 0.0f),
    sig_spec_INPUT(sig_dsp_TwoOpFM, feedbackGain, 0.0f)
};

static const struct sig_spec_Port sig_dsp_TwoOpFM_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_TwoOpFM, main),
    sig_spec_OUTPUT(sig_dsp_TwoOpFM, carrierEOC),
    sig_spec_OUTPUT(sig_dsp_TwoOpFM, modulator),
    sig_spec_OUTPUT(sig_dsp_TwoOpFM, modulatorEOC)
};

const struct sig_spec_Signal sig_dsp_TwoOpFM_spec = {
    .name = "sig.dsp.twoOpFM",
    .size = sizeof(struct sig_dsp_TwoOpFM),
    .inputs = sig_dsp_TwoOpFM_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_TwoOpFM_inputs),
    .outputs = sig_dsp_TwoOpFM_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_TwoOpFM_outputs),
    .reset = sig_dsp_TwoOpFM_reset,
    .generate = sig_dsp_TwoOpFM_generate
};

struct sig_dsp_TwoOpFM* sig_dsp_TwoOpFM_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_dsp_TwoOpFM* self = sig_Signal_new(allocator, context,
        &sig_dsp_TwoOpFM_spec, status);
    if (self == NULL) {
        return NULL;
    }

    self->sineTable = sig_Buffer_new(allocator, 8192, status);
    if (self->sineTable == NULL) {
        sig_dsp_TwoOpFM_destroy(allocator, self);
        return NULL;
    }

    sig_Buffer_fillWithWaveform(self->sineTable, sig_waveform_sine,
        self->sineTable->length, 0.0f, 1.0f);

    return self;
}

void sig_dsp_TwoOpFM_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_TwoOpFM* self = (struct sig_dsp_TwoOpFM*) signal;

    sig_osc_Wavetable_init(&self->carrierState, NULL);
    sig_osc_Wavetable_init(&self->modulatorState, NULL);
    self->previousSamples[0] = 0.0f;
    self->previousSamples[1] = 0.0f;
}

void sig_dsp_TwoOpFM_generate(void* signal) {
    struct sig_dsp_TwoOpFM* self = (struct sig_dsp_TwoOpFM*) signal;
    if (self->sineTable == NULL) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float* SIG_RESTRICT frequency = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT index = FLOAT_ARRAY(self->inputs.index);
    const float* SIG_RESTRICT ratio = FLOAT_ARRAY(self->inputs.ratio);
    const float* SIG_RESTRICT feedbackGain = FLOAT_ARRAY(self->inputs.feedbackGain);
    const float* SIG_RESTRICT phaseOffset = FLOAT_ARRAY(self->inputs.phaseOffset);
    const float* SIG_RESTRICT modulatorPhaseOffset = FLOAT_ARRAY(
        self->inputs.modulatorPhaseOffset);
    float* SIG_RESTRICT modulatorEOCOut = FLOAT_ARRAY(self->outputs.modulatorEOC);
    float* SIG_RESTRICT carrierEOCOut = FLOAT_ARRAY(self->outputs.carrierEOC);
    float* SIG_RESTRICT mainOut = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT modulatorOut = FLOAT_ARRAY(self->outputs.modulator);

    struct sig_osc_Wavetable modulatorState = self->modulatorState;
    struct sig_osc_Wavetable carrierState = self->carrierState;
    modulatorState.wavetable = self->sineTable;
    carrierState.wavetable = self->sineTable;
    float previousSample = self->previousSamples[0];
    float secondPreviousSample = self->previousSamples[1];

    for (size_t i = 0; i < blockSize; i++) {
        float fundamental = frequency[i];
        float feedback = (previousSample + secondPreviousSample) * 0.5f *
            feedbackGain[i];
        float modulatorFrequency = fundamental * ratio[i];
        float modulatorSample = sig_osc_Wavetable_generate(
            &modulatorState, modulatorFrequency,
            feedback + modulatorPhaseOffset[i], sampleRate,
            &modulatorEOCOut[i]);
        float modulatorSampleScaled = modulatorSample * index[i];
        float carrierPhaseOffset = modulatorSampleScaled + phaseOffset[i];
        float carrierSample = sig_osc_Wavetable_generate(&carrierState,
            fundamental, carrierPhaseOffset, sampleRate, &carrierEOCOut[i]);

        secondPreviousSample = previousSample;
        previousSample = carrierSample;
        mainOut[i] = carrierSample;
        modulatorOut[i] = modulatorSample;
    }

    self->modulatorState = modulatorState;
    self->carrierState = carrierState;
    self->previousSamples[0] = previousSample;
    self->previousSamples[1] = secondPreviousSample;
}

void sig_dsp_TwoOpFM_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TwoOpFM* self) {
    if (self->sineTable != NULL) {
        sig_Buffer_destroy(allocator, self->sineTable);
    }

    sig_Signal_destroy(allocator, self);
}



static const struct sig_spec_Port sig_dsp_Ladder_inputs[] = {
    sig_spec_INPUT(sig_dsp_Ladder, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Ladder, frequency, sig_DEFAULT_FILTER_FREQUENCY),
    sig_spec_INPUT(sig_dsp_Ladder, resonance, 0.0f),
    sig_spec_INPUT(sig_dsp_Ladder, inputGain, 0.0f),
    sig_spec_INPUT(sig_dsp_Ladder, pole1Gain, 0.0f),
    sig_spec_INPUT(sig_dsp_Ladder, pole2Gain, 0.0f),
    sig_spec_INPUT(sig_dsp_Ladder, pole3Gain, 0.0f),
    sig_spec_INPUT(sig_dsp_Ladder, pole4Gain, 1.0f),
    sig_spec_PARAMETER(sig_dsp_Ladder, passbandGain, 0.5f)
};

static const struct sig_spec_Port sig_dsp_Ladder_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Ladder, main),
    sig_spec_OUTPUT(sig_dsp_Ladder, twoPole),
    sig_spec_OUTPUT(sig_dsp_Ladder, fourPole)
};

const struct sig_spec_Signal sig_dsp_Ladder_spec = {
    .name = "sig.dsp.ladder",
    .size = sizeof(struct sig_dsp_Ladder),
    .inputs = sig_dsp_Ladder_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Ladder_inputs),
    .outputs = sig_dsp_Ladder_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Ladder_outputs),
    .reset = sig_dsp_Ladder_reset,
    .generate = sig_dsp_Ladder_generate
};

struct sig_dsp_Ladder* sig_dsp_Ladder_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Ladder_spec, status);
}

void sig_dsp_Ladder_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Ladder* self = (struct sig_dsp_Ladder*) signal;
    sig_filter_Ladder_init(&self->state, 4);
    self->previousFrequency = -1.0f;
}

void sig_dsp_Ladder_generate(void* signal) {
    struct sig_dsp_Ladder* self = (struct sig_dsp_Ladder*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float passbandGain = self->parameters.passbandGain;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT twoPoleOut = FLOAT_ARRAY(self->outputs.twoPole);
    float* SIG_RESTRICT fourPoleOut = FLOAT_ARRAY(self->outputs.fourPole);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT freqIn = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT resIn = FLOAT_ARRAY(self->inputs.resonance);
    const float* SIG_RESTRICT inputGainIn = FLOAT_ARRAY(self->inputs.inputGain);
    const float* SIG_RESTRICT pole1GainIn = FLOAT_ARRAY(self->inputs.pole1Gain);
    const float* SIG_RESTRICT pole2GainIn = FLOAT_ARRAY(self->inputs.pole2Gain);
    const float* SIG_RESTRICT pole3GainIn = FLOAT_ARRAY(self->inputs.pole3Gain);
    const float* SIG_RESTRICT pole4GainIn = FLOAT_ARRAY(self->inputs.pole4Gain);

    struct sig_filter_Ladder state = self->state;
    float previousFrequency = self->previousFrequency;

    for (size_t i = 0; i < blockSize; i++) {
        float frequency = freqIn[i];

        // Recalculate coefficients if the frequency has changed.
        if (frequency != previousFrequency) {
            sig_filter_Ladder_calculateCoefficients(&state, frequency,
                sampleRate);
            previousFrequency = frequency;
        }

        struct sig_filter_Ladder_Taps taps;
        sig_filter_Ladder_generate(&state, in[i], resIn[i],
            passbandGain, &taps);
        out[i] =
            (taps.input * inputGainIn[i]) +
            (taps.pole1 * pole1GainIn[i]) +
            (taps.pole2 * pole2GainIn[i]) +
            (taps.pole3 * pole3GainIn[i]) +
            (taps.pole4 * pole4GainIn[i]);
        twoPoleOut[i] = taps.pole2;
        fourPoleOut[i] = taps.pole4;
    }

    self->state = state;
    self->previousFrequency = previousFrequency;
}

void sig_dsp_Ladder_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Ladder* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_TiltEQ_inputs[] = {
    sig_spec_INPUT(sig_dsp_TiltEQ, source, 0.0f),
    sig_spec_INPUT(sig_dsp_TiltEQ, frequency, sig_DEFAULT_FILTER_FREQUENCY),
    sig_spec_INPUT(sig_dsp_TiltEQ, gain, 0.0f)
};

static const struct sig_spec_Port sig_dsp_TiltEQ_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_TiltEQ, main)
};

const struct sig_spec_Signal sig_dsp_TiltEQ_spec = {
    .name = "sig.dsp.tiltEQ",
    .size = sizeof(struct sig_dsp_TiltEQ),
    .inputs = sig_dsp_TiltEQ_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_TiltEQ_inputs),
    .outputs = sig_dsp_TiltEQ_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_TiltEQ_outputs),
    .reset = sig_dsp_TiltEQ_reset,
    .generate = sig_dsp_TiltEQ_generate
};

struct sig_dsp_TiltEQ* sig_dsp_TiltEQ_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_TiltEQ_spec, status);
}

void sig_dsp_TiltEQ_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_TiltEQ* self = (struct sig_dsp_TiltEQ*) signal;
    self->sr3 = 3.0f * context->audioSettings->sampleRate;
    self->lpOut = 0.0f;
}

void sig_dsp_TiltEQ_generate(void* signal) {
    struct sig_dsp_TiltEQ* self = (struct sig_dsp_TiltEQ*) signal;
    const float amp = 8.656170f; // 6.0f / log(2)
    const float gfactor = 5.0f; // Proportional gain.
    const float sr3 = self->sr3;
    float lpOut = self->lpOut;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT freqIn = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT gainIn = FLOAT_ARRAY(self->inputs.gain);

    for (size_t i = 0; i < blockSize; i++) {
        float source = in[i];
        float f0 = freqIn[i];
        float gain = gainIn[i] * 6.0f; // Convert to dB.
        float g1, g2;

        if (gain > 0.0f) {
            g1 = -gfactor * gain;
            g2 = gain;
        } else {
            g1 = -gain;
            g2 = gfactor * gain;
        }

        float lgain = exp(g1 / amp) - 1.0f;
        float hgain = exp(g2 / amp) - 1.0f;

        float omega = 2.0f * sig_PI * f0;
        float n = 1.0 / (sr3 + omega);
        float a1 = (sr3 - omega) * n;

        lpOut = sig_filter_onepole(source, lpOut, a1);
        out[i] = source + lgain * lpOut +
            hgain * (source - lpOut);
    }

    self->lpOut = lpOut;
}

void sig_dsp_TiltEQ_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TiltEQ* self) {
    sig_Signal_destroy(allocator, self);
}


// Updates the SVF coefficients when any of its control inputs have changed
// since the previous sample.
static inline void sig_dsp_SVF_updateCoefficients(struct sig_filter_SVF* state,
    float frequency, float resonance, float sampleRate,
    float* previousFrequency, float* previousResonance) {
    if (frequency != *previousFrequency || resonance != *previousResonance) {
        sig_filter_SVF_calculateCoefficients(state, frequency, resonance,
            sampleRate);
        *previousFrequency = frequency;
        *previousResonance = resonance;
    }
}

static const struct sig_spec_Port sig_dsp_SVF_inputs[] = {
    sig_spec_INPUT(sig_dsp_SVF, source, 0.0f),
    sig_spec_INPUT(sig_dsp_SVF, frequency, sig_DEFAULT_FILTER_FREQUENCY),
    sig_spec_INPUT(sig_dsp_SVF, resonance, 0.0f)
};

static const struct sig_spec_Port sig_dsp_SVF_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_SVF, low),
    sig_spec_OUTPUT(sig_dsp_SVF, band),
    sig_spec_OUTPUT(sig_dsp_SVF, high),
    sig_spec_OUTPUT(sig_dsp_SVF, notch),
    sig_spec_OUTPUT(sig_dsp_SVF, peak),
    sig_spec_OUTPUT(sig_dsp_SVF, all)
};

const struct sig_spec_Signal sig_dsp_SVF_spec = {
    .name = "sig.dsp.svf",
    .size = sizeof(struct sig_dsp_SVF),
    .inputs = sig_dsp_SVF_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_SVF_inputs),
    .outputs = sig_dsp_SVF_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_SVF_outputs),
    .reset = sig_dsp_SVF_reset,
    .generate = sig_dsp_SVF_generate
};

struct sig_dsp_SVF* sig_dsp_SVF_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_SVF_spec, status);
}

void sig_dsp_SVF_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_SVF* self = (struct sig_dsp_SVF*) signal;
    sig_filter_SVF_init(&self->state);
    self->previousFrequency = -1.0f;
    self->previousResonance = -1.0f;
}

void sig_dsp_SVF_generate(void* signal) {
    struct sig_dsp_SVF* self = (struct sig_dsp_SVF*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT lowOut = FLOAT_ARRAY(self->outputs.low);
    float* SIG_RESTRICT bandOut = FLOAT_ARRAY(self->outputs.band);
    float* SIG_RESTRICT highOut = FLOAT_ARRAY(self->outputs.high);
    float* SIG_RESTRICT notchOut = FLOAT_ARRAY(self->outputs.notch);
    float* SIG_RESTRICT peakOut = FLOAT_ARRAY(self->outputs.peak);
    float* SIG_RESTRICT allOut = FLOAT_ARRAY(self->outputs.all);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT freqIn = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT resIn = FLOAT_ARRAY(self->inputs.resonance);
    struct sig_filter_SVF state = self->state;
    float previousFrequency = self->previousFrequency;
    float previousResonance = self->previousResonance;

    for (size_t i = 0; i < blockSize; i++) {
        float frequency = freqIn[i];
        float resonance = resIn[i];

        sig_dsp_SVF_updateCoefficients(&state, frequency, resonance,
            sampleRate, &previousFrequency, &previousResonance);

        struct sig_filter_SVF_Taps taps;
        sig_filter_SVF_generate(&state, in[i], &taps);
        float k = state.k;
        float input = taps.input;
        float band = taps.band;
        float low = taps.low;
        lowOut[i] = low;
        bandOut[i] = band;
        highOut[i] = sig_filter_svf_highPass(input, band, low, k);
        notchOut[i] = sig_filter_svf_notch(input, band, low, k);
        peakOut[i] = sig_filter_svf_peak(input, band, low, k);
        allOut[i] = sig_filter_svf_allPass(input, band, low, k);
    }

    self->state = state;
    self->previousFrequency = previousFrequency;
    self->previousResonance = previousResonance;
}

void sig_dsp_SVF_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SVF* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_SVFLowPass_inputs[] = {
    sig_spec_INPUT(sig_dsp_SVFLowPass, source, 0.0f),
    sig_spec_INPUT(sig_dsp_SVFLowPass, frequency, sig_DEFAULT_FILTER_FREQUENCY),
    sig_spec_INPUT(sig_dsp_SVFLowPass, resonance, 0.0f)
};

static const struct sig_spec_Port sig_dsp_SVFLowPass_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_SVFLowPass, main)
};

const struct sig_spec_Signal sig_dsp_SVFLowPass_spec = {
    .name = "sig.dsp.svfLowPass",
    .size = sizeof(struct sig_dsp_SVFLowPass),
    .inputs = sig_dsp_SVFLowPass_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_SVFLowPass_inputs),
    .outputs = sig_dsp_SVFLowPass_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_SVFLowPass_outputs),
    .reset = sig_dsp_SVFLowPass_reset,
    .generate = sig_dsp_SVFLowPass_generate
};

struct sig_dsp_SVFLowPass* sig_dsp_SVFLowPass_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context,
        &sig_dsp_SVFLowPass_spec, status);
}

void sig_dsp_SVFLowPass_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_SVFLowPass* self = (struct sig_dsp_SVFLowPass*) signal;
    sig_filter_SVF_init(&self->state);
    self->previousFrequency = -1.0f;
    self->previousResonance = -1.0f;
}

void sig_dsp_SVFLowPass_generate(void* signal) {
    struct sig_dsp_SVFLowPass* self = (struct sig_dsp_SVFLowPass*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT freqIn = FLOAT_ARRAY(self->inputs.frequency);
    const float* SIG_RESTRICT resIn = FLOAT_ARRAY(self->inputs.resonance);

    struct sig_filter_SVF state = self->state;
    float previousFrequency = self->previousFrequency;
    float previousResonance = self->previousResonance;

    for (size_t i = 0; i < blockSize; i++) {
        float frequency = freqIn[i];
        float resonance = resIn[i];

        sig_dsp_SVF_updateCoefficients(&state, frequency, resonance,
            sampleRate, &previousFrequency, &previousResonance);

        struct sig_filter_SVF_Taps taps;
        sig_filter_SVF_generate(&state, in[i], &taps);
        out[i] = taps.low;
    }

    self->state = state;
    self->previousFrequency = previousFrequency;
    self->previousResonance = previousResonance;
}

void sig_dsp_SVFLowPass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SVFLowPass* self) {
    sig_Signal_destroy(allocator, self);
}


static void sig_dsp_prepareDelayLine(const struct sig_Signal* signal,
    struct sig_DelayLine** delayLine,
    struct sig_Allocator** delayLineAllocator, float maxDelayTime,
    struct sig_SignalContext* context, struct sig_Status* status) {
    // Interpolation reads up to two samples past the delay.
    const float length = ceilf(
        maxDelayTime * context->audioSettings->sampleRate) + 2.0f;
    const float maxLength = (float) (SIZE_MAX / (2 * sizeof(float)));
    if (!(maxDelayTime >= 0.0f && length < maxLength)) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return;
    }

    const struct sig_MemoryRequest request = {
        .signal = signal,
        .name = "delayLine",
        .size = sig_DelayLine_size((size_t) length)
    };
    struct sig_Allocator* allocator = sig_SignalContext_chooseAllocator(
        context, &request, status);
    if (allocator == NULL) {
        return;
    }

    *delayLine = sig_DelayLine_new(allocator, (size_t) length, status);
    *delayLineAllocator = *delayLine == NULL ? NULL : allocator;
}

static void sig_dsp_releaseDelayLine(struct sig_DelayLine** delayLine,
    struct sig_Allocator** delayLineAllocator) {
    if (*delayLineAllocator != NULL) {
        sig_DelayLine_destroy(*delayLineAllocator, *delayLine);
        *delayLine = NULL;
        *delayLineAllocator = NULL;
    }
}

static void sig_dsp_resetDelayLine(struct sig_DelayLine** delayLine,
    struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context) {
    if (delayLineAllocator != NULL) {
        sig_DelayLine_init(*delayLine);
    } else if (*delayLine == NULL) {
        *delayLine = context->oneSampleDelayLine;
    }
}

static const struct sig_spec_Port sig_dsp_Delay_inputs[] = {
    sig_spec_INPUT(sig_dsp_Delay, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Delay, delayTime, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Delay, maxDelayTime, sig_DEFAULT_MAX_DELAY_TIME)
};

static const struct sig_spec_Port sig_dsp_Delay_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Delay, main)
};

const struct sig_spec_Signal sig_dsp_Delay_spec = {
    .name = "sig.dsp.delay",
    .size = sizeof(struct sig_dsp_Delay),
    .inputs = sig_dsp_Delay_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Delay_inputs),
    .outputs = sig_dsp_Delay_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Delay_outputs),
    .prepare = sig_dsp_Delay_prepare,
    .release = sig_dsp_Delay_release,
    .reset = sig_dsp_Delay_reset,
    .generate = sig_dsp_Delay_generate
};

struct sig_dsp_Delay* sig_dsp_Delay_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Delay_spec, status);
}

void sig_dsp_Delay_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    struct sig_dsp_Delay* self = (struct sig_dsp_Delay*) signal;
    sig_dsp_prepareDelayLine(&self->signal, &self->delayLine,
        &self->delayLineAllocator, self->parameters.maxDelayTime, context,
        status);
}

void sig_dsp_Delay_release(void* signal) {
    struct sig_dsp_Delay* self = (struct sig_dsp_Delay*) signal;
    sig_dsp_releaseDelayLine(&self->delayLine, &self->delayLineAllocator);
}

void sig_dsp_Delay_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Delay* self = (struct sig_dsp_Delay*) signal;
    sig_dsp_resetDelayLine(&self->delayLine, self->delayLineAllocator,
        context);
}

extern inline void sig_dsp_Delay_read(struct sig_dsp_Delay* self,
    float source, size_t i) {
    float delayTime = FLOAT_ARRAY(self->inputs.delayTime)[i];

    FLOAT_ARRAY(self->outputs.main)[i] = sig_DelayLine_cubicReadAtTime(
        self->delayLine,
        source,
        delayTime,
        self->signal.audioSettings->sampleRate);
}

void sig_dsp_Delay_generate(void* signal) {
    struct sig_dsp_Delay* self = (struct sig_dsp_Delay*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT delayTime = FLOAT_ARRAY(self->inputs.delayTime);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float sampleRate = self->signal.audioSettings->sampleRate;

    for (size_t i = 0; i < blockSize; i++) {
        float source = in[i];
        out[i] = sig_DelayLine_cubicReadAtTime(
            self->delayLine,
            source,
            delayTime[i],
            sampleRate);
        sig_DelayLine_write(self->delayLine, source);
    }
}

void sig_dsp_Delay_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Delay* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_DelayTap_inputs[] = {
    sig_spec_INPUT(sig_dsp_Delay, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Delay, delayTime, 0.0f)
};

const struct sig_spec_Signal sig_dsp_DelayTap_spec = {
    .name = "sig.dsp.delayTap",
    .size = sizeof(struct sig_dsp_Delay),
    .inputs = sig_dsp_DelayTap_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_DelayTap_inputs),
    .outputs = sig_dsp_Delay_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Delay_outputs),
    .reset = sig_dsp_DelayTap_reset,
    .generate = sig_dsp_DelayTap_generate
};

struct sig_dsp_Delay* sig_dsp_DelayTap_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_DelayTap_spec, status);
}

void sig_dsp_DelayTap_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Delay* self = (struct sig_dsp_Delay*) signal;
    // TODO: Improve buffer management throughout Signaletic.
    if (self->delayLine == NULL) {
        self->delayLine = context->oneSampleDelayLine;
    }
}

void sig_dsp_DelayTap_generate(void* signal) {
    struct sig_dsp_Delay* self = (struct sig_dsp_Delay*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float maxDelayLength = (float) self->delayLine->buffer->length;
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT delayTime = FLOAT_ARRAY(self->inputs.delayTime);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float sampleRate = self->signal.audioSettings->sampleRate;

    for (size_t i = 0; i < blockSize; i++) {
        if (delayTime[i] <= 0.0f) {
            out[i] = in[i];
            continue;
        }

        float readPos = delayTime[i] * sampleRate;
        if (readPos >= maxDelayLength) {
            readPos = maxDelayLength - 1.0f;
        }

        // The write position doesn't move while the tap is reading, so each
        // sample in the block is read from one position closer to it.
        out[i] = sig_DelayLine_cubicReadAt(self->delayLine,
            readPos - (float) i);
    }
}

void sig_dsp_DelayTap_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Delay* self) {
    // Don't destroy the delay line; it isn't owned.
    sig_dsp_Delay_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_DelayWrite_inputs[] = {
    sig_spec_INPUT(sig_dsp_DelayWrite, source, 0.0f)
};

static const struct sig_spec_Port sig_dsp_DelayWrite_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_DelayWrite, main)
};

const struct sig_spec_Signal sig_dsp_DelayWrite_spec = {
    .name = "sig.dsp.delayWrite",
    .size = sizeof(struct sig_dsp_DelayWrite),
    .inputs = sig_dsp_DelayWrite_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_DelayWrite_inputs),
    .outputs = sig_dsp_DelayWrite_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_DelayWrite_outputs),
    .reset = sig_dsp_DelayWrite_reset,
    .generate = sig_dsp_DelayWrite_generate
};

struct sig_dsp_DelayWrite* sig_dsp_DelayWrite_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_DelayWrite_spec,
        status);
}

void sig_dsp_DelayWrite_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_DelayWrite* self = (struct sig_dsp_DelayWrite*) signal;
    // TODO: Improve buffer management throughout Signaletic.
    if (self->delayLine == NULL) {
        self->delayLine = context->oneSampleDelayLine;
    }
}

void sig_dsp_DelayWrite_generate(void* signal) {
    struct sig_dsp_DelayWrite* self = (struct sig_dsp_DelayWrite*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);

    for (size_t i = 0; i < blockSize; i++) {
        sig_DelayLine_write(self->delayLine, in[i]);
    }

}

void sig_dsp_DelayWrite_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DelayWrite* self) {
    // Don't destroy the delay line; it isn't owned.
    sig_Signal_destroy(allocator, self);
}


// TODO: Resolve duplication with sig_dsp_Delay
static const struct sig_spec_Port sig_dsp_Comb_inputs[] = {
    sig_spec_INPUT(sig_dsp_Comb, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Comb, delayTime, 0.0f),
    sig_spec_INPUT(sig_dsp_Comb, feedbackGain, 0.0f),
    sig_spec_INPUT(sig_dsp_Comb, lpfCoefficient, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Comb, maxDelayTime, sig_DEFAULT_MAX_DELAY_TIME)
};

static const struct sig_spec_Port sig_dsp_Comb_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Comb, main)
};

const struct sig_spec_Signal sig_dsp_Comb_spec = {
    .name = "sig.dsp.comb",
    .size = sizeof(struct sig_dsp_Comb),
    .inputs = sig_dsp_Comb_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Comb_inputs),
    .outputs = sig_dsp_Comb_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Comb_outputs),
    .prepare = sig_dsp_Comb_prepare,
    .release = sig_dsp_Comb_release,
    .reset = sig_dsp_Comb_reset,
    .generate = sig_dsp_Comb_generate
};

struct sig_dsp_Comb* sig_dsp_Comb_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Comb_spec, status);
}

void sig_dsp_Comb_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    struct sig_dsp_Comb* self = (struct sig_dsp_Comb*) signal;
    sig_dsp_prepareDelayLine(&self->signal, &self->delayLine,
        &self->delayLineAllocator, self->parameters.maxDelayTime, context,
        status);
}

void sig_dsp_Comb_release(void* signal) {
    struct sig_dsp_Comb* self = (struct sig_dsp_Comb*) signal;
    sig_dsp_releaseDelayLine(&self->delayLine, &self->delayLineAllocator);
}

void sig_dsp_Comb_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Comb* self = (struct sig_dsp_Comb*) signal;
    sig_dsp_resetDelayLine(&self->delayLine, self->delayLineAllocator,
        context);
    self->previousSample = 0.0f;
}

void sig_dsp_Comb_generate(void* signal) {
    struct sig_dsp_Comb* self = (struct sig_dsp_Comb*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float maxDelayLength = (float) self->delayLine->buffer->length;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT feedbackGainIn = FLOAT_ARRAY(self->inputs.feedbackGain);
    const float* SIG_RESTRICT delayTimeIn = FLOAT_ARRAY(self->inputs.delayTime);
    const float* SIG_RESTRICT lpfCoefficientIn = FLOAT_ARRAY(self->inputs.lpfCoefficient);

    float previousSample = self->previousSample;

    for (size_t i = 0; i < blockSize; i++) {
        float source = in[i];
        float feedbackGain = feedbackGainIn[i];
        float delayTime = delayTimeIn[i];
        float lpfCoefficient = lpfCoefficientIn[i];
        float readPos = (delayTime * sampleRate);
        if (readPos >= maxDelayLength) {
            readPos = maxDelayLength - 1;
        }

        float read = sig_DelayLine_linearReadAt(self->delayLine, readPos);
        previousSample = sig_filter_onepole(read, previousSample,
            lpfCoefficient);
        float toWrite = sig_DelayLine_feedback(source, previousSample,
            feedbackGain);
        sig_DelayLine_write(self->delayLine, toWrite);
        out[i] = read;
    }

    self->previousSample = previousSample;
}

void sig_dsp_Comb_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Comb* self) {
    sig_Signal_destroy(allocator, self);
}


// TODO: Resolve duplication with sig_dsp_Delay and Comb
static const struct sig_spec_Port sig_dsp_Allpass_inputs[] = {
    sig_spec_INPUT(sig_dsp_Allpass, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Allpass, delayTime, 0.0f),
    sig_spec_INPUT(sig_dsp_Allpass, g, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Allpass, maxDelayTime,
        sig_DEFAULT_MAX_DELAY_TIME)
};

static const struct sig_spec_Port sig_dsp_Allpass_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Allpass, main)
};

const struct sig_spec_Signal sig_dsp_Allpass_spec = {
    .name = "sig.dsp.allpass",
    .size = sizeof(struct sig_dsp_Allpass),
    .inputs = sig_dsp_Allpass_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Allpass_inputs),
    .outputs = sig_dsp_Allpass_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Allpass_outputs),
    .prepare = sig_dsp_Allpass_prepare,
    .release = sig_dsp_Allpass_release,
    .reset = sig_dsp_Allpass_reset,
    .generate = sig_dsp_Allpass_generate
};

struct sig_dsp_Allpass* sig_dsp_Allpass_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Allpass_spec, status);
}

void sig_dsp_Allpass_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    struct sig_dsp_Allpass* self = (struct sig_dsp_Allpass*) signal;
    sig_dsp_prepareDelayLine(&self->signal, &self->delayLine,
        &self->delayLineAllocator, self->parameters.maxDelayTime, context,
        status);
}

void sig_dsp_Allpass_release(void* signal) {
    struct sig_dsp_Allpass* self = (struct sig_dsp_Allpass*) signal;
    sig_dsp_releaseDelayLine(&self->delayLine, &self->delayLineAllocator);
}

void sig_dsp_Allpass_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Allpass* self = (struct sig_dsp_Allpass*) signal;
    sig_dsp_resetDelayLine(&self->delayLine, self->delayLineAllocator,
        context);
}

void sig_dsp_Allpass_generate(void* signal) {
    struct sig_dsp_Allpass* self = (struct sig_dsp_Allpass*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float maxDelayLength = (float) self->delayLine->buffer->length;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT delayTimeIn = FLOAT_ARRAY(self->inputs.delayTime);
    const float* SIG_RESTRICT gIn = FLOAT_ARRAY(self->inputs.g);

    for (size_t i = 0; i < blockSize; i++) {
        float source = in[i];
        float delayTime = delayTimeIn[i];
        float g = gIn[i];
        float readPos = (delayTime * sampleRate);
        if (readPos >= maxDelayLength) {
            readPos = maxDelayLength - 1;
        }

        if (delayTime <= 0.0f || g == 0.0f) {
            out[i] = source;
        } else {
            out[i] = sig_DelayLine_linearAllpass(
                self->delayLine, source, readPos, g);
        }
    }
}

void sig_dsp_Allpass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Allpass* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Chorus_inputs[] = {
    sig_spec_INPUT(sig_dsp_Chorus, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Chorus, delayTime, 0.0f),
    sig_spec_INPUT(sig_dsp_Chorus, speed, 1.0f),
    sig_spec_INPUT(sig_dsp_Chorus, width, 0.0f),
    sig_spec_INPUT(sig_dsp_Chorus, feedbackGain, 0.0f),
    sig_spec_INPUT(sig_dsp_Chorus, feedforwardGain, 1.0f),
    sig_spec_INPUT(sig_dsp_Chorus, blend, 1.0f),
    sig_spec_PARAMETER(sig_dsp_Chorus, maxDelayTime, sig_DEFAULT_MAX_DELAY_TIME)
};

static const struct sig_spec_Port sig_dsp_Chorus_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Chorus, main),
    sig_spec_OUTPUT(sig_dsp_Chorus, modulator)
};

const struct sig_spec_Signal sig_dsp_Chorus_spec = {
    .name = "sig.dsp.chorus",
    .size = sizeof(struct sig_dsp_Chorus),
    .inputs = sig_dsp_Chorus_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Chorus_inputs),
    .outputs = sig_dsp_Chorus_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Chorus_outputs),
    .prepare = sig_dsp_Chorus_prepare,
    .release = sig_dsp_Chorus_release,
    .reset = sig_dsp_Chorus_reset,
    .generate = sig_dsp_Chorus_generate
};

struct sig_dsp_Chorus* sig_dsp_Chorus_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Chorus_spec, status);
}

void sig_dsp_Chorus_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status) {
    struct sig_dsp_Chorus* self = (struct sig_dsp_Chorus*) signal;
    sig_dsp_prepareDelayLine(&self->signal, &self->delayLine,
        &self->delayLineAllocator, self->parameters.maxDelayTime, context,
        status);
}

void sig_dsp_Chorus_release(void* signal) {
    struct sig_dsp_Chorus* self = (struct sig_dsp_Chorus*) signal;
    sig_dsp_releaseDelayLine(&self->delayLine, &self->delayLineAllocator);
}

void sig_dsp_Chorus_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Chorus* self = (struct sig_dsp_Chorus*) signal;
    sig_dsp_resetDelayLine(&self->delayLine, self->delayLineAllocator,
        context);
    sig_osc_FastLFSine_init(&self->modulator,
        self->signal.audioSettings->sampleRate);
    self->previousFixedOutput = 0.0f;
    self->previousModulatedOutput = 0.0f;
}

void sig_dsp_Chorus_generate(void* signal) {
    struct sig_dsp_Chorus* self = (struct sig_dsp_Chorus*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sampleRate = self->signal.audioSettings->sampleRate;
    const float sampleDuration = 1.0f / sampleRate;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT modulatorOut = FLOAT_ARRAY(self->outputs.modulator);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT delayTimeIn = FLOAT_ARRAY(self->inputs.delayTime);
    const float* SIG_RESTRICT speedIn = FLOAT_ARRAY(self->inputs.speed);
    const float* SIG_RESTRICT widthIn = FLOAT_ARRAY(self->inputs.width);
    const float* SIG_RESTRICT feedbackGainIn = FLOAT_ARRAY(self->inputs.feedbackGain);
    const float* SIG_RESTRICT feedforwardGainIn = FLOAT_ARRAY(self->inputs.feedforwardGain);
    const float* SIG_RESTRICT blendIn = FLOAT_ARRAY(self->inputs.blend);

    struct sig_osc_FastLFSine modulator = self->modulator;
    float previousFixedOutput = self->previousFixedOutput;
    float previousModulatedOutput = self->previousModulatedOutput;

    for (size_t i = 0; i < blockSize; i++) {
        float source = in[i];
        float delayTime = delayTimeIn[i];
        float speed = speedIn[i];
        float width = widthIn[i];
        float feedbackGain = feedbackGainIn[i];
        float feedforwardGain = feedforwardGainIn[i];
        float blend = blendIn[i];

        sig_osc_FastLFSine_setFrequencyFast(&modulator, speed);
        sig_osc_FastLFSine_generate(&modulator);
        modulatorOut[i] = modulator.sinZ;

        // TODO: Add one pole low pass filters in both the feedback and
        // feedforward lines to support echo.

        float fixedRead = sig_DelayLine_allpassReadAtTime(self->delayLine,
            source, delayTime, sampleRate,
            previousFixedOutput);
        previousFixedOutput = fixedRead;

        float toWrite = source - (fixedRead * feedbackGain);
        sig_DelayLine_write(self->delayLine, toWrite);

        // The modulator can sweep the delay time through zero, so the current
        // sample is written before this read. Every delay is therefore one
        // sample further back in the delay line.
        float modulatedDelayTime = modulator.sinZ * width + delayTime;
        float modulatedRead = modulatedDelayTime <= 0.0f ? toWrite :
            sig_DelayLine_allpassReadAtTime(self->delayLine, toWrite,
                modulatedDelayTime + sampleDuration, sampleRate,
                previousModulatedOutput);
        previousModulatedOutput = modulatedRead;
        float feedforwardSample = modulatedRead * feedforwardGain;
        float output = (toWrite * blend) + feedforwardSample;

        // TODO: What kind of gain staging should we do here?
        // It seems likely that we can have up to 3x gain depending on
        // the values of feedbackGain, feedforwardGain, and blend.
        out[i] = sig_fastTanhf(output / 3.0f);
    }

    self->modulator = modulator;
    self->previousFixedOutput = previousFixedOutput;
    self->previousModulatedOutput = previousModulatedOutput;
}

void sig_dsp_Chorus_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Chorus* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_LinearXFade_inputs[] = {
    sig_spec_INPUT(sig_dsp_LinearXFade, left, 0.0f),
    sig_spec_INPUT(sig_dsp_LinearXFade, right, 0.0f),
    sig_spec_INPUT(sig_dsp_LinearXFade, mix, 0.0f)
};

static const struct sig_spec_Port sig_dsp_LinearXFade_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_LinearXFade, main)
};

const struct sig_spec_Signal sig_dsp_LinearXFade_spec = {
    .name = "sig.dsp.linearXFade",
    .size = sizeof(struct sig_dsp_LinearXFade),
    .inputs = sig_dsp_LinearXFade_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_LinearXFade_inputs),
    .outputs = sig_dsp_LinearXFade_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_LinearXFade_outputs),
    .generate = sig_dsp_LinearXFade_generate
};

struct sig_dsp_LinearXFade* sig_dsp_LinearXFade_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_LinearXFade_spec,
        status);
}

void sig_dsp_LinearXFade_generate(void* signal) {
    struct sig_dsp_LinearXFade* self = (struct sig_dsp_LinearXFade*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT left = FLOAT_ARRAY(self->inputs.left);
    const float* SIG_RESTRICT right = FLOAT_ARRAY(self->inputs.right);
    const float* SIG_RESTRICT mix = FLOAT_ARRAY(self->inputs.mix);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_mix_linearXFade(left[i], right[i], mix[i]);
    }
}

void sig_dsp_LinearXFade_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_LinearXFade* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_Calibrator_inputs[] = {
    sig_spec_INPUT(sig_dsp_Calibrator, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Calibrator, gate, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Calibrator_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Calibrator, main)
};

const struct sig_spec_Signal sig_dsp_Calibrator_spec = {
    .name = "sig.dsp.calibrator",
    .size = sizeof(struct sig_dsp_Calibrator),
    .inputs = sig_dsp_Calibrator_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Calibrator_inputs),
    .outputs = sig_dsp_Calibrator_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Calibrator_outputs),
    .reset = sig_dsp_Calibrator_reset,
    .generate = sig_dsp_Calibrator_generate
};

struct sig_dsp_Calibrator* sig_dsp_Calibrator_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_Calibrator_spec,
        status);
}

extern inline void sig_dsp_Calibrator_Node_init(
    struct sig_dsp_Calibrator_Node* nodes,
    float_array_ptr targetValues, size_t numNodes) {
    for (size_t i = 0; i < numNodes; i++) {
        struct sig_dsp_Calibrator_Node* node = &nodes[i];
        node->target = node->avg = FLOAT_ARRAY(targetValues)[i];
        node->numSamplesRecorded = 0;
        node->min = INFINITY;
        node->max = -INFINITY;
        node->sum = 0.0f;
        node->diff = 0.0f;
    }
}

void sig_dsp_Calibrator_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Calibrator* self = (struct sig_dsp_Calibrator*) signal;

    self->previousGate = 0.0f;
    self->stage = 0;

    float targetValues[sig_dsp_Calibrator_NUM_STAGES] =
        sig_dsp_Calibrator_TARGET_VALUES;
    sig_dsp_Calibrator_Node_init(self->nodes,
        targetValues, sig_dsp_Calibrator_NUM_STAGES);
}

extern inline size_t sig_dsp_Calibrator_locateIntervalForValue(
    float x, struct sig_dsp_Calibrator_Node* nodes,
    size_t numNodes) {
    size_t lastNodeIdx = numNodes - 1;
    size_t intervalEndIdx = lastNodeIdx;
    for (size_t i = 0; i < lastNodeIdx - 1; i++) {
        size_t nextIdx = i + 1;
        struct sig_dsp_Calibrator_Node nextState = nodes[nextIdx];
        if (x < nextState.avg) {
            intervalEndIdx = nextIdx;
            break;
        }
    }

    return intervalEndIdx;
}

extern inline float sig_dsp_Calibrator_extrapolate(float x,
    const struct sig_dsp_Calibrator_Node* nearest,
    const struct sig_dsp_Calibrator_Node* interval) {
    float slope = (interval[1].target - interval[0].target) /
        (interval[1].avg - interval[0].avg);
    bool isPlausible = slope > sig_dsp_Calibrator_MIN_SLOPE &&
        slope < sig_dsp_Calibrator_MAX_SLOPE;

    return nearest->target + (x - nearest->avg) * (isPlausible ? slope : 1.0f);
}

extern inline float sig_dsp_Calibrator_fitValueToCalibrationData(
    float x, struct sig_dsp_Calibrator_Node* nodes,
    size_t numNodes) {
        // Calibrate using piecewise linear fit from
        // readings sampled at 0.0, 1.0, 2.0, 3.0, 4.0 and 4.75V.
        // The ADC tops out slightly before 5 volts,
        // So 4.75V is 9 semitones above the fourth octave.

        if (x <= nodes[0].avg) {
            return sig_dsp_Calibrator_extrapolate(x, &nodes[0], &nodes[0]);
        }

        struct sig_dsp_Calibrator_Node* last = &nodes[numNodes - 1];
        if (x >= last->avg) {
            return sig_dsp_Calibrator_extrapolate(x, last, last - 1);
        }

        // Find the segment in which the current value is located.
        size_t intervalEndIdx = sig_dsp_Calibrator_locateIntervalForValue(x,
            nodes, numNodes);
        struct sig_dsp_Calibrator_Node start = nodes[intervalEndIdx - 1];
        struct sig_dsp_Calibrator_Node end = nodes[intervalEndIdx];

        // y is the interval values measured during the calibration process.
        float yk = start.avg;
        float ykplus1 = end.avg;

        // t is the target interval values.
        float tk = start.target;
        float tkplus1 = end.target;

        // Interpolate the calibrated value.
        return tk + ((tkplus1 - tk) / (ykplus1 - yk)) * (x - yk);
};

void sig_dsp_Calibrator_generate(void* signal) {
    struct sig_dsp_Calibrator* self = (struct sig_dsp_Calibrator*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT sourceIn = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT gateIn = FLOAT_ARRAY(self->inputs.gate);

    for (size_t i = 0; i < blockSize; i++) {
        float source = sourceIn[i];
        float gate = gateIn[i];
        size_t stage = self->stage;
        struct sig_dsp_Calibrator_Node* node = &self->nodes[stage];

        if (gate <= 0.0f && self->previousGate > 0.0f) {
            // Gate is low; recording has just stopped.
            // Calculate offset by discarding the highest and lowest values,
            // and then averaging the rest. If there are no others,
            // average all of the values.
            size_t numSamplesAveraged = node->numSamplesRecorded;
            if (numSamplesAveraged > 2) {
                node->sum -= node->min;
                node->sum -= node->max;
                numSamplesAveraged -= 2;
            }
            node->avg = node->sum / numSamplesAveraged;
            node->diff = -(node->target - node->avg);
            self->stage = (stage + 1) % sig_dsp_Calibrator_NUM_STAGES;
        } else if (gate > 0.0f) {
            // Gate is high; we're recording.
            if (self->previousGate <= 0.0f) {
                // Recording has just started. Discard the last one.
                node->numSamplesRecorded = 0;
                node->min = INFINITY;
                node->max = -INFINITY;
                node->sum = 0.0f;
            }

            node->sum += source;
            node->numSamplesRecorded++;

            if (source < node->min) {
                node->min = source;
            }

            if (source > node->max) {
                node->max = source;
            }
        }

        float px = sig_dsp_Calibrator_fitValueToCalibrationData(source,
            self->nodes, sig_dsp_Calibrator_NUM_STAGES);
        out[i] = px;

        self->previousGate = gate;
    }
}

void sig_dsp_Calibrator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Calibrator* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_dsp_SineWavefolder_inputs[] = {
    sig_spec_INPUT(sig_dsp_SineWavefolder, source, 0.0f),
    sig_spec_INPUT(sig_dsp_SineWavefolder, gain, 1.0f),
    sig_spec_INPUT(sig_dsp_SineWavefolder, factor, 0.0f)
};

static const struct sig_spec_Port sig_dsp_SineWavefolder_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_SineWavefolder, main)
};

const struct sig_spec_Signal sig_dsp_SineWavefolder_spec = {
    .name = "sig.dsp.sineWavefolder",
    .size = sizeof(struct sig_dsp_SineWavefolder),
    .inputs = sig_dsp_SineWavefolder_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_SineWavefolder_inputs),
    .outputs = sig_dsp_SineWavefolder_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_SineWavefolder_outputs),
    .generate = sig_dsp_SineWavefolder_generate
};

struct sig_dsp_SineWavefolder* sig_dsp_SineWavefolder_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_SineWavefolder_spec,
        status);
}

void sig_dsp_SineWavefolder_generate(void* signal) {
    struct sig_dsp_SineWavefolder* self =
        (struct sig_dsp_SineWavefolder*) signal;

    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT gain = FLOAT_ARRAY(self->inputs.gain);
    const float* SIG_RESTRICT factor = FLOAT_ARRAY(self->inputs.factor);
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = sig_shape_sineWavefolder(in[i], gain[i], factor[i]);
    }
}

void sig_dsp_SineWavefolder_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SineWavefolder* self) {
    sig_Signal_destroy(allocator, self);
}


static const struct sig_spec_Port sig_dsp_NoiseGate_inputs[] = {
    sig_spec_INPUT(sig_dsp_NoiseGate, source, 0.0f),
    sig_spec_INPUT(sig_dsp_NoiseGate, threshold, 0.0f),
    sig_spec_PARAMETER(sig_dsp_NoiseGate, scale, 1.0f),
    sig_spec_PARAMETER(sig_dsp_NoiseGate, offset, 0.0f)
};

static const struct sig_spec_Port sig_dsp_NoiseGate_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_NoiseGate, main)
};

const struct sig_spec_Signal sig_dsp_NoiseGate_spec = {
    .name = "sig.dsp.noiseGate",
    .size = sizeof(struct sig_dsp_NoiseGate),
    .inputs = sig_dsp_NoiseGate_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_NoiseGate_inputs),
    .outputs = sig_dsp_NoiseGate_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_NoiseGate_outputs),
    .generate = sig_dsp_NoiseGate_generate
};

struct sig_dsp_NoiseGate* sig_dsp_NoiseGate_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_NoiseGate_spec,
        status);
}

void sig_dsp_NoiseGate_generate(void* signal) {
    struct sig_dsp_NoiseGate* self = (struct sig_dsp_NoiseGate*) signal;

    const float scale = self->parameters.scale;
    const float offset = self->parameters.offset;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT in = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT threshold = FLOAT_ARRAY(self->inputs.threshold);
    for (size_t i = 0; i < blockSize; i++) {
        float source = in[i];

        float sample = fabsf(source) >= threshold[i] ?
            source * scale + offset : 0.0f;
        out[i] = sample;
    }
}

void sig_dsp_NoiseGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_NoiseGate* self) {
    sig_Signal_destroy(allocator, self);
}
