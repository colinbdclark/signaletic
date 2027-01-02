/*! \file libsignaletic.h
    \brief The core Signaletic library.

    Signaletic is music signal processing library designed for use
    in embedded environments and Web Assembly.
*/

#ifndef LIBSIGNALETIC_H
#define LIBSIGNALETIC_H

#include <math.h> // Included here for use by the inline function definitions.

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h> // For size_t, offsetof
#include <stdbool.h>
#include <stdint.h> // For int32_t, uint32_t

// Macro for the restrict keyword for
// C++ and C compilers that support it.
#if defined(__cplusplus)
    #if defined(__GNUC__) || defined(__clang__)
        #define SIG_RESTRICT __restrict__
    #elif defined(_MSC_VER)
        #define SIG_RESTRICT __restrict
    #else
        #define SIG_RESTRICT
    #endif
#else
    #if __STDC_VERSION__ >= 199901L
        #define SIG_RESTRICT restrict
    #elif defined(__GNUC__) || defined(__clang__)
        #define SIG_RESTRICT __restrict__
    #else
        #define SIG_RESTRICT
    #endif
#endif

// This typedef is necessary because Emscripten's
// WebIDL binder is unable to produce viable
// (i.e. performant and bug-free) bindings for
// array pointers. As a result, for Emscripten
// we handle float arrays as void pointers instead,
// so that we can do manual deferencing on the
// JavaScript side of the universe.
// As a result, all float* variables in Signaletic
// in public interface must use this type instead.
#ifdef __EMSCRIPTEN__
    typedef void* float_array_ptr;
    #define FLOAT_ARRAY(array) ((float*)array)
#else
    typedef float* float_array_ptr;
    #define FLOAT_ARRAY(array) array
#endif

#define sig_PI 3.14159265358979323846f
#define sig_TWOPI 6.283185307179586f
#define sig_RECIP_TWOPI 0.159154943091895f
#define sig_LOG0_001 (-6.907755278982137f)
#define sig_LOG2 0.6931471805599453f
#define sig_FREQ_C4 261.6256f

/**
 * @brief The default frequency for audio rate oscillators.
 */
#define sig_DEFAULT_OSCILLATOR_FREQUENCY 440.0f

/**
 * @brief The default filter cutoff frequency.
 */
#define sig_DEFAULT_FILTER_FREQUENCY 1000.0f

/**
 * @brief The default length of a delay line in seconds.
 */
#define sig_DEFAULT_MAX_DELAY_TIME 0.2f

/**
 * Returns the smaller of two floating point arguments.
 *
 * ARM-optimized 32-bit floating point implementation
 * from DaisySP (Copyright 2020 Electrosmith, Corp),
 * written by Stephen McCaul.
 * https://github.com/electro-smith/DaisySP/blob/master/Source/Utility/dsp.h
 *
 * @param a the first value to compare
 * @param b the second value to compare
 * @return the samller of the two arguments
*/
inline float sig_fminf(float a, float b);

/**
 * Returns the larger of two floating point arguments.
 *
 * ARM-optimized 32-bit floating point implementation
 * from DaisySP written by Stephen McCaul.
 * https://github.com/electro-smith/DaisySP/blob/master/Source/Utility/dsp.h
 *
 * @param a the first value to compare
 * @param b the second value to compare
 * @return the larger of the two arguments
*/
inline float sig_fmaxf(float a, float b);

/**
 * Clamps the value between the specified minimum and maximum.
 *
 * @param value the sample to clamp
 * @param min the minimum value
 * @param max the maximum value
 * @return the clamped value
 */
inline float sig_clamp(float value, float min, float max);

/**
 * @brief Rounds a value to the nearest whole number if it is within a
 * tolerance threshold.
 *
 * @param value the value to snap
 * @param tolerance how close the value must be to a whole number to snap
 * @return the nearest whole number, or the value
 */
inline float sig_detent(float value, float tolerance);

/**
 * @brief Computes the fractional part of a value,
 * wrapped to the range 0.0-1.0.
 * This is useful as a faster alternative to sig_flooredfmodf
 * for phase normalization.
 *
 * @param x the input value
 * @return float the wrapped fractional part (>= 0.0 and < 1.0)
 */
inline float sig_fastMod1f(float x);

/**
 * @brief Computes the remainder of the floored division of two arguments.
 * This is useful when implementing through zero wrap arounds.
 * See https://en.wikipedia.org/wiki/Modulo#Variants_of_the_definition
 * for more information.
 *
 * @param num the numerator
 * @param denom the denominator
 * @return float the remainder of the floored division operation
 */
inline float sig_flooredfmodf(float num, float denom);

/**
 * Generates a random float between 0.0 and 1.0
 * using the global default xoshiro128+ generator.
 *
 * @return a random value
 */
float sig_randf(void);

/**
 * @brief Seeds the global default generator used by sig_randf.
 *
 * @param seed the seed value
 */
void sig_randf_seed(uint32_t seed);

/**
 * @brief A fast tanh approximation
 *
 * @param x floating point value representing a hyperbolic angle
 * @return float the hyperbolic tangent of x
 */
inline float sig_fastTanhf(float x);

/**
 * @brief Linearly maps a value from one range to another, clamping
 * out of range values to the min and max.
 *
 * Ranges can be reversed.
 *
 * @param value the value to map
 * @param fromMin the minimum of the current range
 * @param fromMax the maximum of the current range
 * @param toMin the minimum of the target range
 * @param toMax the maximum of the target range
 * @return float the mapped value
 */
inline float sig_linearMap(float value,
    float fromMin, float fromMax, float toMin, float toMax);

/**
 * Converts a unipolar floating point sample in the range 0.0 to 1.0
 * into to an unsigned 12-bit integer in the range 0 to 4095.
 *
 * This function does not clamp the sample.
 *
 * @param sample the floating point sample to convert
 * @return the sample converted to an unsigned 12-bit integer
 */
inline uint16_t sig_unipolarToUint12(float sample);

/**
 * Converts a bipolar floating point sample in the range -1.0 to 1.0
 * into to an unsigned 12-bit integer in the range 0 to 4095.
 *
 * This function does not clamp the sample.
 *
 * @param sample the floating point sample to convert
 * @return the sample converted to an unsigned 12-bit integer
 */
inline uint16_t sig_bipolarToUint12(float sample);

/**
 * Converts a bipolar floating point sample in the range -1.0 to 1.0
 * into to an unsigned 12-bit integer in the range 4095-0.
 *
 * This function does not clamp the sample.
 *
 * @param sample the floating point sample to convert
 * @return the sample converted to an unsigned 12-bit integer
 */
inline uint16_t sig_bipolarToInvUint12(float sample);

/**
 * Converts an unsigned 16-bit integer in the range 0-65536 to a
 * bipolar floating point sample in the range -1.0 to 1.0.
 *
 * This function does not clamp the sample.
 *
 * @param sample the unsigned 16-bit sample to convert
 * @return the sample converted to normalized floating point
 */
inline float sig_uint16ToBipolar(uint16_t sample);

/**
 * Converts an unsigned 16-bit integer in the range 0-65536 to a
 * unipolar floating point sample in the range 0.0 to 1.0.
 *
 * This function does not clamp the sample.
 *
 * @param sample the unsigned 16-bit sample to convert
 * @return the sample converted to normalized unipolar floating point
 */
inline float sig_uint16ToUnipolar(uint16_t sample);

/**
 * Converts an unsigned 16-bit integer in the range 65536-0 to a
 * bipolar floating point sample in the range -1.0 to 1.0.
 *
 * This function does not clamp the sample.
 *
 * @param sample the inverted unsigned 16-bit sample to convert
 * @return the sample converted to normalized floating point
 */
inline float sig_invUint16ToBipolar(uint16_t sample);

/**
 * Converts MIDI note numbers into frequencies in hertz.
 * This algorithm assumes A4 = 440 Hz = MIDI note #69.
 *
 * @param midiNum the MIDI note number to convert
 * @return the frequency in Hz of the note number
 */
float sig_midiToFreq(float midiNum);

/**
 * Converts frequencies in hertz to MIDI note numbers.
 * This algorithm assumes A4 = 440 Hz = MIDI note #69.
 *
 * @param frequency the frequency in hertz to convert
 * @return the MIDI note number corresponding to the frequency
 */
float sig_freqToMidi(float frequency);

/**
 * @brief Converts a floating point value that represents pitch in
 * a linear scale such as Eurorack-style volts/octave into a frequency in Hz.
 *
 * @param value the value to convert
 * @param middleFreq the frequency at the midpoint (e.g. 261.6256 for middle C4 at 0.0f)
 * @return float the frequency in hz
 */
float sig_linearToFreq(float value, float middleFreq);

/**
 * @brief Converts a frequency in Hz in to a linear volts per octave-style
 * floating point value.
 *
 * @param freq the frequency to convert
 * @param middleFreq the frequency at the midpoint (e.g. 261.6256 for middle C4 at 0.0f)
 * @return float the linear value
 */
float sig_freqToLinear(float freq, float middleFreq);

/**
 * @brief Sums all values in an array.
 *
 * @param values an array of floating point values
 * @param length the length of the array
 * @return float the sum of all values
 */
inline float sig_sum(float_array_ptr values, size_t length);

/**
 * @brief Returns the index of the smallest value in an array.
 *
 * @param values an array of floating point values
 * @param length the length of the warray
 * @return size_t the index to the smallest item in the array
 */
inline size_t sig_indexOfMin(float_array_ptr values, size_t length);

/**
 * @brief Returns the index of the largest value in an array.
 *
 * @param values an array of floating point values
 * @param length the length of the warray
 * @return size_t the index to the largest item in the array

 */
inline size_t sig_indexOfMax(float_array_ptr values, size_t length);

/**
 * Type definition for array fill functions.
 *
 * @param i the current index of the array
 * @param array the array being filled
 */
typedef float (*sig_array_filler)(size_t i, float_array_ptr array);

/**
 * A fill function that returns random floats.
 *
 * @param i unused
 * @param array unused
 */
float sig_randomFill(size_t i, float_array_ptr array);

/**
 * Fills an array of floats using the specified filler function.
 *
 * @param array the array to fill
 * @param length the lengthg of the array
 * @param filler a pointer to a fill function
 */
void sig_fill(float_array_ptr array, size_t length,
    sig_array_filler filler);

/**
 * Fills an array of floats with the specified value.
 *
 * @param value the value to fill the array with
 * @param array the array to fill
 * @param length the length of the array to fill
 **/
void sig_fillWithValue(float_array_ptr array, size_t length,
    float value);

/**
 * Fills an array of floats with zeroes.
 *
 * @param array the array to fill with silence
 * @param length the length of the array to fill
 **/
void sig_fillWithSilence(float_array_ptr array, size_t length);

/**
 * Interpolates a value from the specified lookup table
 * using linear interpolation. This implementation will
 * wrap to the beginning of the table if needed.
 *
 * @param idx an index into the table
 * @param table the table from which values around idx should be drawn and interpolated
 * @param length the length of the buffer
 * @return the interpolated value
 */
float sig_interpolate_linear(float idx, float_array_ptr table,
    size_t length);

/**
 * Interpolates a value from the specified lookup table
 * using Hermite cubic interpolation. This implementation will
 * wrap around at either boundary of the table if needed.
 *
 * Based on Laurent De Soras' implementation at:
 * http://www.musicdsp.org/showArchiveComment.php?ArchiveID=93
 *
 * @param idx an index into the table
 * @param table the table from which values around idx should be drawn and interpolated
 * @param length the length of the buffer
 * @return the interpolated value
 */
float sig_interpolate_cubic(float idx, float_array_ptr table, size_t length);

/**
 * @brief Returns the mean average of all values in the specified array.
 *
 * @param values an array of floating point values to average
 * @param length the number of values in the array
 * @return float the mean of all values
 */
inline float sig_filter_mean(float_array_ptr values, size_t length);

/**
 * @brief Returns the mean average of values in the array, after excluding the
 * largest and smallest values.
 *
 * @param values an array of floating point values to average
 * @param length the number of values in the array
 * @return float float the mean of all values
 */
inline float sig_filter_meanExcludeMinMax(float_array_ptr values, size_t length);

/**
 * @brief An exponential moving average filter that implements the formula
 * y[n] = a * x[n] + (1 - a) * y[n-1]
 *
 * @param current the current sample (i.e. x[n])
 * @param previous the previous output sample (i.e. y[n-1])
 * @param a the coefficient (between 0 and 1); values closer to 0 apply more filtering)
 * @return float the filtered sample (i.e. y[n])
 */
inline float sig_filter_ema(float current, float previous, float a);

/**
 * @brief A low pass one pole filter that implements the formula
 * y[n] = x[n] + a1 * (y[n-1] - x[n]).
 *
 * @param current the current sample (i.e. x[n])
 * @param previous the previous output sample (i.e. y[n-1])
 * @param a1 the feedback coefficient
 * @return float the filtered sample (i.e. y[n])
 */
inline float sig_filter_onepole(float current, float previous, float a1);

/**
 * @brief Calculates the high pass output of a low pass one pole filter.
 *
 * @param current the current sample
 * @param previousLow the filter's previous low pass output sample
 * @param a1 the feedback coefficient for the low pass filter
 * @return the high pass sample
 */
inline float sig_filter_onepole_highPass(float current, float previousLow,
    float a1);

/**
 * @brief Calculates a one pole filter feedback coefficient for the specified
 * cutoff frequency.
 *
 * @param frequency the cutoff frequency
 * @param sampleRate the current sample rate
 * @return float the feedback coefficient (a1)
 */
inline float sig_filter_onepole_calculateCoefficient(float frequency,
    float sampleRate);

/**
 * @brief Calculates a one pole filter feedback coefficient for a
 * 60 dB convergence time.
 *
 * @param time the time for the filter to converge on its source, in seconds
 * @param sampleRate the current sample rate
 * @return float the feedback coefficient (a1)
 */
inline float sig_filter_smooth_calculateCoefficient(float time,
    float sampleRate);

/**
 * @brief Removes DC offset by subtracting 1-pole LPF from the input.
 *
 * @param current the current sample
 * @param previousInput the previous input sample
 * @param previousOutput the previous output sample
 * @param r the filter coefficient
 * @return float the filtered sample
 */
inline float sig_filter_dcBlock(float current, float previousInput,
    float previousOutput, float r);

/**
 * @brief Calculates the R coefficient for a DC blocking filter.
 *
 * @param frequency the cutoff frequency of the filter
 * @param sampleRate the current sample rate
 * @return float the R coefficient
 */
inline float sig_filter_dcBlock_calculateCoefficient(float frequency, float sampleRate);

/**
 * @brief Calculates the high pass output of a state variable filter from
 * its input and internal taps.
 *
 * @param input the filter's input sample (v0)
 * @param band the filter's band pass output (v1)
 * @param low the filter's low pass output (v2)
 * @param k the filter's damping coefficient
 * @return float the high pass output
 */
inline float sig_filter_svf_highPass(float input, float band, float low, float k);

/**
 * @brief Calculates the notch output of a state variable filter from
 * its input and internal taps.
 *
 * @param input the filter's input sample (v0)
 * @param band the filter's band pass output (v1)
 * @param low the filter's low pass output (v2)
 * @param k the filter's damping coefficient
 * @return float the notch output
 */
inline float sig_filter_svf_notch(float input, float band, float low, float k);

/**
 * @brief Calculates the peak output of a state variable filter from
 * its input and internal taps.
 *
 * @param input the filter's input sample (v0)
 * @param band the filter's band pass output (v1)
 * @param low the filter's low pass output (v2)
 * @param k the filter's damping coefficient
 * @return float the peak output
 */
inline float sig_filter_svf_peak(float input, float band, float low, float k);

/**
 * @brief Calculates the all pass output of a state variable filter from
 * its input and internal taps.
 *
 * @param input the filter's input sample (v0)
 * @param band the filter's band pass output (v1)
 * @param low the filter's low pass output (v2)
 * @param k the filter's damping coefficient
 * @return float the all pass output
 */
inline float sig_filter_svf_allPass(float input, float band, float low, float k);

/**
 * @brief A first-order allpass section implementing
 * y[n] = a * (x[n] - y[n-1]) + x[n-1].
 *
 * The transfer function is (a + z^-1) / (1 + a * z^-1).
 *
 * @param x the current input sample
 * @param previousX the previous input sample
 * @param previousY the previous output sample
 * @param a the section's coefficient, between -1 and 1
 * @return float the filtered sample
 */
inline float sig_filter_allpass(float x, float previousX, float previousY,
    float a);

/**
 * @brief Doubles the sample rate of a block using a half-band FIR filter.
 *
 * The table contains one half of the filter's nonzero taps, without the
 * centre tap, which is always 0.5. Value k is twice the tap that is 2k + 1
 * places from the centre. For a table of M values:
 *
 * y[2n] = the sum over k of taps[k] * (x[n - M - k] + x[n - M + 1 + k])
 * y[2n + 1] = x[n - M + 1]
 *
 * The line starts with the 2M - 1 input samples from before the block, oldest
 * first, followed by the block itself. For the first block, set the earlier
 * samples to zero.
 *
 * @param taps the filter's table
 * @param numTaps the number of values in the table (M)
 * @param line the earlier input samples, followed by the block
 * @param length the number of input samples in the block
 * @param out an array that receives 2 * length output samples
 */
void sig_filter_halfbandFIR_interpolate(const float* SIG_RESTRICT taps,
    size_t numTaps, float_array_ptr SIG_RESTRICT line, size_t length,
    float_array_ptr SIG_RESTRICT out);

/**
 * @brief Halves the sample rate of a block using a half-band FIR filter.
 *
 * The table has the same form as for sig_filter_halfbandFIR_interpolate().
 * The caller separates the input into even-indexed samples (e) and
 * odd-indexed samples (o). For a table of M values:
 *
 * w[n] = 0.5 * (o[n - M] + the sum over k of
 *     taps[k] * (e[n - M - k] + e[n - M + 1 + k]))
 *
 * Each line starts with the input samples from before the block, oldest
 * first, followed by the block itself. The even line needs 2M - 1 earlier
 * samples, and the odd line needs M. For the first block, set them to zero.
 *
 * @param taps the filter's table
 * @param numTaps the number of values in the table (M)
 * @param evenLine the earlier even samples, followed by the block's
 * @param oddLine the earlier odd samples, followed by the block's
 * @param length the number of output samples in the block
 * @param out an array that receives length output samples
 */
void sig_filter_halfbandFIR_decimate(const float* SIG_RESTRICT taps,
    size_t numTaps, float_array_ptr SIG_RESTRICT evenLine,
    float_array_ptr SIG_RESTRICT oddLine, size_t length,
    float_array_ptr SIG_RESTRICT out);

/**
 * @brief Doubles the sample rate of a block using a half-band IIR filter
 * consisting of two parallel allpass cascades.
 *
 * The table contains the coefficients of the filter's allpass sections, in
 * ascending order. The even-indexed coefficients form the first cascade (A0),
 * and the odd-indexed coefficients form the second (A1). Each section is a
 * sig_filter_allpass().
 *
 * y[2n] = A0(x)[n]
 * y[2n + 1] = A1(x)[n]
 *
 * The state contains numCoefficients + 2 values. Set them to zero before the
 * first block, and use the same array for every block.
 *
 * @param coefficients the filter's table
 * @param numCoefficients the number of values in the table
 * @param state the filter's state
 * @param in a block of input samples
 * @param length the number of input samples in the block
 * @param out an array that receives 2 * length output samples
 */
void sig_filter_halfbandIIR_interpolate(
    const float* SIG_RESTRICT coefficients, size_t numCoefficients,
    float_array_ptr SIG_RESTRICT state, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out);

/**
 * @brief Halves the sample rate of a block using a half-band IIR filter
 * consisting of two parallel allpass cascades.
 *
 * The table and its cascades (A0 and A1) have the same form as for
 * sig_filter_halfbandIIR_interpolate(). For the even-indexed input samples (e)
 * and the odd-indexed input samples (o):
 *
 * w[n] = 0.5 * (A0(e)[n] + A1(o)[n - 1])
 *
 * The state contains numCoefficients + 3 values. Set them to zero before the
 * first block, and use the same array for every block.
 *
 * @param coefficients the filter's table
 * @param numCoefficients the number of values in the table
 * @param state the filter's state
 * @param in a block of 2 * length input samples
 * @param length the number of output samples in the block
 * @param out an array that receives length output samples
 */
void sig_filter_halfbandIIR_decimate(
    const float* SIG_RESTRICT coefficients, size_t numCoefficients,
    float_array_ptr SIG_RESTRICT state, float_array_ptr SIG_RESTRICT in,
    size_t length, float_array_ptr SIG_RESTRICT out);


// TODO: Documentation!
struct sig_filter_Smooth {
    float coeff;
    float previous;
};

void sig_filter_Smooth_init(struct sig_filter_Smooth* self, float coeff);

inline float sig_filter_Smooth_generate(struct sig_filter_Smooth* self, float value);

struct sig_filter_DCBlock {
    float r;
    float previousInput;
    float previousOutput;
};

void sig_filter_DCBlock_init(
    struct sig_filter_DCBlock* self, float frequency, float sampleRate);

inline float sig_filter_DCBlock_generate(
    struct sig_filter_DCBlock* self, float value);

/**
 * @brief The three signals that a state variable filter produces for one
 * input sample.
 *
 * These are the input, band pass, and low pass node signals of the filter's
 * underlying circuit. Every response is a weighted sum of them.
 */
struct sig_filter_SVF_Taps {
    /**
     * @brief The filter's input (v0).
     */
    float input;

    /**
     * @brief The band pass output (v1).
     */
    float band;

    /**
     * @brief The low pass output (v2).
     */
    float low;
};

/**
 * @brief The state of a state variable filter.
 *
 * The damping coefficient is clamped at 0.01 to keep the filter bounded,
 * so the filter's maximum Q is 100.
 */
struct sig_filter_SVF {
    /**
     * @brief The damping coefficient (1/Q).
     */
    float k;

    /**
     * @brief The coefficient of the band pass integrator's input term.
     */
    float a1;

    /**
     * @brief The coefficient of the input and state terms scaled by g.
     */
    float a2;

    /**
     * @brief The coefficient of the input term scaled by g squared.
     */
    float a3;

    /**
     * @brief The equivalent current state of the band pass integrator.
     */
    float ic1eq;

    /**
     * @brief The equivalent current state of the low pass integrator.
     */
    float ic2eq;
};

/**
 * @brief Initialises a state variable filter's state.
 *
 * @param self the state to initialise
 */
void sig_filter_SVF_init(struct sig_filter_SVF* self);

/**
 * @brief Calculates a state variable filter's coefficients.
 *
 * @param self the state to update
 * @param frequency the cutoff frequency in Hz, clamped to 0.49 times the sample rate
 * @param resonance the resonance, normalized to 0.0 to 1.0
 * @param sampleRate the sample rate in Hz
 */
inline void sig_filter_SVF_calculateCoefficients(struct sig_filter_SVF* self,
    float frequency, float resonance, float sampleRate);

/**
 * @brief Generates one sample.
 *
 * @param self the state to update
 * @param value the input sample
 * @param taps the struct to write the filter's input, band pass, and low pass signals to
 */
inline void sig_filter_SVF_generate(struct sig_filter_SVF* self, float value,
    struct sig_filter_SVF_Taps* taps);

/**
 * @brief The five signals that a ladder filter produces from one input sample.
 */
struct sig_filter_Ladder_Taps {
    /**
     * @brief The signal entering the first pole.
     */
    float input;

    /**
     * @brief The first pole's output.
     */
    float pole1;

    /**
     * @brief The second pole's output.
     */
    float pole2;

    /**
     * @brief The third pole's output.
     */
    float pole3;

    /**
     * @brief The fourth pole's output.
     */
    float pole4;
};

/**
 * @brief The state of a ladder filter.
 */
struct sig_filter_Ladder {
    /**
     * @brief The number of oversampled steps per sample.
     */
    uint8_t interpolation;

    /**
     * @brief The reciprocal of the number of oversampled steps.
     */
    float interpolationRecip;

    /**
     * @brief The alpha coefficient of the pole stages.
     */
    float alpha;

    /**
     * @brief The adjustment applied to the feedback amount.
     */
    float qAdjust;

    /**
     * @brief The previous input of each pole stage.
     *
     * Each stage uses its previous input in its feedforward term.
     */
    float z0[4];

    /**
     * @brief The previous output of each pole stage.
     */
    float z1[4];

    /**
     * @brief The previous input sample, for the oversampling interpolation.
     */
    float previousInput;
};

/**
 * @brief Initializes a ladder filter's state.
 *
 * @param self the state to initialise
 * @param interpolation the number of oversampled steps per sample
 */
void sig_filter_Ladder_init(struct sig_filter_Ladder* self,
    uint8_t interpolation);

/**
 * @brief Calculates a ladder filter's frequency-dependent coefficients.
 *
 * @param self the state to update
 * @param frequency the cutoff frequency
 * @param sampleRate the sample rate
 */
inline void sig_filter_Ladder_calculateCoefficients(struct sig_filter_Ladder* self,
    float frequency, float sampleRate);

/**
 * @brief Calculates a pole stage's output for the given input.
 *
 * @param self the state to update
 * @param s the stage's input sample
 * @param i the index of the stage, from 0 to 3
 * @return float the stage's output sample
 */
inline float sig_filter_Ladder_calcStage(struct sig_filter_Ladder* self, float s,
    uint8_t i);

/**
 * @brief Calculates the signal entering the first pole for one sub-step.
 *
 * @param self the state to read
 * @param value the current input sample
 * @param interp the sub-step's position, from 0.0 to 1.0
 * @param resonance the resonance, in the range 0.0 to 1.8
 * @param passbandGain the passband gain, best between 0.0 and 0.5
 * @return float the unsaturated signal entering the first pole
 */
inline float sig_filter_Ladder_calcStageInput(struct sig_filter_Ladder* self,
    float value, float interp, float resonance, float passbandGain);

/**
 * @brief Runs a sub-step's signal through all four poles.
 *
 * @param self the state to update
 * @param u the saturated signal entering the first pole
 * @param taps the struct to write this sub-step's taps to
 */
inline void sig_filter_Ladder_calcStages(struct sig_filter_Ladder* self, float u,
    struct sig_filter_Ladder_Taps* taps);

/**
 * @brief Generates one sample.
 *
 * @param self the state to update
 * @param value the input sample
 * @param resonance the resonance, in the range 0.0 to 1.8
 * @param passbandGain the passband gain, best between 0.0 and 0.5
 * @param taps the struct to write the filter's taps to
 */
inline void sig_filter_Ladder_generate(struct sig_filter_Ladder* self, float value,
    float resonance, float passbandGain,
    struct sig_filter_Ladder_Taps* taps);

/**
 * @brief The type of half-band filter used by an oversampling stage.
 */
enum sig_filter_HalfbandType {
    /**
     * @brief A linear phase symmetric FIR filter.
     */
    SIG_FILTER_HALFBAND_FIR,

    /**
     * @brief Two parallel cascades of first-order allpass sections.
     */
    SIG_FILTER_HALFBAND_IIR
};

/**
 * @brief The maximum number of stages in an oversampling design.
 *
 * A stage doubles or halves the sample rate. Four stages give a factor of 16.
 */
#define sig_OVERSAMPLING_MAX_STAGES 4

/**
 * @brief A half-band filter stage for an oversampling design.
 */
struct sig_filter_HalfbandStage {
    /**
     * @brief The filter's table.
     */
    const float* coefficients;

    /**
     * @brief The number of values in the table.
     */
    size_t numCoefficients;
};

/**
 * @brief The filters used for oversampling and decimation.
 */
struct sig_filter_OversamplingDesign {
    /**
     * @brief The type of half-band filter used by each stage.
     */
    enum sig_filter_HalfbandType type;

    /**
     * @brief The stages in order of rising sample rate.
     */
    struct sig_filter_HalfbandStage stages[sig_OVERSAMPLING_MAX_STAGES];
};

/**
 * @brief A linear phase FIR oversampling design.
 *
 * A stage rejects images and aliases by at least 60 dB.
 */
extern const struct sig_filter_OversamplingDesign sig_oversampling_fir60;

/**
 * @brief A linear phase FIR oversampling design.
 *
 * A stage rejects images and aliases by at least 90 dB.
 */
extern const struct sig_filter_OversamplingDesign sig_oversampling_fir90;

/**
 * @brief An elliptic IIR oversampling design.
 *
 * A stage rejects images and aliases by at least 60 dB.
 */
extern const struct sig_filter_OversamplingDesign sig_oversampling_iir60;

/**
 * @brief An elliptic IIR oversampling design.
 *
 * A stage rejects images and aliases by at least 90 dB.
 */
extern const struct sig_filter_OversamplingDesign sig_oversampling_iir90;

/**
 * Type definition for a waveform generator function.
 *
 * @param phase the current phase
 * @return a sample for the current phase of the waveform
 */
typedef float (*sig_waveform_generator)(float phase);

/**
 * Generates one sample of a sine wave at the specified phase.
 *
 * @param phase the current phase of the waveform
 * @return the generated sample
 */
float sig_waveform_sine(float phase);

/**
 * Generates one sample of a square wave at the specified phase.
 *
 * @param phase the current phase of the waveform
 * @return the generated sample
 */
float sig_waveform_square(float phase);

/**
 * Generates one sample of a saw wave at the specified phase.
 *
 * @param phase the current phase of the waveform
 * @return the generated sample
 */
float sig_waveform_saw(float phase);

/**
 * Generates one sample of a reverse saw wave at the specified phase.
 *
 * @param phase the current phase of the waveform
 * @return the generated sample
 */
float sig_waveform_reverseSaw(float phase);

/**
 * Generates one sample of a triangle wave at the specified phase.
 *
 * @param phase the current phase of the waveform
 * @return the generated sample
 */
float sig_waveform_triangle(float phase);

/**
 * @brief Generates a sample of a triangle wave that starts at zero and
 * rises in phase with a sine.
 *
 * @param phase the current phase of the waveform, in radians from 0 to 2pi
 * @return the generated sample
 */
float sig_waveform_sinePhaseTriangle(float phase);

/**
 * @brief Generates a sample of a saw wave that starts at zero and
 * rises in phase with a sine.
 *
 * @param phase the current phase of the waveform, in radians from 0 to 2pi
 * @return the generated sample
 */
float sig_waveform_sinePhaseSaw(float phase);

/**
 * Type definition for a harmonic series generator function, which
 * calculates the gain of one harmonic in a waveform's Fourier series.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain, or 0.0 if the waveform does not contain it
 */
typedef float (*sig_waveform_harmonicGenerator)(size_t harmonic);

/**
 * @brief Calculates the gain of one harmonic of a sine wave.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return 1.0 for the fundamental, and 0.0 for every other harmonic
 */
float sig_waveform_sineHarmonicGain(size_t harmonic);

/**
 * @brief Calculates the gain of one harmonic of a triangle wave.
 *
 * The harmonics are cosines, matching the shape of sig_waveform_triangle.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain, or 0.0 for even harmonics
 */
float sig_waveform_triangleHarmonicGain(size_t harmonic);

/**
 * @brief Calculates the gain of one harmonic of a saw wave.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain
 */
float sig_waveform_sawHarmonicGain(size_t harmonic);

/**
 * @brief Calculates the gain of one harmonic of a square wave.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain, or 0.0 for even harmonics
 */
float sig_waveform_squareHarmonicGain(size_t harmonic);

/**
 * @brief Calculates the gain of one harmonic of a reverse saw wave.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain
 */
float sig_waveform_reverseSawHarmonicGain(size_t harmonic);

/**
 * @brief Calculates the gain of a harmonic of
 * sig_waveform_sinePhaseTriangle.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain, or 0.0 for even harmonics
 */
float sig_waveform_sinePhaseTriangleHarmonicGain(size_t harmonic);

/**
 * @brief Calculates the gain of a harmonic of sig_waveform_sinePhaseSaw.
 *
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain
 */
float sig_waveform_sinePhaseSawHarmonicGain(size_t harmonic);

/**
 * @brief A waveform, described both by its shape over one cycle and by
 * its harmonic series.
 *
 * Both descriptions must produce the same shape and polarity.
 */
struct sig_WaveformShape {
    /**
     * @brief The function that generates the waveform's shape.
     *
     * Its phase is in radians.
     */
    sig_waveform_generator generate;

    /**
     * @brief The function that calculates the gain of each harmonic.
     *
     */
    sig_waveform_harmonicGenerator harmonic;

    /**
     * @brief The phase at which every harmonic starts.
     *
     * In cycles. Sine harmonics start at 0.0, and cosine harmonics at 0.25.
     */
    float harmonicPhase;
};

/**
 * @brief The standard waveform indices.
 */
enum sig_StandardWaveform {
    sig_StandardWaveform_SINE = 0,
    sig_StandardWaveform_TRIANGLE,
    sig_StandardWaveform_SAW,
    sig_StandardWaveform_SQUARE,
    sig_StandardWaveform_REVERSE_SAW,
    sig_StandardWaveform_COUNT
};

/**
 * @brief An array of standard waveforms indexed by sig_StandardWaveform.
 */
extern const struct sig_WaveformShape
    sig_STANDARD_WAVEFORMS[sig_StandardWaveform_COUNT];

/**
 * @brief The standard waveforms delayed to be in phase with a sine wave.
 *
 * Use these instead of sig_STANDARD_WAVEFORMS when mixing, crossfading,
 * phase modulating, or synchronizing different waveforms.
 */
extern const struct sig_WaveformShape
    sig_SINE_PHASE_WAVEFORMS[sig_StandardWaveform_COUNT];

/**
 * @brief Calculates the gain of one harmonic of a standard waveform.
 *
 * @param waveform the standard waveform
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @return the harmonic's gain, or 0.0 if the waveform doesn't contain it
 */
float sig_waveform_harmonicGain(enum sig_StandardWaveform waveform,
    size_t harmonic);

/**
 * @brief Calculates the starting phase of a standard waveform's harmonics.
 *
 * @param waveform the standard waveform
 * @return the phase to start each harmonic's sine wave at, in cycles
 */
float sig_waveform_harmonicPhase(enum sig_StandardWaveform waveform);

/**
 * @brief Taper types for the harmonics of a bandlimited waveform.
 *
 * Summing a truncated series of harmonics makes waveforms with
 * discontinuities, such as squares and saws, overshoot each jump by about
 * 9% (the Gibbs phenomenon). Tapering the upper harmonics reduces the
 * overshoot at the cost of slower edges and a slightly darker tone.
 */
enum sig_HarmonicTaper {
    sig_HarmonicTaper_NONE = 0,
    sig_HarmonicTaper_LANCZOS
};

/**
 * @brief Calculates how much to scale the gain of a harmonic when tapering a
 * waveform.
 *
 * Tapering never changes the level of the fundamental.
 *
 * @param taper the type of taper
 * @param harmonic the harmonic number, starting at 1 for the fundamental
 * @param numHarmonics the number of harmonics in the waveform
 * @return the amount to multiply the harmonic's gain by, from 0.0 to 1.0
 */
float sig_waveform_harmonicTaper(enum sig_HarmonicTaper taper,
    size_t harmonic, size_t numHarmonics);

/**
 * @brief State for an oscillator.
 */
struct sig_osc_Oscillator {
    /**
     * @brief The oscillator's current phase.
     *
     * The phase's full cycle ranges from 0 to UINT32_MAX, wrapping around
     * to 0 when it overflows. Use sig_osc_Oscillator_normalizedPhase() to
     * convert a phase accumulator to a normalized phase between 0.0 and 1.0.
     */
    uint32_t phaseAccumulator;

    /**
     * @brief The end of cycle output for the current sample.
     */
    float eoc;
};

/**
 * @brief Initializes the oscillator state.
 *
 * @param self the oscillator state to initialize
 */
void sig_osc_Oscillator_init(struct sig_osc_Oscillator* self);

/**
 * @brief Wraps the phase of an oscillator around in the range between 0.0f and 1.0f.
 * Supports through-zero modulation.
 *
 * @param phase the current phase of the oscillator in cycles
 * @return float the wrapped phase (>= 0.0 and < 1.0)
 */
inline float sig_osc_Oscillator_wrapPhase(float phase);

/**
 * @brief Converts an oscillator's phase accumulator to a normalized phase.
 *
 * @param phaseAccumulator the oscillator's phase accumulator
 * @return the phase in cycles (>= 0.0 and < 1.0)
 */
inline float sig_osc_Oscillator_normalizedPhase(uint32_t phaseAccumulator);

/**
 * @brief Converts a number of cycles into phase accumulator units.
 *
 * The result is rounded toward zero. Returns 0 if cycles is infinite or NaN.
 *
 * @param cycles the number of cycles to move the phase by
 * @return the amount to add to the phase accumulator
 */
inline uint32_t sig_osc_Oscillator_phaseIncrement(float cycles);

/**
 * @brief Advances a phase accumulator by one sample at the current frequency.
 *
 * Negative frequencies move the phase backward. A frequency above
 * half the sampling rate will alias.
 *
 * @param phaseAccumulator a pointer to the phase accumulator
 * @param frequency the oscillator's frequency
 * @param sampleRate the current sample rate
 * @return 1.0 if the phase reached or passed the end of its cycle, 0.0 if not
 */
inline float sig_osc_Oscillator_accumulatePhase(uint32_t* phaseAccumulator,
    float frequency, float sampleRate);

/**
 * @brief The state for a wavetable oscillator.
 */
struct sig_osc_Wavetable {
    /**
     * @brief The oscillator's current phase.
     */
    uint32_t phaseAccumulator;

    /**
     * @brief The end of cycle output for the current sample.
     */
    float eoc;

    struct sig_Buffer* wavetable;
};

/**
 * @brief Initializes a wavetable oscillator's state with the supplied wavetable.
 *
 * @param self the wavetable oscillator to initialize
 * @param wavetable the wavetable buffer to use
 */
void sig_osc_Wavetable_init(struct sig_osc_Wavetable* self,
    struct sig_Buffer* wavetable);

/**
 * @brief Generates a single sample of the wavetable oscillator's output.
 *
 * @param self the wavetable oscillator state
 * @param frequency the current frequency
 * @param phaseOffset the phase offset to apply
 * @param sampleRate the sample rate
 * @param eocOut a float pointer into which the end of cycle sample will be written
 * @return float the oscillator's output sample
 */
inline float sig_osc_Wavetable_generate(struct sig_osc_Wavetable* self,
    float frequency, float phaseOffset, float sampleRate, float* eocOut);

/**
 * @brief An oscillator that reads from a modulatable bank of wavetables.
 * i.e. what in the sythesizer world is called a "wavetable synth."
 */
struct sig_osc_WavetableBank {
    /**
     * @brief The oscillator's current phase.
     */
    uint32_t phaseAccumulator;

    /**
     * @brief The end of cycle output for the current sample.
     */
    float eoc;

    struct sig_WavetableBank* wavetables;
};

/**
 * @brief Initializes the state of a WavetableBank oscillator.
 *
 * @param self the wavetable bank state
 * @param wavetables a pointer to a bank of wavetables to use
 */
void sig_osc_WavetableBank_init(struct sig_osc_WavetableBank* self,
    struct sig_WavetableBank* wavetables);

/**
 * @brief Generates a single sample of the wavetable bank's output.
 *
 * The tableIndex input is cyclic: each table occupies an equal share of
 * one cycle, and the oscillator linearly interpolates between neighbouring
 * tables, including from the last table back to the first.
 *
 * @param self the wavetable bank oscillator state
 * @param frequency the oscillator's frequency
 * @param phaseOffset the phase offset to apply
 * @param tableIndex the table to read, in cycles of the bank
 * @param sampleRate the sample rate
 * @param eocOut a float pointer into which the end of cycle sample will be written
 * @return float the oscillator's output sample
 */
inline float sig_osc_WavetableBank_generate(struct sig_osc_WavetableBank* self,
    float frequency, float phaseOffset, float tableIndex, float sampleRate,
    float* eocOut);

/**
 * @brief Converts a table's number into a table index for a wavetable bank
 * oscillator.
 *
 * When controlling the table index with a knob, use the last table's index as
 * the top of its range. Any higher will crossfade back to the first table.
 *
 * @param table the number of the table, starting at 0
 * @param numTables the number of tables in the bank. For an additive bank,
 * this is the number of waveforms.
 * @return the table index, in cycles of the bank
 */
float sig_osc_WavetableBank_tableIndex(size_t table, size_t numTables);

/**
 * @brief An oscillator that reads from a bank of band-limited wavetables.
 */
struct sig_osc_AdditiveWavetableBank {
    /**
     * @brief The oscillator's current phase.
     */
    uint32_t phaseAccumulator;

    /**
     * @brief The end of cycle output for the current sample.
     */
    float eoc;

    /**
     * @brief The bank to read from.
     */
    struct sig_AdditiveWavetableBank* wavetables;

    /**
     * @brief The frequency from the previous sample.
     */
    float previousFrequency;

    /**
     * @brief The level to read for the current frequency.
     */
    float level;
};

/**
 * @brief Initialises an additive wavetable bank oscillator.
 *
 * @param self the state to initialise
 * @param wavetables the bank to read from
 */
void sig_osc_AdditiveWavetableBank_init(
    struct sig_osc_AdditiveWavetableBank* self,
    struct sig_AdditiveWavetableBank* wavetables);

/**
 * @brief Reads a sample from the bank at the specified phase.
 *
 * @param self the state to update
 * @param frequency the frequency to band-limit the output for
 * @param phase the normalized phase
 * @param tableIndex the waveform to read, in cycles of the bank
 * @return the sample
 */
inline float sig_osc_AdditiveWavetableBank_readAtPhase(
    struct sig_osc_AdditiveWavetableBank* self, float frequency, float phase,
    float tableIndex);

/**
 * @brief Generates a sample of the oscillator's output.
 *
 * The output is band-limited for the oscillator's frequency. Modulating the
 * phase offset can cause aliasing.
 *
 * @param self the state to update
 * @param frequency the oscillator's frequency
 * @param phaseOffset the phase offset to apply, in cycles
 * @param tableIndex the waveform to read, in cycles of the bank
 * @param sampleRate the sample rate
 * @param eocOut a float pointer into which the end of cycle sample will be
 * written
 * @return the oscillator's output sample
 */
inline float sig_osc_AdditiveWavetableBank_generate(
    struct sig_osc_AdditiveWavetableBank* self, float frequency,
    float phaseOffset, float tableIndex, float sampleRate, float* eocOut);

/**
 * @brief A phasor that runs at a ratio of the speed of another phasor.
 *
 * For example, at a ratio of 3/2 a RatioPhasor completes three cycles for
 * every two cycles of the reference phasor. The ratio can also be transposed
 * by octaves.
 *
 * Syncs with the reference phasor when the numerator, denominator, and
 * octaves are all whole numbers. Otherwise, it will slowly drift.
 */
struct sig_osc_RatioPhasor {
    /**
     * @brief The phasor's current phase.
     */
    uint32_t phase;

    /**
     * @brief The reference phase from the previous sample.
     */
    float previousReference;

    /**
     * @brief The number of cycles completed by the reference.
     *
     * Counts down when the reference runs backward.
     */
    uint32_t cycle;

    /**
     * @brief The number of reference cycles it takes for the two phasors to
     * realign.
     */
    uint32_t period;

    /**
     * @brief The number of reference cycles completed in the current period.
     */
    uint32_t cycleInPeriod;

    /**
     * @brief How much of the phase error should be corrected for each sample,
     * from 0.0 to 1.0.
     */
    float correction;

    /**
     * @brief The maximum amount the phase can be incremented per sample, in cycles.
     */
    float maxIncrement;

    /**
     * @brief The numerator from the previous sample.
     */
    float previousNumerator;

    /**
     * @brief The denominator from the previous sample.
     */
    float previousDenominator;

    /**
     * @brief The number of octaves from the previous sample.
     */
    float previousOctaves;

    /**
     * @brief The current ratio, including the octave transposition.
     */
    float ratio;

    /**
     * @brief Whether the current ratio stays in sync with the reference.
     */
    bool locksToReference;
};

/**
 * @brief Initialises a ratio phasor.
 *
 * @param self the state to initialise
 */
void sig_osc_RatioPhasor_init(struct sig_osc_RatioPhasor* self);

/**
 * @brief Sets how quickly a ratio phasor syncs back up with the reference
 * phasor after the ratio changes.
 *
 * @param self the state to update
 * @param glide the 60 dB glide time, in seconds. 0.0 for no glide, which
 * will cause the phase to jump when the ratio changes
 * @param sampleRate the sample rate, in Hz
 */
void sig_osc_RatioPhasor_calculateCoefficient(
    struct sig_osc_RatioPhasor* self, float glide, float sampleRate);

/**
 * @brief Sets the highest frequency for a ratio phasor.
 *
 * @param self the state to update
 * @param maxFrequency the highest frequency, up to half the sample rate
 * @param sampleRate the sample rate, in Hz
 */
void sig_osc_RatioPhasor_setMaxFrequency(struct sig_osc_RatioPhasor* self,
    float maxFrequency, float sampleRate);

/**
 * @brief Updates the state of a ratio phasor for a new ratio.
 *
 * @param self the state to update
 * @param numerator the ratio's numerator
 * @param denominator the ratio's denominator. 0.0 or less is treated as 1.0
 * @param octaves the number of octaves by which to transpose the ratio
 */
void sig_osc_RatioPhasor_calculateRatio(struct sig_osc_RatioPhasor* self,
    float numerator, float denominator, float octaves);

/**
 * @brief Measures how far the reference phase has moved, and counts its
 * cycles.
 *
 * @param self the state to update
 * @param reference the normalized reference phase, which must
 * advance by less than half a cycle per sample
 * @return the distance moved since the previous sample, in cycles. Negative
 * if the reference moved backward.
 */
inline float sig_osc_RatioPhasor_followReference(
    struct sig_osc_RatioPhasor* self, float reference);

/**
 * @brief Moves the phase closer to being in sync with the reference.
 *
 * The glide time determines how far it moves. Only use this for ratios that
 * can stay in sync with the reference.
 *
 * @param self the state to update
 * @param reference the normalized reference phase
 */
inline void sig_osc_RatioPhasor_correctPhase(
    struct sig_osc_RatioPhasor* self, float reference);

/**
 * @brief Generates the phase for a ratio phasor.
 *
 * @param self the state to update
 * @param reference the normalized reference phase, which must
 * advance by less than half a cycle per sample
 * @param numerator the ratio's numerator
 * @param denominator the ratio's denominator. 0.0 or less is treated as 1.0
 * @param octaves the number of octaves by which to transpose the ratio
 * @return the phasor's phase, >= 0.0 and < 1.0
 */
inline float sig_osc_RatioPhasor_generate(struct sig_osc_RatioPhasor* self,
    float reference, float numerator, float denominator, float octaves);

/**
 * @brief A phasor that follows clock pulses, completing one cycle per pulse.
 *
 * ClockPhasor starts on the second pulse. The phasor continues at the
 * current speed if the clock stops. When the clock tempo changes, the phasor
 * will catch up smoothly over the next cycle.
 */
struct sig_osc_ClockPhasor {
    /**
     * @brief The current phase.
     */
    uint32_t phase;

    /**
     * @brief How much the phase advances on each sample, in cycles.
     */
    float increment;

    /**
     * @brief The extra amount to advance on each sample while catching up
     * with the clock, in cycles.
     */
    float correction;

    /**
     * @brief The number of samples remaining for the phasor to catch up.
     */
    uint32_t correctionRemaining;

    /**
     * @brief The number of samples since the last pulse.
     */
    uint32_t samplesSinceLastPulse;

    /**
     * @brief Whether the phasor has received its first pulse.
     */
    bool hasPulsed;

    /**
     * @brief The previous clock signal sample.
     */
    float previousPulse;
};

/**
 * @brief Initialises a clock phasor.
 *
 * @param self the instance to initialize
 */
void sig_osc_ClockPhasor_init(struct sig_osc_ClockPhasor* self);

/**
 * @brief Generates a ClockPhasor sample.
 *
 * @param self the state to update
 * @param pulse the clock signal
 * @param threshold the level the clock signal must rise to for a pulse
 * @return the phasor's phase, which is at least 0.0 and below 1.0
 */
inline float sig_osc_ClockPhasor_generate(struct sig_osc_ClockPhasor* self,
    float pulse, float threshold);

/**
 * @brief Tracks the peak frequency of a phase signal.
 *
 * Frequency is calculated by measuring how far the phase advances between
 * samples. The tracked peak value will rise immediately when the frequency
 * increases and will fall gradually when it drops.
 */
struct sig_osc_PeakFrequency {
    /**
     * @brief The normalized phase from the previous sample.
     */
    float previousPhase;

    /**
     * @brief Whether at least one phase sample has been received.
     */
    bool hasPreviousPhase;

    /**
     * @brief The current peak frequency.
     */
    float peak;

    /**
     * @brief The release coefficient.
     *
     * The peak is scaled by this value whenever it is falling.
     */
    float release;
};

/**
 * @brief Initialises a peak frequency tracker.
 *
 * @param self the instance to initialise
 */
void sig_osc_PeakFrequency_init(struct sig_osc_PeakFrequency* self);

/**
 * @brief Sets the release time of a falling peak.
 *
 * @param self the state to update
 * @param release the 60 dB release time, in seconds. 0.0 to fall immediately
 * @param sampleRate the sample rate
 */
void sig_osc_PeakFrequency_calculateCoefficient(
    struct sig_osc_PeakFrequency* self, float release, float sampleRate);

/**
 * @brief Generates a sample of the PeakFrequency output.
 *
 * @param self the state to update
 * @param phase the normalized phase
 * @param sampleRate the sample rate
 * @return the peak frequency
 */
inline float sig_osc_PeakFrequency_generate(
    struct sig_osc_PeakFrequency* self, float phase, float sampleRate);

/**
 * @brief A fast sine approximation implemented using a Chamberlin SVF.
 * This approximation is good up to about 1/6 the sampleRate.
 *
 * For details, see Dattoro "Effect Design Part 3" and
 * https://www.earlevel.com/main/2003/03/02/the-digital-state-variable-filter/
 */
struct sig_osc_FastLFSine {
    float sampleRate;
    float f;
    float sinZ;
    float cosZ;
};

/**
 * @brief Initializes a FastLFSine oscillator.
 * The default frequency is 1 Hz.
 *
 * @param self the oscillator to initialize
 */
void sig_osc_FastLFSine_init(struct sig_osc_FastLFSine* self,
    float sampleRate);

/**
 * @brief Updates the frequency coefficient for the specified frequency.
 *
 * @param self the oscillator instance
 * @param frequency the frequency
 */
inline void sig_osc_FastLFSine_setFrequency(struct sig_osc_FastLFSine* self,
    float frequency);

/**
 * @brief Updates the frequency coefficient using an approximation
 * that is suitable for low frequencies.
 *
 * @param self the oscillator instance
 * @param frequency the frequency
 */
inline void sig_osc_FastLFSine_setFrequencyFast(struct sig_osc_FastLFSine* self,
    float frequency);

/**
 * @brief Generates new values for the sinZ and cosZ delays,
 * which provide the output of the system. cosZ is 90 degrees offset from sinZ.
 *
 * See:
 * https://www.earlevel.com/DigitalAudio/images/StateVarLfoBlock.gif
 *
 * @param self the oscillator instance
 */
inline void sig_osc_FastLFSine_generate(struct sig_osc_FastLFSine* self);

/**
 * An AudioSettings structure holds key information
 * about the current configuration of the audio system,
 * including sample rate, number of channels, and the
 * audio block size.
 */
struct sig_AudioSettings {
    /**
     * The sampling rate in samples per second.
     */
    float sampleRate;

    // TODO: Should this just be an unsigned short? (gh-24)
    /**
     * The number of audio output channels.
     */
    size_t numChannels;

    // TODO: Should this also be an unsigned short? (gh-24)
    /**
     * The number of samples in an audio block.
     */
    size_t blockSize;
};

/**
 * The default audio settings used by Signaletic
 * for 48KHz mono audio with a block size of 48.
 */
static const struct sig_AudioSettings sig_DEFAULT_AUDIOSETTINGS = {
    .sampleRate = 48000.0f,
    .numChannels = 1,
    .blockSize = 48
};


/**
 * Converts a duration from seconds to number of samples.
 *
 * @param audioSettings a pointer to the audio settings
 * @param duration the duration in seconds
 * @return the duration in number of samples
 */
size_t sig_secondsToSamples(struct sig_AudioSettings* audioSettings,
    float duration);


/**
 * A memory heap for an  allocator.
 */
struct sig_AllocatorHeap {
    size_t length;
    void* memory;
};

struct sig_Allocator;
struct sig_Status;

/**
 * @brief Prepares an allocator's heap for use.
 *
 * Sets the heap's length to 0 if its memory cannot be used (e.g. when it is
 * too small). Every attempt to allocate memory will then return NULL.
 *
 * @param allocator the allocator to initialize
 */
typedef void (*sig_Allocator_init)(struct sig_Allocator* allocator);

/**
 * @brief Allocates memory from an allocator's heap.
 *
 * @param allocator the allocator to use
 * @param size the size of the memory in bytes
 * @return memory that is aligned for a pointer, or NULL if there is no free
 * block that is large enough
 */
typedef void* (*sig_Allocator_malloc)(struct sig_Allocator* allocator,
    size_t size);

/**
 * @brief Returns memory to an allocator's heap.
 *
 * @param allocator the allocator that allocated the memory
 * @param obj the memory to free, or NULL to do nothing
 */
typedef void (*sig_Allocator_free)(struct sig_Allocator* allocator,
    void* obj);

/**
 * A memory allocator implementation that provides
 * function pointers for essential memory operations.
 */
struct sig_AllocatorImpl {
    sig_Allocator_init init;
    sig_Allocator_malloc malloc;
    sig_Allocator_free free;
};

struct sig_Allocator {
    struct sig_AllocatorImpl* impl;
    struct sig_AllocatorHeap* heap;
};

#define sig_MALLOC(allocator, T) ((T*) (allocator)->impl->malloc( \
    (allocator), sizeof(T)))

/**
 * TLSF Allocator init function.
 */
void sig_TLSFAllocator_init(struct sig_Allocator* allocator);

/**
 * TLSF Allocator malloc function.
 */
void* sig_TLSFAllocator_malloc(struct sig_Allocator* allocator,
    size_t size);

/**
 * TLSF Allocator free function.
 */
void sig_TLSFAllocator_free(struct sig_Allocator* allocator,
    void* obj);

/**
 * A realtime-capable memory allocator based on
 * Matt Conte's TLSF library.
 */
extern struct sig_AllocatorImpl sig_TLSFAllocatorImpl;


/**
 * @brief An xoshiro128+-based pseudo-random number generator.
 *
 * xoshiro128+ 1.0 by David Blackman and
 * Sebastiano Vigna (public domain, https://prng.di.unimi.it/).
 */
struct sig_Random {
    uint32_t seed;
    uint32_t state[4];
};

/**
 * @brief Allocates and initializes a new random number generator,
 * seeded with the specified value.
 *
 * @param allocator the allocator to use
 * @param seed the seed value
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new generator, or NULL if it could not be created
 */
struct sig_Random* sig_Random_new(struct sig_Allocator* allocator,
    uint32_t seed, struct sig_Status* status);

/**
 * @brief Initializes a random number generator and seeds it.
 *
 * @param self the generator to initialize
 * @param seed the seed value
 */
void sig_Random_init(struct sig_Random* self, uint32_t seed);

/**
 * @brief Seeds the generator's state.
 *
 * @param self the generator to seed
 * @param seed the seed value
 */
void sig_Random_seed(struct sig_Random* self, uint32_t seed);

/**
 * @brief Generates the next 32-bit unsigned integer
 * in the sequence.
 *
 * @param self the generator
 * @return a pseudo-random 32-bit unsigned integer
 */
uint32_t sig_Random_nextU32(struct sig_Random* self);

/**
 * @brief Generates a random float between 0.0 and 1.0 exclusive.
 * Every output is an exact multiple of 2^-24.
 *
 * @param self the generator
 * @return a pseudo-random unquantized float
 */
float sig_Random_nextFloat(struct sig_Random* self);

/**
 * @brief Generates a random float between 0.0 and 1.0 inclusive.
 *
 * @param self the generator
 * @return a pseudo-random float
 */
float sig_Random_generate(struct sig_Random* self);

/**
 * @brief Destroys the random number generator.
 *
 * @param allocator the allocator to use
 * @param self the generator to destroy
 */
void sig_Random_destroy(struct sig_Allocator* allocator,
    struct sig_Random* self);

/**
 * @brief The results that a function can report in a sig_Status.
 */
enum sig_Result {
    /**
     * @brief No result has been reported.
     */
    SIG_RESULT_NONE,

    /**
     * @brief The function succeeded.
     */
    SIG_RESULT_SUCCESS,

    /**
     * @brief An index is outside a list's bounds.
     */
    SIG_ERROR_INDEX_OUT_OF_BOUNDS,

    /**
     * @brief There is not enough room for the values.
     */
    SIG_ERROR_EXCEEDS_CAPACITY,

    /**
     * @brief An argument is not valid.
     */
    SIG_ERROR_INVALID_ARGUMENT,

    /**
     * @brief An allocation failed.
     */
    SIG_ERROR_OUT_OF_MEMORY,

    /**
     * @brief A name was not found.
     */
    SIG_ERROR_NAME_NOT_FOUND
};

/**
 * @brief The result of a function that can fail.
 *
 * A function that takes a status sets its result to SIG_RESULT_SUCCESS, or to
 * one of the errors listed in the function's documentation. The first error
 * is kept until the status is reset.
 */
struct sig_Status {
    /**
     * @brief The result that the function reported.
     */
    enum sig_Result result;
};

/**
 * @brief Allocates a status and sets its result to SIG_RESULT_NONE.
 *
 * @param allocator the allocator to use
 * @return the new status, or NULL if it could not be allocated
 */
struct sig_Status* sig_Status_new(struct sig_Allocator* allocator);

/**
 * @brief Initializes a status with a result of SIG_RESULT_NONE.
 *
 * @param status the status to initialize
 */
void sig_Status_init(struct sig_Status* status);

/**
 * @brief Sets a status's result to SIG_RESULT_NONE, clearing any error.
 *
 * @param status the status to reset
 */
void sig_Status_reset(struct sig_Status* status);

/**
 * @brief Sets a status's result unless it already contains an error.
 *
 * @param status the status to update, or NULL to do nothing
 * @param result the result to report
 */
inline void sig_Status_reportResult(struct sig_Status* status,
    enum sig_Result result);


/**
 * A mutable list, which stores pointers to any type of object ("items").
 */
struct sig_List {
    void** items;
    size_t capacity;
    size_t length;
};

/**
 * @brief Allocates an empty list.
 *
 * @param allocator the allocator to use
 * @param capacity the maximum number of items that the list can contain
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new list, or NULL if it could not be created
 */
struct sig_List* sig_List_new(struct sig_Allocator* allocator,
    size_t capacity, struct sig_Status* status);

/**
 * @brief Initializes a List.
 *
 * @param self the sig_List struct
 * @param items an array of pointers to use to store list members
 * @param capacity the maximum number of entries that the list can hold
 */
void sig_List_init(struct sig_List* self, void** items, size_t capacity);

/**
 * @brief Inserts an item into the list at the given position.
 *
 * @param self the List instance to insert into
 * @param index the position at which to insert the item
 * @param item the item to add
 * @param status the result. SIG_ERROR_INDEX_OUT_OF_BOUNDS if index is greater
 * than the list's length. SIG_ERROR_EXCEEDS_CAPACITY if the list is full.
 */
void sig_List_insert(struct sig_List* self, size_t index, void* item,
    struct sig_Status* status);

/**
 * @brief Adds the item to the end of the list.
 *
 * @param self the list to append into
 * @param item the item to append
 * @param status the result. SIG_ERROR_EXCEEDS_CAPACITY if the list is full.
 */
void sig_List_append(struct sig_List* self, void* item,
    struct sig_Status* status);

/**
 * @brief Removes the last item from the list, and returns it.
 *
 * @param self the list from which to pop the last item
 * @return void* the item that was removed from the list
 * @param status the result. SIG_ERROR_INDEX_OUT_OF_BOUNDS if the list is
 * empty.
 */
void* sig_List_pop(struct sig_List* self, struct sig_Status* status);

/**
 * @brief Removes an item from the given index, and returns it.
 *
 * @param self the list from which to remove an item
 * @param index the index at which to remove the item
 * @param status the result. SIG_ERROR_INDEX_OUT_OF_BOUNDS if there is no item
 * at the index.
 * @return void* the item that was removed
 */
void* sig_List_remove(struct sig_List* self, size_t index,
    struct sig_Status* status);

/**
 * @brief Frees a List instance and its underlying item storage
 * (but not items themselves).
 *
 * @param allocator the allocator to use
 * @param self the List to destroy
 */
void sig_List_destroy(struct sig_Allocator* allocator,
    struct sig_List* self);



/**
 * @brief Allocates audio settings with the values of
 * sig_DEFAULT_AUDIOSETTINGS.
 *
 * @param allocator the allocator to use
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new audio settings, or NULL if they could not be created
 */
struct sig_AudioSettings* sig_AudioSettings_new(struct sig_Allocator* allocator,
    struct sig_Status* status);

/**
 * Destroys an AudioSettings instance.
 *
 * @param allocator the memory allocator to use
 * @param self the AudioSettings instance to destroy
 */
void sig_AudioSettings_destroy(struct sig_Allocator* allocator,
    struct sig_AudioSettings* self);



struct sig_Signal;

/**
 * @brief A Signal's request for memory.
 */
struct sig_MemoryRequest {
    /**
     * @brief The Signal that needs the memory.
     */
    const struct sig_Signal* signal;

    /**
     * @brief The name of the memory within the Signal's type.
     */
    const char* name;

    /**
     * @brief The size of the memory in bytes.
     */
    size_t size;
};

/**
 * @brief Chooses where to allocate the memory requested by a Signal.
 *
 * @param hostData the context's host data
 * @param request the Signal's request
 * @return the allocator to use, or NULL to refuse the request
 */
typedef struct sig_Allocator* (*sig_chooseAllocatorFn)(void* hostData,
    const struct sig_MemoryRequest* request);

// TODO: Move to the DSP namespace.
/**
 * @brief A context for signal generation.
 */
struct sig_SignalContext {
    /**
     * @brief The allocator for memory requested by Signals.
     *
     * Defaults to the allocator that created the context.
     */
    struct sig_Allocator* allocator;

    /**
     * @brief The host's function for choosing an allocator for each request.
     *
     * If it is NULL, all requests will be satisfied using the context's allocator.
     */
    sig_chooseAllocatorFn chooseAllocator;

    /**
     * @brief The data to pass to the chooseAllocator function.
     */
    void* hostData;

    /**
     * @brief The audio settings.
     */
    struct sig_AudioSettings* audioSettings;

    /**
     * @brief An empty buffer.
     */
    struct sig_Buffer* emptyBuffer;

    /**
     * @brief A delay line that contains one sample.
     */
    struct sig_DelayLine* oneSampleDelayLine;

    /**
     * @brief The constant value of 0.0.
     */
    struct sig_dsp_ConstantValue* silence;

    /**
     * @brief The constant value of 1.0.
     */
    struct sig_dsp_ConstantValue* unity;

    /**
     * @brief The constant value of the default oscillator frequency.
     */
    struct sig_dsp_ConstantValue* oscillatorFrequency;

    /**
     * @brief The constant value of the default filter frequency.
     */
    struct sig_dsp_ConstantValue* filterFrequency;
};

/**
 * @brief Allocates a signal context.
 *
 * @param allocator the allocator to use
 * @param audioSettings the audio settings. The context refers to them, and
 * does not copy them.
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new context, or NULL if it could not be created
 */
struct sig_SignalContext* sig_SignalContext_new(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, struct sig_Status* status);

/**
 * Frees a signal context.
 *
 * Does not free the context's audio settings.
 *
 * @param allocator the allocator used to create the context
 * @param self the context to destroy
 */
void sig_SignalContext_destroy(
    struct sig_Allocator* allocator, struct sig_SignalContext* self);

/**
 * @brief Chooses the allocator for memory requested by a Signal.
 *
 * @param self the signal context
 * @param request the Signal's request
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if the host refuses the
 * request.
 * @return the allocator to use, or NULL if the host refuses the request
 */
struct sig_Allocator* sig_SignalContext_chooseAllocator(
    struct sig_SignalContext* self, const struct sig_MemoryRequest* request,
    struct sig_Status* status);

/**
 * @brief Allocates a signal context for an oversampled region.
 *
 * Its sample rate and block size are the base context's, multiplied by the
 * oversampling factor.
 *
 * @param allocator the allocator to use
 * @param context the base rate signal context
 * @param factor the oversampling factor (2, 4, 8, or 16)
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the factor is not
 * supported. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the oversampled context, or NULL if it could not be created
 */
struct sig_SignalContext* sig_SignalContext_newOversampled(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    uint8_t factor, struct sig_Status* status);

/**
 * @brief Frees an oversampled signal context and its audio settings.
 *
 * @param allocator the allocator used to create the context
 * @param self the oversampled context to free
 */
void sig_SignalContext_destroyOversampled(struct sig_Allocator* allocator,
    struct sig_SignalContext* self);


/**
 * A Buffer holds an array of samples and its length.
 */
struct sig_Buffer {
    /**
     * The number of samples the buffer can store.
     */
    size_t length;

    /**
     * A pointer to the samples.
     */
    float_array_ptr samples;
};

/**
 * @brief Allocates a buffer without initializing its samples.
 *
 * @param allocator the allocator to use
 * @param length the number of samples in the buffer
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new buffer, or NULL if it could not be created
 */
struct sig_Buffer* sig_Buffer_new(struct sig_Allocator* allocator,
    size_t length, struct sig_Status* status);

/**
 * Fills a buffer using the specified array fill function.
 *
 * @param self the buffer to fill
 * @param filler a pointer to an array filler
 */
void sig_Buffer_fill(struct sig_Buffer* self, sig_array_filler filler);

/**
 * Fills a Buffer instance with a value.
 *
 * @param self the buffer instance to fill
 * @param value the value to which all samples will be set
 */
void sig_Buffer_fillWithValue(struct sig_Buffer* self, float value);

/**
 * Fills a Buffer with silence.
 *
 * @param self the buffer to fill with zeroes
 */
void sig_Buffer_fillWithSilence(struct sig_Buffer* self);

/**
 * Fills a Buffer with a waveform using the specified
 * waveform generator function.
 *
 * @param self the buffer to fill
 * @param generate a pointer to a waveform generator function
 * @param sampleRate the sample rate at which to generate the waveform
 * @param phase the initial phase of the waveform
 * @param freq the frequency of the waveform
 */
void sig_Buffer_fillWithWaveform(struct sig_Buffer* self,
    sig_waveform_generator generate, float sampleRate,
    float phase, float freq);

/**
 * Reads from the buffer, truncating the fractional portion of the index.
 *
 * @param self the buffer from which to read
 * @param idx the index (can be fractional) at which to read a sample
 * @return the linearly interpolated sample
 */
float sig_Buffer_read(struct sig_Buffer* self, float idx);

/**
 * Reads from the buffer using linear interpolation.
 *
 * @param self the buffer from which to read
 * @param idx the index (can be fractional) at which to read a sample
 * @return the linearly interpolated sample
 */
float sig_Buffer_readLinear(struct sig_Buffer* self, float idx);

/**
 * Reads from the buffer using linear interpolation using
 * a phase value between 0.0 and 1.0.
 *
 * @param self the buffer from which to read
 * @param phase the phase value from which the index will be derived
 * @return the linearly interpolated sample
 */
inline float sig_Buffer_readLinearAtPhase(struct sig_Buffer* self, float phase);

/**
 * @brief A radix-2 Cooley-Tukey Fast Fourier Transform.
 *
 * Converts between a signal and its spectrum. Signals and spectra are
 * complex. Separate arrays are used for the real and imaginary parts.
 */
struct sig_FFT {
    /**
     * @brief The number of samples to transform.
     */
    size_t length;

    /**
     * @brief A precalculated table of cosines, half the length of the FFT.
     */
    float_array_ptr cosines;

    /**
     * @brief A precalculated table of sines, half the length of the FFT.
     */
    float_array_ptr sines;
};

/**
 * @brief Initialises an FFT.
 *
 * @param self the FFT to initialise
 * @param length the number of samples to transform. Must be a power of two
 * @param cosines an array of length / 2 samples for the cosine table
 * @param sines an array of length / 2 samples for the sine table
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the length is not a
 * power of two.
 */
void sig_FFT_init(struct sig_FFT* self, size_t length,
    float_array_ptr cosines, float_array_ptr sines,
    struct sig_Status* status);

/**
 * @brief Allocates and initialises an FFT.
 *
 * @param allocator the allocator to use
 * @param length the number of samples to transform. Must be a power of two.
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the length is not a
 * power of two. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new FFT, or NULL if there was an error
 */
struct sig_FFT* sig_FFT_new(struct sig_Allocator* allocator, size_t length,
    struct sig_Status* status);

/**
 * @brief Converts a signal into its spectrum in place.
 *
 * @param self the FFT
 * @param real the real part of the signal
 * @param imaginary the imaginary part of the signal, or silence if the signal
 * is real
 */
void sig_FFT_forward(struct sig_FFT* self, float_array_ptr SIG_RESTRICT real,
    float_array_ptr SIG_RESTRICT imaginary);

/**
 * @brief Converts a spectrum into a signal in place.
 *
 * The output is not normalized. To get the original signal back after a
 * forward transform, divide each sample by the length of the FFT.
 *
 * @param self the FFT
 * @param real the real part of the spectrum
 * @param imaginary the imaginary part of the spectrum
 */
void sig_FFT_inverse(struct sig_FFT* self, float_array_ptr SIG_RESTRICT real,
    float_array_ptr SIG_RESTRICT imaginary);

/**
 * @brief Frees an FFT.
 *
 * @param allocator the allocator used to create the instance
 * @param self the FFT to free
 */
void sig_FFT_destroy(struct sig_Allocator* allocator, struct sig_FFT* self);

/**
 * @brief Adds one harmonic of a sine table into a Buffer.
 *
 * @param self the buffer to add into
 * @param sineTable a buffer containing exactly one cycle of a sine wave,
 * the same length as self
 * @param harmonic the harmonic number, which must be less than half the
 * length of the buffer
 * @param gain the gain to apply to the harmonic
 * @param phase the starting phase of the harmonic, in cycles
 */
void sig_Buffer_addHarmonic(struct sig_Buffer* self,
    struct sig_Buffer* sineTable, size_t harmonic, float gain, float phase);

/**
 * @brief Fills a Buffer with one cycle of a band-limited waveform.
 *
 * @param self the buffer to fill. Length must be a power of two
 * @param fft an FFT of the same length as the buffer
 * @param imaginary a scratch array of the same length as the buffer
 * @param shape the waveform to generate
 * @param numHarmonics the number of harmonics to fill, including the fundamental. Must be less than half the length of the buffer
 * @param taper the taper to apply to the harmonics
 */
void sig_Buffer_fillWithHarmonics(struct sig_Buffer* self,
    struct sig_FFT* fft, float_array_ptr SIG_RESTRICT imaginary,
    const struct sig_WaveformShape* shape, size_t numHarmonics,
    enum sig_HarmonicTaper taper);

/**
 * Reads from the buffer using cubic interpolation.
 *
 * @param self the buffer from which to read
 * @param idx the index (can be fractional) at which to read a sample
 * @return the cubic interpolated sample
 */
float sig_Buffer_readCubic(struct sig_Buffer* self, float idx);

/**
 * Destroys a Buffer and frees its memory.
 *
 * After calling this function, the pointer to
 * the buffer instance will no longer be usable.
 *
 * @param allocator the memory allocator to use
 * @param self the buffer instance to destroy
 */
void sig_Buffer_destroy(struct sig_Allocator* allocator, struct sig_Buffer* self);


/**
 * @brief Allocates a buffer that refers to part of another buffer's samples.
 *
 * Destroying the other buffer invalidates the view.
 *
 * @param allocator the allocator to use
 * @param buffer the buffer to refer to
 * @param startIdx the index in the buffer at which the view starts
 * @param length the number of samples in the view
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the view extends past
 * the end of the buffer. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new view, or NULL if it could not be created
 */
struct sig_Buffer* sig_BufferView_new(
    struct sig_Allocator* allocator, struct sig_Buffer* buffer,
    size_t startIdx, size_t length, struct sig_Status* status);

/**
 * Destroys a BufferView.
 * Note that this will not free the samples array,
 * since it is a shared object borrowed from another Buffer.
 *
 * @param allocator the allocator to use
 * @param self the subbuffer to destroy
 */
void sig_BufferView_destroy(struct sig_Allocator* allocator,
    struct sig_Buffer* self);


/**
 * @brief An array of sig_Buffers representing a wavetable.
 *
 */
struct sig_WavetableBank {
    size_t length;
    struct sig_Buffer** waves;
};

/**
 * @brief Initialises a wavetable bank.
 *
 * @param self the bank to initialise
 * @param waves an array of pointers to the bank's tables
 * @param numTables the number of tables
 */
void sig_WavetableBank_init(struct sig_WavetableBank* self,
    struct sig_Buffer** waves, size_t numTables);

/**
 * @brief Allocates a wavetable bank.
 *
 * Does not initialize the samples in the bank's tables.
 *
 * @param allocator the allocator to use
 * @param numTables the number of tables
 * @param tableLength the number of samples in each table
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new bank, or NULL if it could not be created
 */
struct sig_WavetableBank* sig_WavetableBank_new(struct sig_Allocator* allocator,
    size_t numTables, size_t tableLength, struct sig_Status* status);

/**
 * @brief Reads from the bank using linear interpolation between samples
 * and between tables.
 *
 * @param self the wavetable bank
 * @param tableIdx the index of the table to read; fractional values
 * crossfade between neighbouring tables, the last table crossfades back
 * into the first, and values outside 0 to length wrap around
 * @param phase the phase to read at, normalized to 0.0-1.0
 * @return the interpolated sample
 */
inline float sig_WavetableBank_readLinearAtPhase(struct sig_WavetableBank* self,
    float tableIdx, float phase);

void sig_WavetableBank_destroy(struct sig_Allocator* allocator,
    struct sig_WavetableBank* self);

/**
 * @brief A bank of band-limited wavetables for a set of waveforms.
 *
 * Each waveform has a separate table for every octave. Higher octaves
 * contain fewer harmonics to avoid aliasing. Octaves are referred to
 * here as levels.
 *
 * The tables are generated using additive synthesis via an inverse FFT.
 */
struct sig_AdditiveWavetableBank {
    /**
     * @brief The waveforms in the bank.
     */
    const struct sig_WaveformShape* shapes;

    /**
     * @brief The number of waveforms.
     */
    size_t numShapes;

    /**
     * @brief The number of levels.
     */
    size_t numLevels;

    /**
     * @brief The number of samples in each table.
     */
    size_t tableLength;

    /**
     * @brief The lowest frequency in the lowest octave.
     */
    float lowestFrequency;

    /**
     * @brief The highest harmonic frequency supported.
     */
    float maxHarmonicFrequency;

    /**
     * @brief A taper applied to the harmonics.
     */
    enum sig_HarmonicTaper taper;

    /**
     * @brief Wavetables for each level, lowest to highest.
     */
    struct sig_WavetableBank** levels;
};

/**
 * @brief Initialises an additive wavetable bank and generates the waveform tables.
 *
 * The FFT and scratch array are only used during initialisation.
 *
 * @param self the bank to initialise
 * @param shapes waveforms to include
 * @param numShapes the number of waveforms
 * @param levels an array of pointers to a wavetable bank for each level. Each
 * one must contain a table for every waveform
 * @param numLevels the number of levels. Each one covers an octave
 * @param tableLength the number of samples in each table. Must be a power of
 * two
 * @param lowestFrequency the frequency at the bottom of the lowest level
 * @param maxHarmonicFrequency the highest frequency a harmonic can have. Any
 * harmonics above it are left out, except for the fundamental
 * @param taper the taper to apply to the harmonics
 * @param fft an FFT of the same length as the tables
 * @param imaginary a scratch array of the same length as the tables
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the table length is
 * not a power of two.
 */
void sig_AdditiveWavetableBank_init(struct sig_AdditiveWavetableBank* self,
    const struct sig_WaveformShape* shapes, size_t numShapes,
    struct sig_WavetableBank** levels, size_t numLevels, size_t tableLength,
    float lowestFrequency, float maxHarmonicFrequency,
    enum sig_HarmonicTaper taper, struct sig_FFT* fft,
    float_array_ptr SIG_RESTRICT imaginary, struct sig_Status* status);

/**
 * @brief Allocates an additive wavetable bank and generates the waveform tables.
 *
 * The tables use numLevels * numShapes * tableLength samples of memory.
 *
 * @param allocator the allocator to use
 * @param shapes waveforms to include
 * They are copied into the bank.
 * @param numShapes the number of waveforms
 * @param numLevels the number of levels. Each one covers an octave
 * @param tableLength the number of samples in each table. Must be a power of
 * two
 * @param lowestFrequency the frequency at the bottom of the lowest level
 * @param maxHarmonicFrequency the highest frequency a harmonic can have. Any
 * harmonics above it are left out, except for the fundamental
 * @param taper the taper to apply to the harmonics
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the table length is
 * not a power of two. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new bank, or NULL if there was an error
 */
struct sig_AdditiveWavetableBank* sig_AdditiveWavetableBank_new(
    struct sig_Allocator* allocator, const struct sig_WaveformShape* shapes,
    size_t numShapes, size_t numLevels, size_t tableLength,
    float lowestFrequency, float maxHarmonicFrequency,
    enum sig_HarmonicTaper taper, struct sig_Status* status);

/**
 * @brief Gets the number of harmonics for a level.
 *
 * @param self the bank
 * @param level the level
 * @return the number of harmonics, including the fundamental
 */
size_t sig_AdditiveWavetableBank_numHarmonics(
    struct sig_AdditiveWavetableBank* self, size_t level);

/**
 * @brief Generates the tables in a bank.
 *
 * @param self the bank
 * @param fft an FFT of the same length as the tables
 * @param imaginary a scratch array of the same length as the tables
 */
void sig_AdditiveWavetableBank_fill(
    struct sig_AdditiveWavetableBank* self, struct sig_FFT* fft,
    float_array_ptr SIG_RESTRICT imaginary);

/**
 * @brief Calculates the level to read from for a frequency.
 *
 * @param self the bank
 * @param frequency the frequency. Can be negative.
 * @return the level. Fractional values are between two levels.
 */
inline float sig_AdditiveWavetableBank_levelForFrequency(
    struct sig_AdditiveWavetableBank* self, float frequency);

/**
 * @brief Reads a sample from the bank using linear interpolation.
 *
 * Fractional levels and table indexes crossfade between neighbours.
 *
 * @param self the bank
 * @param level the level to read, from 0 to numLevels - 1
 * @param tableIdx the index of the waveform to read. Wraps
 * @param phase the normalized phase
 * @return the sample
 */
inline float sig_AdditiveWavetableBank_readLinearAtPhase(
    struct sig_AdditiveWavetableBank* self, float level, float tableIdx,
    float phase);

/**
 * @brief Frees a bank that was created with sig_AdditiveWavetableBank_new().
 *
 * @param allocator the allocator used to create the bank
 * @param self the bank to free
 */
void sig_AdditiveWavetableBank_destroy(struct sig_Allocator* allocator,
    struct sig_AdditiveWavetableBank* self);


/**
 * @brief Allocates an uninitialized array of samples.
 *
 * @param allocator the allocator to use
 * @param length the number of samples in the array
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new array, or NULL if it could not be created or its length is 0
 */
float_array_ptr sig_samples_new(struct sig_Allocator* allocator,
    size_t length, struct sig_Status* status);

/**
 * @brief Allocates a block of uninitialized samples.
 *
 * @param allocator the allocator to use
 * @param audioSettings the audio settings, which contain the block size
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new block, or NULL if it could not be created
 */
float_array_ptr sig_AudioBlock_new(struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, struct sig_Status* status);

/**
 * @brief Allocates a block of samples with the same value.
 *
 * @param allocator the allocator to use
 * @param audioSettings the audio settings, which contain the block size
 * @param value the value of each sample
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new block, or NULL if it could not be created
 */
float_array_ptr sig_AudioBlock_newWithValue(
    struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings,
    float value, struct sig_Status* status);

/**
 * @brief Allocates a block of silent samples.
 *
 * @param allocator the allocator to use
 * @param audioSettings the audio settings, which contain the block size
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new block, or NULL if it could not be created
 */
float_array_ptr sig_AudioBlock_newSilent(struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, struct sig_Status* status);
void sig_AudioBlock_destroy(struct sig_Allocator* allocator,
    float_array_ptr self);



/**
 * @brief A modulatable delay line
 * with support for comb and allpass configurations.
 *
 */
struct sig_DelayLine {
    struct sig_Buffer* buffer;
    size_t writeIdx;
};

/**
 * @brief Calculates how much memory a delay line needs.
 *
 * @param maxDelayLength the number of samples in the delay line
 * @return the size of the delay line and its buffer in bytes
 */
size_t sig_DelayLine_size(size_t maxDelayLength);

/**
 * @brief Allocates a silent delay line.
 *
 * @param allocator the allocator to use
 * @param maxDelayLength the number of samples in the delay line
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new delay line, or NULL if it could not be created
 */
struct sig_DelayLine* sig_DelayLine_new(struct sig_Allocator* allocator,
    size_t maxDelayLength, struct sig_Status* status);

/**
 * @brief Allocates a silent delay line with a length in seconds.
 *
 * @param allocator the allocator to use
 * @param audioSettings the audio settings, which contain the sample rate
 * @param maxDelaySecs the length of the delay line in seconds
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new delay line, or NULL if it could not be created
 */
struct sig_DelayLine* sig_DelayLine_newSeconds(struct sig_Allocator* allocator,
    struct sig_AudioSettings* audioSettings, float maxDelaySecs,
    struct sig_Status* status);

/**
 * @brief Allocates a delay line that uses an existing buffer.
 *
 * sig_DelayLine_destroy() also destroys the buffer.
 *
 * @param allocator the allocator to use
 * @param buffer the delay line's samples, which are silenced. If the delay line
 * could not be created, the caller must still destroy the buffer.
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new delay line, or NULL if it could not be created
 */
struct sig_DelayLine* sig_DelayLine_newWithTransferredBuffer(
    struct sig_Allocator* allocator, struct sig_Buffer* buffer,
    struct sig_Status* status);

void sig_DelayLine_init(struct sig_DelayLine* self);

/**
 * @brief Reads from the delay line without interpolation.
 * This function does not support fractional delay times.
 *
 * The newest sample is at position 1. Position 0 also reads the newest
 * sample.
 *
 * @param self the delay line to read from
 * @param readPos the position (in samples) at which to read from the delay
 * @return float the output of the delay line
 */
inline float sig_DelayLine_readAt(struct sig_DelayLine* self, size_t readPos);

/**
 * @brief Reads from the delay line using linear interpolation.
 * This function supports fractional delay times.
 *
 * The newest sample is at position 1. Positions below 1 read the newest
 * sample.
 *
 * @param self the delay line to read from
 * @param readPos the position (in samples) at which to read from the delay
 * @return float the output of the delay line
 */
inline float sig_DelayLine_linearReadAt(struct sig_DelayLine* self, float readPos);

/**
 * @brief Reads from the delay line using cubic interpolation.
 * This function supports fractional delay times.
 *
 * The newest sample is at position 1, and the oldest is at the length of the
 * delay line. Positions below 1 read the newest sample.
 *
 * @param self the delay line to read from
 * @param readPos the position (in samples) at which to read from the delay
 * @return float the output of the delay line
 */
inline float sig_DelayLine_cubicReadAt(struct sig_DelayLine* self, float readPos);

/**
 * @brief Reads from the delay line using allpass interpolation.
 * This function supports fractional delay times.
 *
 * The newest sample is at position 1. Positions below 1 are treated as
 * position 1.
 *
 * @param self the delay line to read from
 * @param readPos the position (in samples) to read from the delay at
 * @param previousSample the previous interpolated sample from the delay line
 * @return float the output of the delay line
 */
inline float sig_DelayLine_allpassReadAt(struct sig_DelayLine* self,
    float readPos, float previousSample);

/**
 * @brief Reads from the delay line without interpolation.
 * This function does not support fractional delay times, and will truncate
 * the delay time tap down to the nearest sample.
 *
 * @param self the delay line to read from
 * @param tapTime the time (in seconds) at which to read from the delay
 * @param sampleRate the current sample rate
 * @return float the output of the delay line
 */
inline float sig_DelayLine_readAtTime(struct sig_DelayLine* self, float source,
    float tapTime, float sampleRate);

/**
 * @brief Reads from the delay line at the specified time
 * (in seconds) using linear interpolation.
 * This function supports fractional delay times.
 *
 * @param self the delay line to read from
 * @param tapTime the time (in seconds) at which to read from the delay
 * @param sampleRate the current sample rate
 * @return float the output of the delay line
 */
inline float sig_DelayLine_linearReadAtTime(struct sig_DelayLine* self, float source,
    float tapTime, float sampleRate);

/**
 * @brief Reads from the delay line at the specified time
 * (in seconds) using cubic interpolation.
 * This function supports fractional delay times.
 *
 * @param self the delay line to read from
 * @param tapTime the time (in seconds) at which to read from the delay
 * @param sampleRate the current sample rate
 * @return float the output of the delay line
 */
inline float sig_DelayLine_cubicReadAtTime(struct sig_DelayLine* self, float source,
    float tapTime, float sampleRate);

/**
 * @brief Reads from the delay line at the specified time using allpass interpolation.
 *
 * This function supports fractional delay times. All times are in seconds.
 *
 * @param self the delay line to read from
 * @param tapTime the time at which to read from the delay
 * @param sampleRate the current sample rate
 * @param previousSample the previous interpolated sample from the delay line
 * @return float the output of the delay line
 */
inline float sig_DelayLine_allpassReadAtTime(struct sig_DelayLine* self,
    float source, float tapTime, float sampleRate, float previousSample);

inline float sig_DelayLine_readAtTimes(struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains, size_t numTaps,
    float sampleRate, float timeScale);

inline float sig_DelayLine_linearReadAtTimes(struct sig_DelayLine* self,
    float source, float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale);

inline float sig_DelayLine_cubicReadAtTimes(struct sig_DelayLine* self,
    float source, float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale);

inline void sig_DelayLine_write(struct sig_DelayLine* self, float sample);

inline float sig_DelayLine_calcFeedbackGain(float delayTime, float decayTime);

inline float sig_DelayLine_feedback(float sample, float read, float g);

inline float sig_DelayLine_comb(struct sig_DelayLine* self, float sample,
    size_t readPos, float g);

/**
 * @brief A linearly interpolated feedback comb filter.
 *
 * This function supports fractional read positions.
 *
 * @param self the delay line to read from and write to
 * @param sample the input sample
 * @param readPos the sample position in the delay line to read from, relative to the last write
 * @param g the feedback gain applied to the delayed sample before it is
 * mixed with the input and written back into the delay line
 * @return float the delayed sample read from the delay line
 */
inline float sig_DelayLine_linearComb(struct sig_DelayLine* self, float sample,
    float readPos, float g);

inline float sig_DelayLine_cubicComb(struct sig_DelayLine* self, float sample,
    float readPos, float g);

inline float sig_DelayLine_allpass(struct sig_DelayLine* self, float sample,
    size_t readPos, float g);

inline float sig_DelayLine_linearAllpass(struct sig_DelayLine* self,
    float sample, float readPos, float g);

inline float sig_DelayLine_cubicAllpass(struct sig_DelayLine* self, float sample,
    float readPos, float g);

void sig_DelayLine_destroy(struct sig_Allocator* allocator,
    struct sig_DelayLine* self);

/**
 * @brief Allocates an oversampling design with empty stages.
 *
 * @param allocator the allocator to use
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if the allocation fails.
 * @return struct sig_filter_OversamplingDesign* the new design, or NULL if it
 * could not be created
 */
struct sig_filter_OversamplingDesign* sig_filter_OversamplingDesign_new(
    struct sig_Allocator* allocator, struct sig_Status* status);

/**
 * @brief Destroys an oversampling design.
 *
 * Does not free the stage tables.
 *
 * @param allocator the allocator to use
 * @param self the design to destroy
 */
void sig_filter_OversamplingDesign_destroy(struct sig_Allocator* allocator,
    struct sig_filter_OversamplingDesign* self);

/**
 * @brief Increases the sample rate of a signal by a factor of 2, 4, 8, or 16,
 * using a cascade of half-band filters.
 */
struct sig_filter_Upsampler {
    /**
     * @brief The filter design used by the cascade.
     */
    const struct sig_filter_OversamplingDesign* design;

    /**
     * @brief The oversampling factor.
     */
    uint8_t factor;

    /**
     * @brief The maximum number of input samples in a block.
     */
    size_t maxBlockSize;

    /**
     * @brief The delay of the cascade at DC, in samples at the input rate.
     */
    float latency;

    /**
     * @brief The filter memory for each stage.
     */
    float_array_ptr state[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The output block for each stage except the last one.
     */
    float_array_ptr blocks[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The offset of each FIR stage's history in its filter memory.
     */
    size_t historyStart[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The delay that an FIR cascade applies to the input of its last
     * stage, in samples at that stage's input rate.
     *
     * It makes the latency of a round trip through an upsampler and a
     * downsampler a whole number of samples.
     */
    size_t lastStageDelay;

    /**
     * @brief The number of input samples processed since an IIR cascade's
     * filter memory was last checked for denormal values.
     */
    size_t samplesSinceDenormalCheck;
};

/**
 * @brief Allocates and initialises an upsampler.
 *
 * @param allocator the allocator to use
 * @param design the filters to use
 * @param factor the oversampling factor (2, 4, 8, or 16)
 * @param maxBlockSize the maximum number of input samples in a block
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the design is NULL,
 * the factor is not supported, or the maximum block size is 0.
 * SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new upsampler, or NULL if it could not be created
 */
struct sig_filter_Upsampler* sig_filter_Upsampler_new(
    struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status);

/**
 * @brief Initialises an upsampler, clearing its filter memory.
 *
 * @param self the upsampler to initialise
 */
void sig_filter_Upsampler_init(struct sig_filter_Upsampler* self);

/**
 * @brief Increases the sample rate of a block.
 *
 * @param self the upsampler
 * @param in the input samples
 * @param length the number of input samples
 * @param out an array that receives length * factor output samples
 * @param status the result. SIG_ERROR_EXCEEDS_CAPACITY if the length is
 * greater than the maximum block size, in which case out is not written to.
 */
void sig_filter_Upsampler_generate(struct sig_filter_Upsampler* self,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out, struct sig_Status* status);

/**
 * @brief Frees an upsampler that was created with sig_filter_Upsampler_new().
 *
 * @param allocator the allocator used to create the upsampler
 * @param self the upsampler to free
 */
void sig_filter_Upsampler_destroy(struct sig_Allocator* allocator,
    struct sig_filter_Upsampler* self);

/**
 * @brief Reduces the sample rate of a signal by a factor of 2, 4, 8, or 16,
 * using a cascade of half-band filters.
 */
struct sig_filter_Downsampler {
    /**
     * @brief The filter design used by the cascade.
     */
    const struct sig_filter_OversamplingDesign* design;

    /**
     * @brief The oversampling factor.
     */
    uint8_t factor;

    /**
     * @brief The maximum number of output samples in a block.
     */
    size_t maxBlockSize;

    /**
     * @brief The delay of the cascade at DC, in samples at the output rate.
     */
    float latency;

    /**
     * @brief The filter memory for each stage.
     */
    float_array_ptr state[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The output block for each stage except the last one.
     */
    float_array_ptr blocks[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The offset of each FIR stage's history in its even sample line.
     */
    size_t evenHistoryStart[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The offset of each FIR stage's history in its odd sample line.
     */
    size_t oddHistoryStart[sig_OVERSAMPLING_MAX_STAGES];

    /**
     * @brief The number of input samples processed since an IIR cascade's
     * filter memory was last checked for denormal values.
     */
    size_t samplesSinceDenormalCheck;
};

/**
 * @brief Allocates and initialises a downsampler.
 *
 * @param allocator the allocator to use
 * @param design the filters to use
 * @param factor the oversampling factor (2, 4, 8, or 16)
 * @param maxBlockSize the maximum number of output samples in a block
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the design is NULL,
 * the factor is not supported, or the maximum block size is 0.
 * SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new downsampler, or NULL if it could not be created
 */
struct sig_filter_Downsampler* sig_filter_Downsampler_new(
    struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status);

/**
 * @brief Initialises a downsampler, clearing its filter memory.
 *
 * @param self the downsampler to initialise
 */
void sig_filter_Downsampler_init(struct sig_filter_Downsampler* self);

/**
 * @brief Reduces the sample rate of a block.
 *
 * @param self the downsampler
 * @param in the length * factor input samples
 * @param length the number of output samples
 * @param out an array that receives length output samples
 * @param status the result. SIG_ERROR_EXCEEDS_CAPACITY if the length is
 * greater than the maximum block size, in which case out is not written to.
 */
void sig_filter_Downsampler_generate(struct sig_filter_Downsampler* self,
    float_array_ptr SIG_RESTRICT in, size_t length,
    float_array_ptr SIG_RESTRICT out, struct sig_Status* status);

/**
 * @brief Frees a downsampler that was created with
 * sig_filter_Downsampler_new().
 *
 * @param allocator the allocator used to create the downsampler
 * @param self the downsampler to free
 */
void sig_filter_Downsampler_destroy(struct sig_Allocator* allocator,
    struct sig_filter_Downsampler* self);

/**
 * @brief An upsampler, a downsampler, and a block for processing samples at the
 * higher rate.
 */
struct sig_filter_Oversampler {
    /**
     * @brief The upsampler.
     */
    struct sig_filter_Upsampler* upsampler;

    /**
     * @brief The downsampler.
     */
    struct sig_filter_Downsampler* downsampler;

    /**
     * @brief The samples at the higher rate.
     *
     * Its length is the maximum block size multiplied by the factor.
     */
    float_array_ptr block;

    /**
     * @brief The delay of a round trip through both cascades at DC, in samples
     * at the lower rate.
     */
    float latency;
};

/**
 * @brief Allocates and initialises an oversampler.
 *
 * @param allocator the allocator to use
 * @param design the filters to use
 * @param factor the oversampling factor (2, 4, 8, or 16)
 * @param maxBlockSize the maximum number of samples in a block at the lower
 * rate
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the design is NULL,
 * the factor is not supported, or the maximum block size is 0.
 * SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new oversampler, or NULL if it could not be created
 */
struct sig_filter_Oversampler* sig_filter_Oversampler_new(
    struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status);

/**
 * @brief Initialises an oversampler, clearing its filter memory.
 *
 * @param self the oversampler to initialise
 */
void sig_filter_Oversampler_init(struct sig_filter_Oversampler* self);

/**
 * @brief Frees an oversampler that was created with
 * sig_filter_Oversampler_new().
 *
 * @param allocator the allocator used to create the oversampler
 * @param self the oversampler to free
 */
void sig_filter_Oversampler_destroy(struct sig_Allocator* allocator,
    struct sig_filter_Oversampler* self);

inline float sig_mix_linearXFade(float left, float right, float mix);

inline float sig_shape_sineWavefolder(float x, float gain, float factor);

/**
 * @brief Soft clips a sample to the range -1.0 to 1.0.
 *
 * Below the threshold, the sample will pass through unchanged.
 * Above it, the sample will be compressed, approaching full scale
 * asymptotically without exceeding it.
 *
 * The threshold is specified in the range 0.0 to 0.99. A value
 * of 0.0 compresses the whole signal.
 *
 * @param x the sample to clip
 * @param threshold the magnitude above which compression begins
 * @return float the clipped sample
 */
inline float sig_shape_softClip(float x, float threshold);

// TODO: Should the signal argument at least be defined
// as a struct sig_Signal*, rather than void*?
// Either way, this is cast by the implementation to whatever
// concrete Signal type is appropriate.
typedef void (*sig_generateFn)(void* signal);

/**
 * @brief Resets the state of a Signal.
 *
 * @param signal the Signal to reset
 * @param context the signal context
 */
typedef void (*sig_resetFn)(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Prepares a Signal to generate audio with its current settings.
 *
 * @param signal the Signal to prepare
 * @param context the signal context
 * @param status the result
 */
typedef void (*sig_prepareFn)(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Frees the memory allocated by a Signal's sig_prepareFn.
 *
 * @param signal the Signal
 */
typedef void (*sig_releaseFn)(void* signal);

/**
 * @brief How often a port's value changes.
 */
enum sig_spec_PortRate {
    /**
     * @brief Once per block.
     */
    SIG_SPEC_PORT_RATE_CONTROL,

    /**
     * @brief Every sample.
     */
    SIG_SPEC_PORT_RATE_AUDIO
};

/**
 * @brief Describes a Port, which generalizes over an input, parameter, or output of a Signal.
 */
struct sig_spec_Port {
    /**
     * @brief The name of the port.
     */
    const char* name;

    /**
     * @brief The offset of the port's member in the Signal's struct in bytes.
     */
    size_t offset;

    /**
     * @brief How often the port's value changes.
     */
    enum sig_spec_PortRate rate;

    /**
     * @brief The default value of an input or parameter.
     *
     * An audio rate input must default to 0, 1, sig_DEFAULT_OSCILLATOR_FREQUENCY,
     * or sig_DEFAULT_FILTER_FREQUENCY.
     */
    float defaultValue;
};

/**
 * @brief The number of ports in an array.
 *
 * @param ports the array, which must not be a pointer
 * @return the number of ports
 */
#define sig_spec_NUM_PORTS(ports) (sizeof(ports) / sizeof(struct sig_spec_Port))

/**
 * @brief The offset of a member in a Signal's struct in bytes.
 *
 * The compiler warns if the member isn't of the expected type.
 *
 * @param T the name of the Signal's struct
 * @param member the member
 * @param M the expected type of the member
 * @return the offset
 */
#define sig_spec_OFFSET(T, member, M) (offsetof(struct T, member) + \
    0 * sizeof((M*) 0 == &((struct T*) 0)->member))

/**
 * @brief Initializes a port for an audio rate input.
 *
 * @param T the name of the Signal's struct
 * @param member the member of the struct's inputs that names the port
 * @param value the default value
 */
#define sig_spec_INPUT(T, member, value) { \
    #member, \
    sig_spec_OFFSET(T, inputs.member, float_array_ptr), \
    SIG_SPEC_PORT_RATE_AUDIO, \
    value \
}

/**
 * @brief Initializes a port for a control rate parameter.
 *
 * @param T the name of the Signal's struct
 * @param member the member of the struct's parameters that names the port
 * @param value the default value
 */
#define sig_spec_PARAMETER(T, member, value) { \
    #member, \
    sig_spec_OFFSET(T, parameters.member, float), \
    SIG_SPEC_PORT_RATE_CONTROL, \
    value \
}

/**
 * @brief Initializes a port for an audio rate output.
 *
 * @param T the name of the Signal's struct
 * @param member the member of the struct's outputs that names the port
 */
#define sig_spec_OUTPUT(T, member) { \
    #member, \
    sig_spec_OFFSET(T, outputs.member, float_array_ptr), \
    SIG_SPEC_PORT_RATE_AUDIO, \
    0.0f \
}

/**
 * @brief Describes a type of Signal.
 */
struct sig_spec_Signal {
    /**
     * @brief The global name of the Signal type.
     */
    const char* name;

    /**
     * @brief The size of the Signal's struct in bytes.
     */
    size_t size;

    /**
     * @brief The Signal's inputs and parameters.
     */
    const struct sig_spec_Port* inputs;

    /**
     * @brief The number of inputs and parameters.
     */
    size_t numInputs;

    /**
     * @brief The Signal's outputs.
     */
    const struct sig_spec_Port* outputs;

    /**
     * @brief The number of outputs.
     */
    size_t numOutputs;

    /**
     * @brief The Signal's prepare function.
     *
     * NULL if the type has nothing to prepare.
     */
    sig_prepareFn prepare;

    /**
     * @brief The Signal's release function, which frees whatever was allocated by
     * the prepare function.
     *
     * NULL if the type has nothing to free.
     */
    sig_releaseFn release;

    /**
     * @brief The function that resets a Signal's state.
     *
     * NULL if the type has no state.
     */
    sig_resetFn reset;

    /**
     * @brief The type's sample generation function.
     */
    sig_generateFn generate;
};

/**
 * @brief The base Signal type.
 */
struct sig_Signal {
    /**
     * @brief The Signal's audio settings.
     */
    struct sig_AudioSettings* audioSettings;

    /**
     * @brief The Signal's sample generation function.
     */
    sig_generateFn generate;

    /**
     * @brief The Signal's type specification.
     */
    const struct sig_spec_Signal* spec;
};

/**
 * @brief Finds a port by name.
 *
 * @param ports the ports to search
 * @param numPorts the number of ports
 * @param name the name of the port
 * @return the port or NULL if no port matches the specified name
 */
const struct sig_spec_Port* sig_spec_findPort(
    const struct sig_spec_Port* ports, size_t numPorts, const char* name);

/**
 * @brief Finds an input or parameter of a type of Signal by name.
 *
 * @param spec the specification of the type
 * @param name the name of the input or parameter
 * @return the port or NULL if no port matches the specified name
 */
const struct sig_spec_Port* sig_spec_findInput(
    const struct sig_spec_Signal* spec, const char* name);

/**
 * @brief Finds an output of a type of Signal by name.
 *
 * @param spec the specification of the type
 * @param name the name of the output
 * @return the output or NULL if no output matches the specified name
 */
const struct sig_spec_Port* sig_spec_findOutput(
    const struct sig_spec_Signal* spec, const char* name);

/**
 * @brief Gets the value of a Signal's control rate port.
 *
 * @param signal the Signal
 * @param port the port, which must be control rate
 * @return the address of the value
 */
float* sig_spec_valueAt(void* signal, const struct sig_spec_Port* port);

/**
 * @brief Gets the block of a Signal's audio rate port.
 *
 * @param signal the Signal
 * @param port the port, which must be audio rate
 * @return the address of the pointer to the block
 */
float_array_ptr* sig_spec_blockAt(void* signal,
    const struct sig_spec_Port* port);

/**
 * @brief Initializes a Signal that has already been allocated.
 *
 * The Signal has no outputs until the caller assigns them.
 *
 * @param signal the Signal to initialize
 * @param context the signal context
 * @param spec the specification of the Signal's type
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the default of an
 * audio rate input isn't supported. The input is then silent.
 */
void sig_Signal_init(void* signal, struct sig_SignalContext* context,
    const struct sig_spec_Signal* spec, struct sig_Status* status);

/**
 * @brief Sets a Signal's inputs and parameters to their default values.
 *
 * @param signal the Signal, which must have a specification
 * @param context the signal context
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the default of an
 * audio rate input isn't supported. The input is then silent.
 */
void sig_Signal_setDefaults(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a Signal.
 *
 * @param signal the Signal, which must have a specification
 * @param context the signal context
 */
void sig_Signal_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Prepares a Signal to generate audio with its current settings.
 *
 * Resets the Signal. Don't call this from the audio callback.
 *
 * @param signal the Signal, which must have a specification
 * @param context the signal context
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the Signal is NULL or
 * a parameter isn't valid. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 */
void sig_Signal_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Creates a new Signal from a specification.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param spec the specification of the Signal's type
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * SIG_ERROR_INVALID_ARGUMENT if the default of an audio rate input isn't
 * supported.
 * @return the new Signal or NULL if it could not be created
 */
void* sig_Signal_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, const struct sig_spec_Signal* spec,
    struct sig_Status* status);

/**
 * @brief Frees a Signal, its outputs, and the memory that it prepared.
 *
 * If the type has its own _destroy function, call that instead.
 *
 * @param allocator the allocator used to create the Signal
 * @param signal the Signal to destroy, which must have a specification
 */
void sig_Signal_destroy(struct sig_Allocator* allocator, void* signal);

/**
 * @brief Writes silence to all of a Signal's outputs.
 *
 * @param signal the Signal, which must have a specification
 */
void sig_Signal_silenceOutputs(void* signal);

/**
 * @brief A vocabulary entry for a Signal type.
 */
struct sig_spec_VocabularyEntry {
    /**
     * @brief The C name of the specification.
     */
    const char* symbol;

    /**
     * @brief The specification.
     */
    const struct sig_spec_Signal* spec;
};

/**
 * @brief Initializes a vocabulary entry for a Signal type.
 *
 * @param T the C name of the type
 */
#define sig_spec_VOCABULARY_ENTRY(T) { #T "_spec", &T##_spec }

/**
 * @brief A list of Signal types.
 */
struct sig_spec_Vocabulary {
    /**
     * @brief All entries in the vocabulary.
     */
    const struct sig_spec_VocabularyEntry* entries;

    /**
     * @brief The number of entries.
     */
    size_t numEntries;
};

/**
 * @brief The vocabulary for Signaletic's built-in Signal types.
 */
extern const struct sig_spec_Vocabulary sig_dsp_vocabulary;

/**
 * @brief Sets a parameter by name.
 *
 * @param signal the Signal to change
 * @param name the name of the parameter
 * @param value the new parameter value
 * @param status the result. SIG_ERROR_NAME_NOT_FOUND if the Signal doesn't have
 * an input or parameter with this name. SIG_ERROR_INVALID_ARGUMENT if the
 * Signal doesn't have a specification, or if the input is audio rate.
 */
void sig_Signal_set(void* signal, const char* name, float value,
    struct sig_Status* status);

/**
 * @brief Connects a Signal's output to another Signal's input by name.
 *
 * @param source the Signal to read from
 * @param outputName the name of the source's output
 * @param reader the Signal to connect to
 * @param inputName the name of the reader's input
 * @param status the result. SIG_ERROR_NAME_NOT_FOUND if the source doesn't have
 * an output with this name, or if the reader doesn't have an input or parameter
 * with this name. SIG_ERROR_INVALID_ARGUMENT if either Signal doesn't have a
 * specification, or if the input is control rate.
 */
void sig_Signal_connect(void* source, const char* outputName,
    void* reader, const char* inputName, struct sig_Status* status);

#define sig_CONNECT_TO_SILENCE(signal, inputName, context)\
    signal->inputs.inputName = context->silence->outputs.main;

#define sig_CONNECT_TO_UNITY(signal, inputName, context)\
    signal->inputs.inputName = context->unity->outputs.main;

struct sig_Signal_SingleSourceInput {
    float_array_ptr source;
};

struct sig_Signal_SingleMonoOutput {
    float_array_ptr main;
};


void sig_evaluateSignals(struct sig_List* signalList);

/**
 * @brief Prepares every Signal in a list.
 *
 * @param signalList the Signals to prepare
 * @param context the signal context
 * @param status the result. See sig_Signal_prepare().
 */
void sig_prepareSignals(struct sig_List* signalList,
    struct sig_SignalContext* context, struct sig_Status* status);

struct sig_SignalEvaluator;

typedef void (*sig_SignalEvaluator_evaluate)(
    struct sig_SignalEvaluator* self);

struct sig_SignalEvaluator {
    sig_SignalEvaluator_evaluate evaluate;
};

struct sig_SignalListEvaluator {
    sig_SignalEvaluator_evaluate evaluate;
    struct sig_List* signalList;
};

/**
 * @brief Allocates an evaluator for a list of Signals.
 *
 * @param allocator the allocator to use
 * @param signalList the Signals to evaluate, in order
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new evaluator, or NULL if it could not be created
 */
struct sig_SignalListEvaluator* sig_SignalListEvaluator_new(
    struct sig_Allocator* allocator, struct sig_List* signalList,
    struct sig_Status* status);

void sig_SignalListEvaluator_init(
    struct sig_SignalListEvaluator* self, struct sig_List* signalList);

void sig_SignalListEvaluator_evaluate(
    struct sig_SignalEvaluator* self);

void sig_SignalListEvaluator_destroy(struct sig_Allocator* allocator,
    struct sig_SignalListEvaluator* self);


struct sig_dsp_Value_Parameters {
    float value;
};

/**
 * @brief A signal that outputs a value.
 * This is intended to be used for values that may change periodically as a
 * result of user input.
 */
struct sig_dsp_Value {
    struct sig_Signal signal;
    struct sig_dsp_Value_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    float lastSample;
};

/**
 * @brief The specification of sig_dsp_Value.
 */
extern const struct sig_spec_Signal sig_dsp_Value_spec;

struct sig_dsp_Value* sig_dsp_Value_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);
void sig_dsp_Value_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Value_generate(void* signal);
void sig_dsp_Value_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Value* self);

struct sig_dsp_ConstantValue_Parameters {
    /**
     * @brief The value to output.
     */
    float value;
};

// TODO: Could this be replaced with a sig_dsp_Value that is
// only generated once, at instantiation time?
/**
 * @brief A signal whose value is constant throughout its lifetime.
 */
struct sig_dsp_ConstantValue {
    struct sig_Signal signal;
    struct sig_dsp_ConstantValue_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_ConstantValue.
 */
extern const struct sig_spec_Signal sig_dsp_ConstantValue_spec;

/**
 * @brief Creates a new ConstantValue Signal and fills its output with a value.
 *
 * The Signal does not need to be evaluated.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param value the value to output
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_ConstantValue* sig_dsp_ConstantValue_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    float value, struct sig_Status* status);
void sig_dsp_ConstantValue_generate(void* signal);
void sig_dsp_ConstantValue_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ConstantValue* self);


struct sig_dsp_Abs {
    struct sig_Signal signal;
    struct sig_Signal_SingleSourceInput inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Abs.
 */
extern const struct sig_spec_Signal sig_dsp_Abs_spec;

struct sig_dsp_Abs* sig_dsp_Abs_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Abs_generate(void* signal);
void sig_dsp_Abs_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Abs* self);


struct sig_dsp_Clamp_Parameters {
    float min;
    float max;
};

struct sig_dsp_Clamp {
    struct sig_Signal signal;
    struct sig_Signal_SingleSourceInput inputs;
    struct sig_dsp_Clamp_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Clamp.
 */
extern const struct sig_spec_Signal sig_dsp_Clamp_spec;

struct sig_dsp_Clamp* sig_dsp_Clamp_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Clamp_generate(void* signal);
void sig_dsp_Clamp_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Clamp* self);

/**
 * @brief The parameters of a Detent Signal.
 */
struct sig_dsp_Detent_Parameters {
    /**
     * @brief How close a sample must be to a whole number to snap it.
     *
     * Defaults to 0.01.
     */
    float tolerance;
};

/**
 * @brief Rounds each sample to the nearest whole number if it is within a
 * tolerance threshold.
 *
 * Inputs:
 *  - source: the signal to snap
 */
struct sig_dsp_Detent {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The Signal's inputs.
     */
    struct sig_Signal_SingleSourceInput inputs;

    /**
     * @brief The Signal's parameters.
     */
    struct sig_dsp_Detent_Parameters parameters;

    /**
     * @brief The Signal's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Detent.
 */
extern const struct sig_spec_Signal sig_dsp_Detent_spec;

/**
 * @brief Allocates and initialises a Detent Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_Detent* sig_dsp_Detent_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the Detent Signal
 */
void sig_dsp_Detent_generate(void* signal);

/**
 * @brief Frees a Detent Signal that was created with sig_dsp_Detent_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_Detent_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Detent* self);


struct sig_dsp_ScaleOffset_Parameters {
    float scale;
    float offset;
};

struct sig_dsp_ScaleOffset {
    struct sig_Signal signal;
    struct sig_Signal_SingleSourceInput inputs;
    struct sig_dsp_ScaleOffset_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_ScaleOffset.
 */
extern const struct sig_spec_Signal sig_dsp_ScaleOffset_spec;

struct sig_dsp_ScaleOffset* sig_dsp_ScaleOffset_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_ScaleOffset_generate(void* signal);
void sig_dsp_ScaleOffset_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ScaleOffset* self);


struct sig_dsp_Sine {
    struct sig_Signal signal;
    struct sig_Signal_SingleSourceInput inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Sine.
 */
extern const struct sig_spec_Signal sig_dsp_Sine_spec;

struct sig_dsp_Sine* sig_dsp_Sine_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Sine_generate(void* signal);
void sig_dsp_Sine_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Sine* self);


struct sig_dsp_BinaryOp_Inputs {
    float_array_ptr left;
    float_array_ptr right;
};

struct sig_dsp_BinaryOp {
    struct sig_Signal signal;
    struct sig_dsp_BinaryOp_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Add, which is a sig_dsp_BinaryOp.
 */
extern const struct sig_spec_Signal sig_dsp_Add_spec;

struct sig_dsp_BinaryOp* sig_dsp_Add_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Add_generate(void* signal);
void sig_dsp_Add_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self);

/**
 * @brief The specification of sig_dsp_Sub, which is a sig_dsp_BinaryOp.
 */
extern const struct sig_spec_Signal sig_dsp_Sub_spec;

struct sig_dsp_BinaryOp* sig_dsp_Sub_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Sub_generate(void* signal);
void sig_dsp_Sub_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self);

/**
 * @brief The specification of sig_dsp_Mul, which is a sig_dsp_BinaryOp.
 */
extern const struct sig_spec_Signal sig_dsp_Mul_spec;

struct sig_dsp_BinaryOp* sig_dsp_Mul_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Mul_generate(void* signal);
void sig_dsp_Mul_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self);

/**
 * @brief The specification of sig_dsp_Div, which is a sig_dsp_BinaryOp.
 */
extern const struct sig_spec_Signal sig_dsp_Div_spec;

struct sig_dsp_BinaryOp* sig_dsp_Div_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Div_generate(void* signal);
void sig_dsp_Div_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_BinaryOp* self);


struct sig_dsp_Invert_Inputs {
    float_array_ptr source;
};

struct sig_dsp_Invert {
    struct sig_Signal signal;
    struct sig_dsp_Invert_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Invert.
 */
extern const struct sig_spec_Signal sig_dsp_Invert_spec;

struct sig_dsp_Invert* sig_dsp_Invert_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Invert_generate(void* signal);
void sig_dsp_Invert_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Invert* self);


/**
 * The inputs for an Accumulator Signal.
 */
struct sig_dsp_Accumulate_Inputs {
    /**
     * The source input.
     * Only the first value of each block will be read.
     */
    float_array_ptr source;

    /**
     * When a positive trigger is received from this input,
     * the accumulator will be reset to its starting value.
     */
    float_array_ptr reset;
};

struct sig_dsp_Accumulate_Parameters {
    float accumulatorStart;
    float wrap;
    float maxValue;
};

/**
 * A Signal that accumulates its "source" input.
 *
 * Note: while Signaletic doesn't have a formal
 * concept of a control rate, this Signal
 * currently only reads the first sample from each block
 * of its source input.
 */
struct sig_dsp_Accumulate {
    struct sig_Signal signal;
    struct sig_dsp_Accumulate_Inputs inputs;
    struct sig_dsp_Accumulate_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    float accumulator;
    float previousReset;

    /**
     * @brief Whether the accumulator has been set to its starting value.
     */
    bool hasStarted;
};

/**
 * @brief The specification of sig_dsp_Accumulate.
 */
extern const struct sig_spec_Signal sig_dsp_Accumulate_spec;

struct sig_dsp_Accumulate* sig_dsp_Accumulate_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Accumulate_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Accumulate_generate(void* signal);
void sig_dsp_Accumulate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Accumulate* self);


/**
 * Inputs for a GatedTimer.
 */
struct sig_dsp_GatedTimer_Inputs {
    /**
     * A gate signal that, when open, causes the timer to run.
     */
    float_array_ptr gate;

    /**
     * The duration, in seconds, that the timer should run for.
     */
    float_array_ptr duration;

    /**
     * A boolean signal specifying whether the time should run again
     * after it has finished. Values >0.0 denote true.
     */
    float_array_ptr loop;
};

/**
 * GatedTimer is a Signal that fires a trigger after
 * a specified duration has elapsed.
 *
 * The timer will only run while the gate is open,
 * and will reset whenever the gate closes.
 */
struct sig_dsp_GatedTimer {
    struct sig_Signal signal;
    struct sig_dsp_GatedTimer_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
    uint32_t timer;
    bool hasFired;
    float prevGate;
};

/**
 * @brief The specification of sig_dsp_GatedTimer.
 */
extern const struct sig_spec_Signal sig_dsp_GatedTimer_spec;

struct sig_dsp_GatedTimer* sig_dsp_GatedTimer_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_GatedTimer_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_GatedTimer_generate(void* signal);
void sig_dsp_GatedTimer_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_GatedTimer* self);


/**
 * The inputs for a TimedTriggerCounter Signal.
 */
struct sig_dsp_TimedTriggerCounter_Inputs {
    /**
     * The source input, from which incoming triggers will be counted.
     */
    float_array_ptr source;

    /**
     * The time (in seconds) before which the triggers
     * should have fired.
     */
    float_array_ptr duration;

    /**
     * The number of triggers to count within the specified duration
     * before firing an output trigger.
     * Decimal points will be truncated and ignored.
     */
    float_array_ptr count;
};

/**
 * A signal that counts incoming triggers.
 *
 * This signal will fire trigger if the expected number
 * of triggers are received within the specified duration.
 */
struct sig_dsp_TimedTriggerCounter {
    struct sig_Signal signal;
    struct sig_dsp_TimedTriggerCounter_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
    int32_t numTriggers;
    int32_t timer;
    bool isTimerActive;
    float previousSource;
};

/**
 * @brief The specification of sig_dsp_TimedTriggerCounter.
 */
extern const struct sig_spec_Signal sig_dsp_TimedTriggerCounter_spec;

struct sig_dsp_TimedTriggerCounter* sig_dsp_TimedTriggerCounter_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_TimedTriggerCounter_reset(void* signal,
    struct sig_SignalContext* context);
void sig_dsp_TimedTriggerCounter_generate(void* signal);
void sig_dsp_TimedTriggerCounter_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_TimedTriggerCounter* self);


/**
 * The inputs for a ToggleGate Signal.
 */
struct sig_dsp_ToggleGate_Inputs {

    /**
     * The incoming trigger signal used to
     * toggle the gate on and off.
     *
     * Any transition from a zero or negative value
     * to a positive value will be interpreted as a trigger.
     */
    float_array_ptr trigger;
};

/**
 * A ToggleGate Signal outputs a positive gate
 * when it receives a trigger to open the gate,
 * and will close it when another trigger is received.
 */
struct sig_dsp_ToggleGate {
    struct sig_Signal signal;
    struct sig_dsp_ToggleGate_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
    bool isGateOpen;
    float prevTrig;
};

/**
 * @brief The specification of sig_dsp_ToggleGate.
 */
extern const struct sig_spec_Signal sig_dsp_ToggleGate_spec;

struct sig_dsp_ToggleGate* sig_dsp_ToggleGate_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_ToggleGate_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_ToggleGate_generate(void* signal);
void sig_dsp_ToggleGate_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_ToggleGate* self);

// TODO: Rename mul and add to scale and offset.
struct sig_dsp_Oscillator_Inputs {
    float_array_ptr frequency;
    float_array_ptr phaseOffset;
    float_array_ptr mul;
    float_array_ptr add;
};

/**
 * @brief The outputs of an oscillator.
 */
struct sig_dsp_Oscillator_Outputs {
    /**
     * @brief The oscillator's waveform.
     */
    float_array_ptr main;

    /**
     * @brief The end of cycle output.
     */
    float_array_ptr eoc;
};

struct sig_dsp_Oscillator {
    struct sig_Signal signal;
    struct sig_dsp_Oscillator_Inputs inputs;
    struct sig_dsp_Oscillator_Outputs outputs;
    struct sig_osc_Oscillator state;
};

void sig_dsp_Oscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* self);


/**
 * @brief The specification of sig_dsp_SineOscillator, which is a
 * sig_dsp_Oscillator.
 */
extern const struct sig_spec_Signal sig_dsp_SineOscillator_spec;

void sig_dsp_SineOscillator_reset(void* signal,
    struct sig_SignalContext* context);
struct sig_dsp_Oscillator* sig_dsp_SineOscillator_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);
void sig_dsp_SineOscillator_generate(void* signal);
void sig_dsp_SineOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* self);

struct sig_dsp_FastLFSineOscillator_Inputs {
    float_array_ptr frequency;
    float_array_ptr mul;
    float_array_ptr add;
};

struct sig_dsp_FastLFSineOscillator {
    struct sig_Signal signal;
    struct sig_dsp_FastLFSineOscillator_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
    struct sig_osc_FastLFSine state;
};

/**
 * @brief The specification of sig_dsp_FastLFSineOscillator.
 */
extern const struct sig_spec_Signal sig_dsp_FastLFSineOscillator_spec;

void sig_dsp_FastLFSineOscillator_reset(void* signal,
    struct sig_SignalContext* context);
struct sig_dsp_FastLFSineOscillator* sig_dsp_FastLFSineOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_FastLFSineOscillator_generate(void* signal);
void sig_dsp_FastLFSineOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_FastLFSineOscillator* self);


/**
 * @brief The specification of sig_dsp_LFTriangle, which is a
 * sig_dsp_Oscillator.
 */
extern const struct sig_spec_Signal sig_dsp_LFTriangle_spec;

void sig_dsp_LFTriangle_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_Oscillator* sig_dsp_LFTriangle_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_LFTriangle_generate(void* signal);
void sig_dsp_LFTriangle_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* self);


/**
 * @brief An oscillator that reads a wavetable.
 *
 * Inputs:
 *  - frequency: the oscillator's frequency
 *  - phaseOffset: the phase offset in cycles
 *  - mul: the gain applied to the output
 *  - add: the offset added to the output
 */
struct sig_dsp_WavetableOscillator {
    struct sig_Signal signal;
    struct sig_dsp_Oscillator_Inputs inputs;
    struct sig_dsp_Oscillator_Outputs outputs;
    struct sig_osc_Wavetable state;

    /**
     * @brief The wavetable to read.
     *
     * If it is NULL, the Signal is silent.
     */
    struct sig_Buffer* wavetable;
};

/**
 * @brief The specification of sig_dsp_WavetableOscillator.
 */
extern const struct sig_spec_Signal sig_dsp_WavetableOscillator_spec;

void sig_dsp_WavetableOscillator_reset(void* signal,
    struct sig_SignalContext* context);
struct sig_dsp_WavetableOscillator* sig_dsp_WavetableOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_WavetableOscillator_generate(void* signal);
void sig_dsp_WavetableOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableOscillator* self);

struct sig_dsp_WavetableBankOscillator_Inputs {
    float_array_ptr frequency;
    float_array_ptr phaseOffset;
    float_array_ptr mul;
    float_array_ptr add;
    float_array_ptr tableIndex;
};

/**
 * @brief An oscillator that crossfades between wavetables in a bank.
 *
 * Inputs:
 *  - frequency: the oscillator's frequency
 *  - phaseOffset: the phase offset in cycles
 *  - mul: the gain applied to the output
 *  - add: the offset added to the output
 *  - tableIndex: the table to read, in cycles of the bank
 */
struct sig_dsp_WavetableBankOscillator {
    struct sig_Signal signal;
    struct sig_dsp_WavetableBankOscillator_Inputs inputs;
    struct sig_dsp_Oscillator_Outputs outputs;
    struct sig_osc_WavetableBank state;

    /**
     * @brief A bank of wavetables to read.
     */
    struct sig_WavetableBank* wavetables;
};

/**
 * @brief The specification of sig_dsp_WavetableBankOscillator.
 */
extern const struct sig_spec_Signal sig_dsp_WavetableBankOscillator_spec;

void sig_dsp_WavetableBankOscillator_reset(void* signal,
    struct sig_SignalContext* context);
struct sig_dsp_WavetableBankOscillator* sig_dsp_WavetableBankOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_WavetableBankOscillator_generate(void* signal);
void sig_dsp_WavetableBankOscillator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableBankOscillator* self);

/**
 * @brief An oscillator that crossfades between band-limited waveforms.
 *
 * Inputs:
 *  - frequency: the oscillator's frequency
 *  - phaseOffset: the phase offset, in cycles
 *  - mul: the gain applied to the output
 *  - add: the offset added to the output
 *  - tableIndex: the waveform to read, in cycles of the bank. Each waveform
 *    occupies an equal share of one cycle, and values wrap around.
 */
struct sig_dsp_AdditiveWavetableBankOscillator {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The oscillator's inputs.
     */
    struct sig_dsp_WavetableBankOscillator_Inputs inputs;

    /**
     * @brief The oscillator's main and end of cycle outputs.
     */
    struct sig_dsp_Oscillator_Outputs outputs;

    /**
     * @brief The oscillator's state.
     */
    struct sig_osc_AdditiveWavetableBank state;

    /**
     * @brief The additive wavetable bank to read from.
     */
    struct sig_AdditiveWavetableBank* wavetables;
};

/**
 * @brief The specification of sig_dsp_AdditiveWavetableBankOscillator.
 */
extern const struct sig_spec_Signal
    sig_dsp_AdditiveWavetableBankOscillator_spec;

void sig_dsp_AdditiveWavetableBankOscillator_reset(void* signal,
    struct sig_SignalContext* context);
struct sig_dsp_AdditiveWavetableBankOscillator*
    sig_dsp_AdditiveWavetableBankOscillator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_AdditiveWavetableBankOscillator_generate(void* signal);
void sig_dsp_AdditiveWavetableBankOscillator_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_AdditiveWavetableBankOscillator* self);

/**
 * @brief The inputs of a phasor.
 */
struct sig_dsp_Phasor_Inputs {
    /**
     * @brief The phasor's frequency.
     *
     * Defaults to 1 Hz.
     */
    float_array_ptr frequency;
};

/**
 * @brief A phasor, which cycles a ramp from 0.0 to 1.0.
 *
 * Inputs:
 *  - frequency: the number of ramps per second
 */
struct sig_dsp_Phasor {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The phasor's inputs.
     */
    struct sig_dsp_Phasor_Inputs inputs;

    /**
     * @brief The phasor's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The phasor's state.
     */
    struct sig_osc_Oscillator state;
};

/**
 * @brief The specification of sig_dsp_Phasor.
 */
extern const struct sig_spec_Signal sig_dsp_Phasor_spec;

/**
 * @brief Resets the state of a phasor Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_Phasor_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Allocates and initialises a phasor Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_Phasor* sig_dsp_Phasor_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the phasor Signal
 */
void sig_dsp_Phasor_generate(void* signal);

/**
 * @brief Frees a phasor Signal that was created with sig_dsp_Phasor_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_Phasor_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Phasor* self);

/**
 * @brief The inputs of a ratio phasor.
 */
struct sig_dsp_RatioPhasor_Inputs {
    /**
     * @brief The normalized reference phase.
     */
    float_array_ptr reference;

    /**
     * @brief The ratio's numerator.
     */
    float_array_ptr numerator;

    /**
     * @brief The ratio's denominator. 0.0 or less is treated as 1.0.
     */
    float_array_ptr denominator;

    /**
     * @brief The number of octaves by which to transpose the ratio.
     *
     * Use whole numbers to stay in sync with the reference.
     */
    float_array_ptr octaves;
};

/**
 * @brief The parameters of a ratio phasor.
 */
struct sig_dsp_RatioPhasor_Parameters {
    /**
     * @brief The 60 dB glide time, in seconds.
     *
     * Sets how quickly the phasor syncs back up with the reference phasor
     * after the ratio changes. Defaults to 0.0 for no glide, which will cause
     * the phase to jump.
     */
    float glide;

    /**
     * @brief The highest frequency for the phasor.
     *
     * A phasor never runs faster than half the sample rate,
     * even when is set higher. Defaults to FLT_MAX.
     */
    float maxFrequency;
};

/**
 * @brief A phasor that runs at a ratio of the speed of another phasor.
 *
 * See sig_osc_RatioPhasor.
 *
 * Inputs:
 *  - reference: the normalized reference phase
 *  - numerator: the ratio's numerator
 *  - denominator: the ratio's denominator. 0.0 or less is treated as 1.0.
 *  - octaves: the number of octaves by which to transpose the ratio
 */
struct sig_dsp_RatioPhasor {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The phasor's inputs.
     */
    struct sig_dsp_RatioPhasor_Inputs inputs;

    /**
     * @brief The phasor's parameters.
     */
    struct sig_dsp_RatioPhasor_Parameters parameters;

    /**
     * @brief The phasor's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The phasor's state.
     */
    struct sig_osc_RatioPhasor state;

    /**
     * @brief The glide from the previous block.
     */
    float previousGlide;

    /**
     * @brief The maximum frequency from the previous block.
     */
    float previousMaxFrequency;
};

/**
 * @brief The specification of sig_dsp_RatioPhasor.
 */
extern const struct sig_spec_Signal sig_dsp_RatioPhasor_spec;

/**
 * @brief Resets the state of a ratio phasor Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_RatioPhasor_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Allocates and initialises a ratio phasor Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_RatioPhasor* sig_dsp_RatioPhasor_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the ratio phasor Signal
 */
void sig_dsp_RatioPhasor_generate(void* signal);

/**
 * @brief Frees a ratio phasor Signal that was created with
 * sig_dsp_RatioPhasor_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_RatioPhasor_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_RatioPhasor* self);

/**
 * @brief The inputs of a wavetable reader.
 */
struct sig_dsp_WavetableReader_Inputs {
    /**
     * @brief The normalized phase.
     */
    float_array_ptr phase;

    /**
     * @brief The phase offset, in cycles.
     */
    float_array_ptr phaseOffset;

    /**
     * @brief The gain applied to the output.
     */
    float_array_ptr mul;

    /**
     * @brief The offset added to the output.
     */
    float_array_ptr add;
};

/**
 * @brief Reads a wavetable using the phase from another Signal.
 *
 * Typically used with sig_dsp_Phasor to generate the phase. Use
 * sig_dsp_WavetableOscillator for an oscillator that generates
 * its own phase.
 *
 * Inputs:
 *  - phase: the normalized phase
 *  - phaseOffset: the phase offset, in cycles
 *  - mul: the gain applied to the output
 *  - add: the offset added to the output
 */
struct sig_dsp_WavetableReader {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The reader's inputs.
     */
    struct sig_dsp_WavetableReader_Inputs inputs;

    /**
     * @brief The reader's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The wavetable to read.
     *
     */
    struct sig_Buffer* wavetable;
};

/**
 * @brief The specification of sig_dsp_WavetableReader.
 */
extern const struct sig_spec_Signal sig_dsp_WavetableReader_spec;

/**
 * @brief Allocates and initialises a wavetable reader Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_WavetableReader* sig_dsp_WavetableReader_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the wavetable reader Signal
 */
void sig_dsp_WavetableReader_generate(void* signal);

/**
 * @brief Frees a wavetable reader Signal that was created with
 * sig_dsp_WavetableReader_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_WavetableReader_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableReader* self);

/**
 * @brief The inputs of a wavetable bank reader.
 */
struct sig_dsp_WavetableBankReader_Inputs {
    /**
     * @brief The normalized phase.
     */
    float_array_ptr phase;

    /**
     * @brief The phase offset, in cycles.
     */
    float_array_ptr phaseOffset;

    /**
     * @brief The table to read, in cycles of the bank.
     */
    float_array_ptr tableIndex;

    /**
     * @brief The gain applied to the output.
     */
    float_array_ptr mul;

    /**
     * @brief The offset added to the output.
     */
    float_array_ptr add;
};

/**
 * @brief A sig_dsp_WavetableReader that crossfades between the tables in a
 * bank.
 *
 * The same inputs as sig_dsp_WavetableReader, along with:
 *  - tableIndex: the table to read, in cycles of the bank
 */
struct sig_dsp_WavetableBankReader {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The reader's inputs.
     */
    struct sig_dsp_WavetableBankReader_Inputs inputs;

    /**
     * @brief The reader's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The bank of wavetables to read.
     *
     * If it is NULL, the Signal is silent.
     */
    struct sig_WavetableBank* wavetables;
};

/**
 * @brief The specification of sig_dsp_WavetableBankReader.
 */
extern const struct sig_spec_Signal sig_dsp_WavetableBankReader_spec;

/**
 * @brief Allocates and initialises a wavetable bank reader Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_WavetableBankReader* sig_dsp_WavetableBankReader_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the wavetable bank reader Signal
 */
void sig_dsp_WavetableBankReader_generate(void* signal);

/**
 * @brief Frees a wavetable bank reader Signal that was created with
 * sig_dsp_WavetableBankReader_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_WavetableBankReader_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_WavetableBankReader* self);

/**
 * @brief The parameters of an additive wavetable bank reader.
 */
struct sig_dsp_AdditiveWavetableBankReader_Parameters {
    /**
     * @brief The 60 dB release time of the phase's peak frequency, in
     * seconds.
     *
     * When the phase is modulated, this should be much longer than one cycle
     * of the modulator. Defaults to 0.0, which follows the phase's current
     * frequency.
     */
    float peakRelease;
};

/**
 * @brief A sig_dsp_WavetableBankReader that reads band-limited waveforms from
 * an additive bank.
 *
 * The output is band-limited for the frequency of the phase. Set the
 * peakRelease parameter to reduce aliasing when modulating the phase.
 *
 * Has the same inputs as sig_dsp_WavetableBankReader.
 */
struct sig_dsp_AdditiveWavetableBankReader {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The reader's inputs.
     */
    struct sig_dsp_WavetableBankReader_Inputs inputs;

    /**
     * @brief The reader's parameters.
     */
    struct sig_dsp_AdditiveWavetableBankReader_Parameters parameters;

    /**
     * @brief The reader's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The state used to choose the level to read.
     *
     * Its phase accumulator is not used.
     */
    struct sig_osc_AdditiveWavetableBank state;

    /**
     * @brief The peak frequency of the phase.
     */
    struct sig_osc_PeakFrequency peakFrequency;

    /**
     * @brief The peak release time from the previous block.
     */
    float previousPeakRelease;

    /**
     * @brief The frequency used to choose the current level.
     *
     * Only updated when the peak frequency changes by more than 1%.
     */
    float levelFrequency;

    /**
     * @brief The additive wavetable bank to read.
     *
     * If it is NULL, the Signal is silent.
     */
    struct sig_AdditiveWavetableBank* wavetables;
};

/**
 * @brief The specification of sig_dsp_AdditiveWavetableBankReader.
 */
extern const struct sig_spec_Signal sig_dsp_AdditiveWavetableBankReader_spec;

/**
 * @brief Resets the state of an additive wavetable bank reader Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_AdditiveWavetableBankReader_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Allocates and initialises an additive wavetable bank reader Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_AdditiveWavetableBankReader*
    sig_dsp_AdditiveWavetableBankReader_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the additive wavetable bank reader Signal
 */
void sig_dsp_AdditiveWavetableBankReader_generate(void* signal);

/**
 * @brief Frees an additive wavetable bank reader Signal that was created with
 * sig_dsp_AdditiveWavetableBankReader_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_AdditiveWavetableBankReader_destroy(
    struct sig_Allocator* allocator,
    struct sig_dsp_AdditiveWavetableBankReader* self);


struct sig_dsp_Smooth_Inputs {
    float_array_ptr source;
};

struct sig_dsp_Smooth_Parameters {
    float time;
};

struct sig_dsp_Smooth {
    struct sig_Signal signal;
    struct sig_dsp_Smooth_Inputs inputs;
    struct sig_dsp_Smooth_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    float a1;
    float previousTime;
    float previousSample;
};

/**
 * @brief The specification of sig_dsp_Smooth.
 */
extern const struct sig_spec_Signal sig_dsp_Smooth_spec;

void sig_dsp_Smooth_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_Smooth* sig_dsp_Smooth_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Smooth_generate(void* signal);
void sig_dsp_Smooth_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Smooth* self);



struct sig_dsp_DCBlock_Inputs {
    float_array_ptr source;
};

struct sig_dsp_DCBlock_Parameters {
    float frequency;
};

struct sig_dsp_DCBlock {
    struct sig_Signal signal;
    struct sig_dsp_DCBlock_Inputs inputs;
    struct sig_dsp_DCBlock_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    struct sig_filter_DCBlock state;

    float previousFrequency;
};

/**
 * @brief The specification of sig_dsp_DCBlock.
 */
extern const struct sig_spec_Signal sig_dsp_DCBlock_spec;

void sig_dsp_DCBlock_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_DCBlock* sig_dsp_DCBlock_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_DCBlock_generate(void* signal);
void sig_dsp_DCBlock_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DCBlock* self);



struct sig_dsp_EMA_Inputs {
    float_array_ptr source;
};

struct sig_dsp_EMA_Parameters {
    float alpha;
};

struct sig_dsp_EMA {
    struct sig_Signal signal;
    struct sig_dsp_EMA_Inputs inputs;
    struct sig_dsp_EMA_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    float previousSample;
};

/**
 * @brief The specification of sig_dsp_EMA.
 */
extern const struct sig_spec_Signal sig_dsp_EMA_spec;

void sig_dsp_EMA_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_EMA* sig_dsp_EMA_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_EMA_generate(void* signal);
void sig_dsp_EMA_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_EMA* self);


/**
 * @brief The inputs of a one pole filter.
 */
struct sig_dsp_OnePole_Inputs {
    /**
     * @brief The signal to filter.
     */
    float_array_ptr source;

    /**
     * @brief The cutoff frequency.
     *
     * Defaults to sig_DEFAULT_FILTER_FREQUENCY.
     */
    float_array_ptr frequency;
};

/**
 * @brief A one pole filter.
 *
 * Inputs:
 *  - source: the signal to filter
 *  - frequency: the cutoff frequency
 */
struct sig_dsp_OnePole {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The filter's inputs.
     */
    struct sig_dsp_OnePole_Inputs inputs;

    /**
     * @brief The filter's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The feedback coefficient.
     */
    float a1;

    /**
     * @brief The frequency from the previous sample.
     */
    float previousFrequency;

    /**
     * @brief The previous low pass sample.
     */
    float previousLow;
};

/**
 * @brief The specification of sig_dsp_OnePoleLowPass, which is a
 * sig_dsp_OnePole.
 */
extern const struct sig_spec_Signal sig_dsp_OnePoleLowPass_spec;

struct sig_dsp_OnePole* sig_dsp_OnePoleLowPass_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_OnePoleLowPass_reset(void* signal,
    struct sig_SignalContext* context);
void sig_dsp_OnePoleLowPass_generate(void* signal);
void sig_dsp_OnePoleLowPass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_OnePole* self);

/**
 * @brief The specification of sig_dsp_OnePoleHighPass, which is a
 * sig_dsp_OnePole.
 */
extern const struct sig_spec_Signal sig_dsp_OnePoleHighPass_spec;

struct sig_dsp_OnePole* sig_dsp_OnePoleHighPass_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_OnePoleHighPass_reset(void* signal,
    struct sig_SignalContext* context);
void sig_dsp_OnePoleHighPass_generate(void* signal);
void sig_dsp_OnePoleHighPass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_OnePole* self);


struct sig_dsp_Tanh_Inputs {
    float_array_ptr source;
};

struct sig_dsp_Tanh {
    struct sig_Signal signal;
    struct sig_dsp_Tanh_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Tanh.
 */
extern const struct sig_spec_Signal sig_dsp_Tanh_spec;

struct sig_dsp_Tanh* sig_dsp_Tanh_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Tanh_generate(void* signal);
void sig_dsp_Tanh_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Tanh* self);


struct sig_dsp_SoftClip_Parameters {
    /**
     * @brief The input magnitude above which compression begins.
     *
     * In the range 0.0 to 0.99. A value of 0.0 compresses from the start.
     */
    float threshold;
};

struct sig_dsp_SoftClip_Inputs {
    float_array_ptr source;
};

/**
 * @brief Limits a signal to the range -1.0 to 1.0 with a soft knee.
 *
 * Inputs:
 *  - source: the signal to limit
 */
struct sig_dsp_SoftClip {
    struct sig_Signal signal;
    struct sig_dsp_SoftClip_Inputs inputs;
    struct sig_dsp_SoftClip_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The oversampler, or NULL if the Signal is not oversampled.
     */
    struct sig_filter_Oversampler* oversampler;
};

/**
 * @brief The specification of sig_dsp_SoftClip.
 */
extern const struct sig_spec_Signal sig_dsp_SoftClip_spec;

struct sig_dsp_SoftClip* sig_dsp_SoftClip_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Allocates and initialises an oversampled SoftClip Signal.
 *
 * Oversampling reduces aliasing, but adds latency.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param design the oversampling filters to use
 * @param factor the oversampling factor (2, 4, 8, or 16)
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the design is NULL
 * or the factor is not supported. SIG_ERROR_OUT_OF_MEMORY if an allocation
 * fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_SoftClip* sig_dsp_SoftClip_newOversampled(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    struct sig_Status* status);
void sig_dsp_SoftClip_generate(void* signal);
void sig_dsp_SoftClip_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SoftClip* self);


/**
 * @brief Upsamples a signal for use in an oversampled region.
 *
 * Reads its input at the base context's block size, and writes its
 * output at the oversampled context's block size.
 *
 * Inputs:
 *  - source: the base rate signal to upsample
 */
struct sig_dsp_Upsample {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The input block at the base rate.
     */
    struct sig_Signal_SingleSourceInput inputs;

    /**
     * @brief The output block at the oversampled rate.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The upsampler.
     *
     * The output is silent if it is NULL.
     */
    struct sig_filter_Upsampler* upsampler;
};

/**
 * @brief The specification of sig_dsp_Upsample.
 */
extern const struct sig_spec_Signal sig_dsp_Upsample_spec;

/**
 * @brief Allocates and initialises an Upsample Signal.
 *
 * The oversampling factor is the ratio between the contexts' block sizes.
 *
 * @param allocator the allocator to use
 * @param context the base rate signal context
 * @param oversampledContext the signal context of the oversampled region
 * @param design the oversampling filters to use
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the design is NULL,
 * or if the contexts' block sizes and sample rates do not both differ by the
 * same factor of 2, 4, 8, or 16. SIG_ERROR_OUT_OF_MEMORY if an allocation
 * fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_Upsample* sig_dsp_Upsample_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_SignalContext* oversampledContext,
    const struct sig_filter_OversamplingDesign* design,
    struct sig_Status* status);

/**
 * @brief Upsamples a block.
 *
 * @param signal the Upsample Signal
 */
void sig_dsp_Upsample_generate(void* signal);

/**
 * @brief Frees an Upsample Signal, its output block, and its upsampler.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_Upsample_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Upsample* self);


/**
 * @brief Downsamples a signal from an oversampled region.
 *
 * Reads its input at the oversampled context's block size, and writes its
 * output at the base context's block size.
 *
 * Inputs:
 *  - source: the oversampled signal to downsample
 */
struct sig_dsp_Downsample {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The input block at the oversampled rate.
     *
     * The default is one block of silence at the base rate. Connect an
     * oversampled block before assigning a downsampler.
     */
    struct sig_Signal_SingleSourceInput inputs;

    /**
     * @brief The output block at the base rate.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The downsampler.
     *
     * The output is silent if it is NULL.
     */
    struct sig_filter_Downsampler* downsampler;
};

/**
 * @brief The specification of sig_dsp_Downsample.
 */
extern const struct sig_spec_Signal sig_dsp_Downsample_spec;

/**
 * @brief Allocates and initialises a Downsample Signal.
 *
 * The oversampling factor is the ratio between the contexts' block sizes.
 *
 * @param allocator the allocator to use
 * @param context the base rate signal context
 * @param oversampledContext the signal context of the oversampled region
 * @param design the oversampling filters to use
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the design is NULL,
 * or if the contexts' block sizes and sample rates do not both differ by the
 * same factor of 2, 4, 8, or 16. SIG_ERROR_OUT_OF_MEMORY if an allocation
 * fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_Downsample* sig_dsp_Downsample_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_SignalContext* oversampledContext,
    const struct sig_filter_OversamplingDesign* design,
    struct sig_Status* status);

/**
 * @brief Downsamples a block.
 *
 * @param signal the Downsample Signal
 */
void sig_dsp_Downsample_generate(void* signal);

/**
 * @brief Frees a Downsample Signal, its output block, and its downsampler.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_Downsample_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Downsample* self);


struct sig_dsp_Dust_Parameters {
    float bipolar;
};

struct sig_dsp_Dust_Inputs {
    float_array_ptr density;
};

/**
 * Generates random impulses.
 *
 * If the bipolar parameter is set to 0 (the default),
 * the output will be in the range of 0 to 1.
 * If bipolar >0, impulses between -1 and 1 will be generated.
 *
 * Inputs:
 * - density: the average number of impulses per second. Defaults to 1.
 *
 * Parameters:
 * - bipolar: the output will be unipolar if <=0, bipolar if >0
 */
struct sig_dsp_Dust {
    struct sig_Signal signal;
    struct sig_dsp_Dust_Inputs inputs;
    struct sig_dsp_Dust_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    // TODO: Should this be part of AudioSettings?
    float sampleDuration;

    float previousDensity;
    float threshold;
    float scale;
};

/**
 * @brief The specification of sig_dsp_Dust.
 */
extern const struct sig_spec_Signal sig_dsp_Dust_spec;

void sig_dsp_Dust_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_Dust* sig_dsp_Dust_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Dust_generate(void* signal);
void sig_dsp_Dust_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Dust* self);



struct sig_dsp_TimedGate_Parameters {
    float resetOnTrigger;
    float bipolar;
};

struct sig_dsp_TimedGate_Inputs {
    float_array_ptr trigger;
    float_array_ptr duration;
};

/**
 * A triggerable timed gate.
 *
 * When triggered, this signal will output a gate that matches the
 * amplitude and polarity of the trigger, for the specified duration.
 *
 * Inputs:
 *  - duration: the duration (in seconds) to remain open
 *  - trigger: a rising edge that will cause the gate to open
 *
 * Parameters:
 * - resetOnTrigger: when >0, the gate will close and then reopen
 *                   if a trigger is received while the gate is open
 * - bipolar: when >0, the gate will open when the trigger is
 *            either positive or negative. Otherwise only positive
 *            zero-crossings will cause the gate to open.
 *
 * Output: the gate's amplitude will reflect the value and
 *         polarity of the trigger
 */
struct sig_dsp_TimedGate {
    struct sig_Signal signal;
    struct sig_dsp_TimedGate_Inputs inputs;
    struct sig_dsp_TimedGate_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    float previousTrigger;
    float gateValue;
    float previousDuration;
    long durationSamps;
    long samplesRemaining;
};

/**
 * @brief The specification of sig_dsp_TimedGate.
 */
extern const struct sig_spec_Signal sig_dsp_TimedGate_spec;

void sig_dsp_TimedGate_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_TimedGate* sig_dsp_TimedGate_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_TimedGate_generate(void* signal);
void sig_dsp_TimedGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TimedGate* self);


struct sig_dsp_DustGate_Inputs {
    float_array_ptr density;
    float_array_ptr durationPercentage;
};

struct sig_dsp_DustGate_Parameters {
    float bipolar;
};

struct sig_dsp_DustGate {
    struct sig_Signal signal;
    struct sig_dsp_DustGate_Inputs inputs;
    struct sig_dsp_DustGate_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The density from the previous sample.
     */
    float previousDensity;

    /**
     * @brief The probability of a pulse in each sample.
     */
    float threshold;

    /**
     * @brief The pulse from the previous sample, or 0 if there was none.
     */
    float previousPulse;

    /**
     * @brief The value to output while the gate is open.
     */
    float gateValue;

    /**
     * @brief The number of samples until the gate closes.
     */
    int32_t samplesRemaining;
};

/**
 * @brief The specification of sig_dsp_DustGate.
 */
extern const struct sig_spec_Signal sig_dsp_DustGate_spec;

struct sig_dsp_DustGate* sig_dsp_DustGate_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);
void sig_dsp_DustGate_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_DustGate_generate(void* signal);
void sig_dsp_DustGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DustGate* self);


struct sig_dsp_Clock_Parameters {
    /**
     * @brief The minimum value that a trigger must reach to be
     * recognized as a clock pulse.
     *
     */
    float threshold;
};

/**
 * @brief Inputs for a ClockSource.
 */
struct sig_dsp_ClockSource_Inputs {
    float_array_ptr pulse;
    float_array_ptr tap;
};

/**
 * Provides a unified clock from two inputs:
 * 1. A consistent pulsed clock signal
 * 2. A tapped tempo
 *
 * When two taps are received at the tap tempo input,
 * this signal will output a latched clock at the detected tempo.
 * The first pulse starts with the second tap.
 * However, whenever a clock pulse is received,
 * it will always take precedence over the tapped tempo.
 *
 * Inputs:
 *  - pulses a clock signal
 *  - taps a manually tapped signal
 */
struct sig_dsp_ClockSource {
    struct sig_Signal signal;
    struct sig_dsp_ClockSource_Inputs inputs;
    struct sig_dsp_Clock_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    float previousTapValue;
    uint8_t tapCount;
    uint32_t tempoDurationSamples;
    uint32_t numHighSamples;
    uint32_t samplesSinceLastTap;
    bool isLatching;
    uint32_t latchedTapSamplesRemaining;
};

/**
 * @brief The specification of sig_dsp_ClockSource.
 */
extern const struct sig_spec_Signal sig_dsp_ClockSource_spec;

void sig_dsp_ClockSource_reset(void* signal, struct sig_SignalContext* context);
struct sig_dsp_ClockSource* sig_dsp_ClockSource_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_ClockSource_generate(void* signal);
void sig_dsp_ClockSource_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ClockSource* self);



/**
 * @brief Inputs for a ClockDetector.
 */
struct sig_dsp_ClockDetector_Inputs {
    /**
     * @brief The incoming clock signal.
     */
    float_array_ptr source;
};

struct sig_dsp_ClockDetector_Outputs {
    /**
     * @brief The detected clock frequency in pulses per second (i.e. Hz).
     */
    float_array_ptr main;

    /**
     * @brief The detected clock frequency in beats per minute.
     */
    float_array_ptr bpm;
};


/**
 * Detects the number of pulses per second of an incoming clock signal
 * (i.e. any signal that outputs a rising edge to denote clock pulses)
 * and outputs the clock's tempo in pulses per second.
 *
 * Inputs:
 *  - source the incoming clock signal
 */
struct sig_dsp_ClockDetector {
    struct sig_Signal signal;
    struct sig_dsp_ClockDetector_Inputs inputs;
    struct sig_dsp_Clock_Parameters parameters;
    struct sig_dsp_ClockDetector_Outputs outputs;

    float previousTrigger;
    bool isRisingEdge;
    uint8_t numPulsesDetected;
    uint32_t samplesSinceLastPulse;
    float clockFreq;
    uint32_t pulseDurSamples;
};

/**
 * @brief The specification of sig_dsp_ClockDetector.
 */
extern const struct sig_spec_Signal sig_dsp_ClockDetector_spec;

void sig_dsp_ClockDetector_reset(void* signal,
    struct sig_SignalContext* context);
struct sig_dsp_ClockDetector* sig_dsp_ClockDetector_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_ClockDetector_generate(void* signal);
void sig_dsp_ClockDetector_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ClockDetector* self);

/**
 * @brief The inputs of a clock phasor.
 */
struct sig_dsp_ClockPhasor_Inputs {
    /**
     * @brief The clock signal.
     */
    float_array_ptr pulse;
};

/**
 * @brief A phasor that follows clock pulses, completing one cycle per pulse.
 *
 * To multiply or divide the clock, connect the output to the reference
 * input of a sig_dsp_RatioPhasor. See sig_osc_ClockPhasor for how the
 * phasor responds when the clock changes speed or stops.
 *
 * Inputs:
 *  - pulse: the clock signal
 */
struct sig_dsp_ClockPhasor {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The phasor's inputs.
     */
    struct sig_dsp_ClockPhasor_Inputs inputs;

    /**
     * @brief The phasor's parameters.
     */
    struct sig_dsp_Clock_Parameters parameters;

    /**
     * @brief The phasor's output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The phasor's state.
     */
    struct sig_osc_ClockPhasor state;
};

/**
 * @brief The specification of sig_dsp_ClockPhasor.
 */
extern const struct sig_spec_Signal sig_dsp_ClockPhasor_spec;

/**
 * @brief Resets the state of a clock phasor Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_ClockPhasor_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Allocates and initialises a clock phasor Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_ClockPhasor* sig_dsp_ClockPhasor_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the clock phasor Signal
 */
void sig_dsp_ClockPhasor_generate(void* signal);

/**
 * @brief Frees a clock phasor Signal that was created with
 * sig_dsp_ClockPhasor_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_ClockPhasor_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ClockPhasor* self);



struct sig_dsp_LinearToFreq_Inputs {
    float_array_ptr source;
};

struct sig_dsp_LinearToFreq_Parameters {
    float middleFreq;
};

struct sig_dsp_LinearToFreq {
    struct sig_Signal signal;
    struct sig_dsp_LinearToFreq_Inputs inputs;
    struct sig_dsp_LinearToFreq_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_LinearToFreq.
 */
extern const struct sig_spec_Signal sig_dsp_LinearToFreq_spec;

struct sig_dsp_LinearToFreq* sig_dsp_LinearToFreq_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_LinearToFreq_generate(void* signal);
void sig_dsp_LinearToFreq_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_LinearToFreq* self);


struct sig_dsp_Branch_Inputs {
    float_array_ptr off;
    float_array_ptr on;
    float_array_ptr condition;
};

struct sig_dsp_Branch {
    struct sig_Signal signal;
    struct sig_dsp_Branch_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Branch.
 */
extern const struct sig_spec_Signal sig_dsp_Branch_spec;

struct sig_dsp_Branch* sig_dsp_Branch_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Branch_generate(void* signal);
void sig_dsp_Branch_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Branch* self);


struct sig_dsp_List_Inputs {
    float_array_ptr index;
};

struct sig_dsp_List_Outputs {
    /**
     * @brief The item at the current index.
     */
    float_array_ptr main;

    /**
     * @brief The current index.
     *
     * -1.0 if the list is empty.
     */
    float_array_ptr index;

    /**
     * @brief The number of items in the list.
     */
    float_array_ptr length;
};


struct sig_dsp_List_Parameters {
    /**
     * @brief Whether an out of range index should wrap around.
     *
     * The index is clamped if this is 0.0. Defaults to 1.0.
     */
    float wrap;

    /**
     * @brief Whether the index input should be normalized.
     *
     * Defaults to 1.0.
     */
    float normalizeIndex;

    /**
     * @brief Whether to interpolate between items.
     *
     * Defaults to 0.0.
     */
    float interpolate;
};

/**
 * @brief Reads items from a list.
 *
 * Inputs:
 *  - index: the item to read
 */
struct sig_dsp_List {
    struct sig_Signal signal;
    struct sig_dsp_List_Inputs inputs;
    struct sig_dsp_List_Parameters parameters;
    struct sig_dsp_List_Outputs outputs;

    /**
     * @brief The list to read.
     *
     * The main output is silent if it is NULL or empty.
     */
    struct sig_Buffer* list;
};

/**
 * @brief The specification of sig_dsp_List.
 */
extern const struct sig_spec_Signal sig_dsp_List_spec;

struct sig_dsp_List* sig_dsp_List_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
float sig_dsp_List_constrain(bool shouldWrap, float index,
    float lastIndex, float listLength);
void sig_dsp_List_generate(void* signal);
void sig_dsp_List_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_List* self);


struct sig_dsp_Sequencer_Inputs {
    float_array_ptr mul;
    float_array_ptr add;
};

struct sig_dsp_Sequencer_Outputs {
    /**
     * @brief The sequencer's output.
     */
    float_array_ptr main;

    /**
     * @brief The current stage index.
     */
    float_array_ptr index;
};

struct sig_dsp_Sequencer_Parameters {
    /**
     * @brief Whether the sequence starts again after it ends.
     *
     * Defaults to 1.0.
     */
    float loop;

    /**
     * @brief Whether the value is 0.0 for the first sample of each stage.
     *
     * Defaults to 0.0.
     */
    float resetOnNext;

    /**
     * @brief Whether the last value continues after the sequence ends.
     *
     * If this is 0.0, the value is 0.0 instead. Defaults to 0.0.
     */
    float holdLastValue;
};

/**
 * @brief Outputs a sequence of values for durations.
 *
 * Inputs:
 *  - mul: the gain applied to the output
 *  - add: the offset added to the output
 */
struct sig_dsp_Sequencer {
    struct sig_Signal signal;
    struct sig_dsp_Sequencer_Inputs inputs;
    struct sig_dsp_Sequencer_Parameters parameters;
    struct sig_dsp_Sequencer_Outputs outputs;

    /**
     * @brief The duration of each stage in seconds.
     *
     * A stage is at least one sample long. There must be as many durations as
     * values.
     */
    struct sig_Buffer* durations;

    /**
     * @brief The value of each stage.
     */
    struct sig_Buffer* values;
    size_t samplesRemaining;
    int32_t stepIndex;
    float lastValue;
};

/**
 * @brief The specification of sig_dsp_Sequencer.
 */
extern const struct sig_spec_Signal sig_dsp_Sequencer_spec;

struct sig_dsp_Sequencer* sig_dsp_Sequencer_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Sequencer_reset(void* signal, struct sig_SignalContext* context);
float sig_dsp_Sequencer_startStage(struct sig_dsp_Sequencer* self);
void sig_dsp_Sequencer_generate(void* signal);
void sig_dsp_Sequencer_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Sequencer* self);



struct sig_dsp_LinearMap_Inputs {
    float_array_ptr source;
};

struct sig_dsp_LinearMap_Parameters {
    float fromMin;
    float fromMax;
    float toMin;
    float toMax;
};

/**
 * @brief Linearly maps a signal from one range to another, clamping values
 * that are outside the source range.
 */
struct sig_dsp_LinearMap {
    struct sig_Signal signal;
    struct sig_dsp_LinearMap_Inputs inputs;
    struct sig_dsp_LinearMap_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_LinearMap.
 */
extern const struct sig_spec_Signal sig_dsp_LinearMap_spec;

struct sig_dsp_LinearMap* sig_dsp_LinearMap_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_LinearMap_generate(void* signal);
void sig_dsp_LinearMap_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_LinearMap* self);


struct sig_dsp_TwoOpFM_Inputs {
    float_array_ptr frequency;
    float_array_ptr index;
    float_array_ptr ratio;
    float_array_ptr phaseOffset;
    float_array_ptr modulatorPhaseOffset;
    float_array_ptr feedbackGain;
};

struct sig_dsp_TwoOpFM_Outputs {
    float_array_ptr main;
    float_array_ptr carrierEOC;
    float_array_ptr modulator;
    float_array_ptr modulatorEOC;
};

struct sig_dsp_TwoOpFM {
    struct sig_Signal signal;
    struct sig_dsp_TwoOpFM_Inputs inputs;
    struct sig_dsp_TwoOpFM_Outputs outputs;
    struct sig_osc_Wavetable carrierState;
    struct sig_osc_Wavetable modulatorState;

    /**
     * @brief The carrier's last two samples, from newest to oldest.
     */
    float previousSamples[2];

    /**
     * @brief The sine wave that both oscillators read.
     *
     * The outputs are silent if it is NULL.
     */
    struct sig_Buffer* sineTable;
};

/**
 * @brief The specification of sig_dsp_TwoOpFM.
 */
extern const struct sig_spec_Signal sig_dsp_TwoOpFM_spec;

/**
 * @brief Creates a new TwoOpFM Signal and its sine table.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_TwoOpFM* sig_dsp_TwoOpFM_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);
void sig_dsp_TwoOpFM_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_TwoOpFM_generate(void* signal);

/**
 * @brief Frees a TwoOpFM Signal and its sine table.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_TwoOpFM_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TwoOpFM* self);


struct sig_dsp_FourPoleFilter_Inputs {
    float_array_ptr source;
    float_array_ptr frequency;
    float_array_ptr resonance;
    float_array_ptr inputGain;
    float_array_ptr pole1Gain;
    float_array_ptr pole2Gain;
    float_array_ptr pole3Gain;
    float_array_ptr pole4Gain;
};


struct sig_dsp_FourPoleFilter_Outputs {
    /**
     * @brief A mix of all filter stages based on the stage mix inputs.
     */
    float_array_ptr main;

    /**
     * @brief The full two pole 12 dB output of the filter.
     */
    float_array_ptr twoPole;

    /**
     * @brief The full four pole 24 dB output from the filter.
     */
    float_array_ptr fourPole;
};


struct sig_dsp_Ladder_Parameters {
    /**
     * @brief The passband gain of the filter (best between 0.0-0.5),
     * higher values will amplify the lower frequencies when resonance is high.
     */
    float passbandGain;
};

/**
 * @brief Valimaki and Huovilainen's Moog-style Ladder Filter
 * Ported from Infrasonic Audio LLC's adaptation of
 * Richard Van Hoesel's implementation from the Teensy Audio Library.
 * https://gist.github.com/ndonald2/534831b639b8c78d40279b5007e06e5b
 *
 * Inputs:
 *  - source: the input to filter
 *  - frequency: the cutoff frequency in Hz
 *  - resonance: the resonance (stable values in the range 0 - 1.8)
 */
struct sig_dsp_Ladder {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The filter's inputs.
     */
    struct sig_dsp_FourPoleFilter_Inputs inputs;

    /**
     * @brief The filter's parameters.
     */
    struct sig_dsp_Ladder_Parameters parameters;

    /**
     * @brief The filter's outputs.
     */
    struct sig_dsp_FourPoleFilter_Outputs outputs;

    /**
     * @brief The filter's state.
     */
    struct sig_filter_Ladder state;

    /**
     * @brief The frequency from the previous sample.
     */
    float previousFrequency;
};

/**
 * @brief The specification of sig_dsp_Ladder.
 */
extern const struct sig_spec_Signal sig_dsp_Ladder_spec;

struct sig_dsp_Ladder* sig_dsp_Ladder_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Ladder_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Ladder_generate(void* signal);
void sig_dsp_Ladder_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Ladder* self);



struct sig_dsp_TiltEQ_Inputs {
    float_array_ptr source;
    float_array_ptr frequency; // 20-20000 Hz
    float_array_ptr gain; // -1.0 to 1.0, for -6 to +6 dB
};

/**
 * @brief A Tilt Equalizer.
 *
 * Boosts a range of the spectrum above or below the centre frequency
 * while attenuating the opposite range by five times as many decibels.
 *
 * More extreme settings will turn the filter into a first order low-pass
 * or high-pass. This is achieved with greater gain factors
 * (e.g.: +6db for high pass, or -6db for low pass)
 *
 * This implementation is written by moc.liamg@321tiloen
 * from the musicdsp.org archive. It is an emulation
 * of the "Niveau" filter from the "Elysia mPressor" compressor plugin.
 *
 * https://www.musicdsp.org/en/latest/Filters/267-simple-tilt-equalizer.html
 *
 *  Inputs:
 *  - source: the input to filter
 *  - frequency: the centre frequency in Hz (20-20000 Hz)
 *  - gain: the EQ gain, from -1.0 (-6 dB) to 1.0 (+6 dB)
 */
struct sig_dsp_TiltEQ {
    struct sig_Signal signal;
    struct sig_dsp_TiltEQ_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;

    float sr3;
    float lpOut;
};

/**
 * @brief The specification of sig_dsp_TiltEQ.
 */
extern const struct sig_spec_Signal sig_dsp_TiltEQ_spec;

struct sig_dsp_TiltEQ* sig_dsp_TiltEQ_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_TiltEQ_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_TiltEQ_generate(void* signal);
void sig_dsp_TiltEQ_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_TiltEQ* self);



/**
 * @brief The state variable filter's inputs.
 */
struct sig_dsp_SVF_Inputs {
    float_array_ptr source;
    float_array_ptr frequency;
    float_array_ptr resonance;
};

/**
 * @brief The state variable filter's outputs, one for each response shape.
 */
struct sig_dsp_SVF_Outputs {
    /**
     * @brief The low pass output.
     */
    float_array_ptr low;

    /**
     * @brief The band pass output.
     */
    float_array_ptr band;

    /**
     * @brief The high pass output.
     */
    float_array_ptr high;

    /**
     * @brief The notch output, the sum of the low and high pass outputs.
     */
    float_array_ptr notch;

    /**
     * @brief The peak output, the difference of the high and low pass outputs.
     */
    float_array_ptr peak;

    /**
     * @brief The all pass output.
     */
    float_array_ptr all;
};

/**
 * @brief The Cytomic State Variable Filter.
 *
 * This filter implements the optimised trapezoidal state variable filter from
 * Andrew Simper's "Solving the continuous SVF equations using
 * trapezoidal integration and equivalent currents" (2016).
 * https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf
 *
 * It is a stable second order filter with a 12 dB per octave cutoff slope.
 * The filter provides separate simultaneous outputs for its low pass, band pass,
 * high pass, notch, peak, and all pass responses.
 * Audio rate modulation of the filter's inputs is stable.
 *
 * Inputs:
 *  - source: the signal to filter
 *  - frequency: the cutoff frequency in Hz, from 0 to 0.49 times the sample rate
 *  - resonance: the resonance, normalized to 0.0 to 1.0. A value of 0.0 gives
 *    a heavily damped filter with a Q of 0.5, and a value of 1.0 gives the
 *    maximum resonance, with a Q of 100
 */
struct sig_dsp_SVF {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The filter's inputs.
     */
    struct sig_dsp_SVF_Inputs inputs;

    /**
     * @brief The filter's outputs, one for each response shape.
     */
    struct sig_dsp_SVF_Outputs outputs;

    /**
     * @brief The filter's state.
     */
    struct sig_filter_SVF state;

    /**
     * @brief The frequency from the previous sample, in Hz.
     */
    float previousFrequency;

    /**
     * @brief The resonance from the previous sample.
     */
    float previousResonance;
};

/**
 * @brief The specification of sig_dsp_SVF.
 */
extern const struct sig_spec_Signal sig_dsp_SVF_spec;

/**
 * @brief Resets the state of a state variable filter Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_SVF_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Allocates and initialises a state variable filter Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_SVF* sig_dsp_SVF_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the state variable filter Signal
 */
void sig_dsp_SVF_generate(void* signal);

/**
 * @brief Frees a state variable filter Signal that was created with
 * sig_dsp_SVF_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_SVF_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SVF* self);

/**
 * @brief A low pass state variable filter.
 *
 * This filter uses the same core as sig_dsp_SVF, but writes only its low pass output.
 * Use it to reduce memory consumption when only a low pass response is needed.
 *
 * Inputs:
 *  - source: the signal to filter
 *  - frequency: the cutoff frequency in Hz, from 0 to 0.49 times the sample rate
 *  - resonance: the resonance, normalized to 0.0 to 1.0
 */
struct sig_dsp_SVFLowPass {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The filter's inputs.
     */
    struct sig_dsp_SVF_Inputs inputs;

    /**
     * @brief The filter's main output.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The filter's state.
     */
    struct sig_filter_SVF state;

    /**
     * @brief The frequency from the previous sample, in Hz.
     */
    float previousFrequency;

    /**
     * @brief The resonance from the previous sample.
     */
    float previousResonance;
};

/**
 * @brief The specification of sig_dsp_SVFLowPass.
 */
extern const struct sig_spec_Signal sig_dsp_SVFLowPass_spec;

/**
 * @brief Resets the state of a low pass state variable filter Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_SVFLowPass_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Allocates and initialises a low pass state variable filter Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_SVFLowPass* sig_dsp_SVFLowPass_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the low pass state variable filter Signal
 */
void sig_dsp_SVFLowPass_generate(void* signal);

/**
 * @brief Frees a low pass state variable filter Signal that was created with
 * sig_dsp_SVFLowPass_new().
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_SVFLowPass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SVFLowPass* self);



struct sig_dsp_Delay_Inputs {
    float_array_ptr source;
    float_array_ptr delayTime;
};

/**
 * @brief The parameters of a Signal that allocates a delay line.
 */
struct sig_dsp_Delay_Parameters {
    /**
     * @brief The longest delay in seconds.
     *
     * Defaults to sig_DEFAULT_MAX_DELAY_TIME.
     */
    float maxDelayTime;
};

struct sig_dsp_Delay {
    struct sig_Signal signal;
    struct sig_dsp_Delay_Inputs inputs;
    struct sig_dsp_Delay_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The delay line.
     *
     * Allocated when the Signal is prepared.
     */
    struct sig_DelayLine* delayLine;

    /**
     * @brief The delay line's allocator.
     *
     * NULL if the Signal hasn't been prepared.
     */
    struct sig_Allocator* delayLineAllocator;
};

/**
 * @brief The specification of sig_dsp_Delay.
 */
extern const struct sig_spec_Signal sig_dsp_Delay_spec;

struct sig_dsp_Delay* sig_dsp_Delay_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Prepares the Delay by allocating its delay line.
 *
 * @param signal the Signal to prepare
 * @param context the signal context
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if maxDelayTime isn't
 * valid. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 */
void sig_dsp_Delay_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Frees the delay line.
 *
 * @param signal the Signal
 */
void sig_dsp_Delay_release(void* signal);

void sig_dsp_Delay_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Delay_read(struct sig_dsp_Delay* self, float source,
    size_t i);
void sig_dsp_Delay_generate(void* signal);
void sig_dsp_Delay_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Delay* self);

/**
 * @brief The specification of sig_dsp_DelayTap, which is a sig_dsp_Delay.
 */
extern const struct sig_spec_Signal sig_dsp_DelayTap_spec;

/**
 * @brief Creates a Delay that reads from a line without writing to it.
 *
 * A DelayTap must be generated before the DelayWrite Signal writes into
 * the same delay line. If the delay time is shorter than a block, DelayTap
 * will repeat the newest sample in the delay line.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_Delay* sig_dsp_DelayTap_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_DelayTap_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_DelayTap_generate(void* signal);
void sig_dsp_DelayTap_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Delay* self);

struct sig_dsp_DelayWrite_Inputs {
    float_array_ptr source;
};

struct sig_dsp_DelayWrite {
    struct sig_Signal signal;
    struct sig_dsp_DelayWrite_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;

    struct sig_DelayLine* delayLine;
};

/**
 * @brief The specification of sig_dsp_DelayWrite.
 */
extern const struct sig_spec_Signal sig_dsp_DelayWrite_spec;

struct sig_dsp_DelayWrite* sig_dsp_DelayWrite_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_DelayWrite_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_DelayWrite_generate(void* signal);
void sig_dsp_DelayWrite_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DelayWrite* self);


struct sig_dsp_Comb_Inputs {
    float_array_ptr source;
    float_array_ptr delayTime;
    float_array_ptr feedbackGain;
    float_array_ptr lpfCoefficient;
};

/**
 * @brief A feedback comb filter with a one-pole low-pass filter in the
 * feedback path.
 *
 * The output is the delayed signal prior to it being low-pass filtered.
 */
struct sig_dsp_Comb {
    struct sig_Signal signal;
    struct sig_dsp_Comb_Inputs inputs;
    struct sig_dsp_Delay_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The delay line.
     *
     * Allocated when the Signal is prepared.
     */
    struct sig_DelayLine* delayLine;

    /**
     * @brief The delay line's allocator.
     *
     * NULL if the Signal hasn't been prepared.
     */
    struct sig_Allocator* delayLineAllocator;

    float previousSample;
};

/**
 * @brief The specification of sig_dsp_Comb.
 */
extern const struct sig_spec_Signal sig_dsp_Comb_spec;

struct sig_dsp_Comb* sig_dsp_Comb_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Prepares a Comb by allocating its delay line.
 *
 * @param signal the Signal to prepare
 * @param context the signal context
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if maxDelayTime isn't
 * valid. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 */
void sig_dsp_Comb_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Frees the delay line.
 *
 * @param signal the Signal
 */
void sig_dsp_Comb_release(void* signal);

void sig_dsp_Comb_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Comb_generate(void* signal);
void sig_dsp_Comb_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Comb* self);



struct sig_dsp_Allpass_Inputs {
    float_array_ptr source;
    float_array_ptr delayTime;
    float_array_ptr g;
};

struct sig_dsp_Allpass {
    struct sig_Signal signal;
    struct sig_dsp_Allpass_Inputs inputs;
    struct sig_dsp_Delay_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The delay line.
     *
     * Allocated when the Signal is prepared.
     */
    struct sig_DelayLine* delayLine;

    /**
     * @brief The delay line's allocator.
     *
     * NULL if the Signal hasn't been prepared.
     */
    struct sig_Allocator* delayLineAllocator;
};

/**
 * @brief The specification of sig_dsp_Allpass.
 */
extern const struct sig_spec_Signal sig_dsp_Allpass_spec;

struct sig_dsp_Allpass* sig_dsp_Allpass_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Prepares an Allpass by allocating its delay line.
 *
 * @param signal the Signal to prepare
 * @param context the signal context
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if maxDelayTime isn't
 * valid. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 */
void sig_dsp_Allpass_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Frees the delay line.
 *
 * @param signal the Signal
 */
void sig_dsp_Allpass_release(void* signal);

void sig_dsp_Allpass_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Allpass_generate(void* signal);
void sig_dsp_Allpass_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Allpass* self);



struct sig_dsp_Chorus_Inputs {
    /**
     * @brief The signal to process.
     */
    float_array_ptr source;

    /**
     * @brief The delay time at the centre of the modulation, in seconds.
     */
    float_array_ptr delayTime;

    /**
     * @brief The frequency of the modulation.
     *
     * Defaults to 1 Hz.
     */
    float_array_ptr speed;

    /**
     * @brief The largest change that modulation can make to the delay time,
     * in seconds.
     */
    float_array_ptr width;

    /**
     * @brief The gain of the feedback, which is subtracted from the source.
     */
    float_array_ptr feedbackGain;

    /**
     * @brief The gain of the modulated delay.
     *
     * Defaults to 1.0.
     */
    float_array_ptr feedforwardGain;

    /**
     * @brief The gain of the source and its feedback.
     *
     * Defaults to 1.0.
     */
    float_array_ptr blend;
};

struct sig_dsp_Chorus_Outputs {
    /**
     * @brief The processed signal.
     */
    float_array_ptr main;

    /**
     * @brief The delay time modulator.
     */
    float_array_ptr modulator;
};

/**
 * @brief A chorus, flanger, and vibrato effect.
 *
 * Mixes the source with a modulated delay and soft clips a third of the sum.
 * From Jon Dattorro, "Effect Design, Part 2: Delay-Line Modulation and Chorus."
 */
struct sig_dsp_Chorus {
    struct sig_Signal signal;
    struct sig_dsp_Chorus_Inputs inputs;
    struct sig_dsp_Delay_Parameters parameters;
    struct sig_dsp_Chorus_Outputs outputs;

    /**
     * @brief The delay line.
     *
     * Allocated when the Signal is prepared.
     */
    struct sig_DelayLine* delayLine;

    /**
     * @brief The delay line's allocator.
     *
     * NULL if the Signal hasn't been prepared.
     */
    struct sig_Allocator* delayLineAllocator;

    struct sig_osc_FastLFSine modulator;
    float previousFixedOutput;
    float previousModulatedOutput;
};

/**
 * @brief The specification of sig_dsp_Chorus.
 */
extern const struct sig_spec_Signal sig_dsp_Chorus_spec;

struct sig_dsp_Chorus* sig_dsp_Chorus_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Prepares a Chorus by allocating its delay line.
 *
 * @param signal the Signal to prepare
 * @param context the signal context
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if maxDelayTime isn't
 * valid. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 */
void sig_dsp_Chorus_prepare(void* signal, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Frees the delay line.
 *
 * @param signal the Signal
 */
void sig_dsp_Chorus_release(void* signal);

void sig_dsp_Chorus_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Chorus_generate(void* signal);
void sig_dsp_Chorus_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Chorus* self);



struct sig_dsp_LinearXFade_Inputs {
    float_array_ptr left;
    float_array_ptr right;
    float_array_ptr mix;
};

struct sig_dsp_LinearXFade {
    struct sig_Signal signal;
    struct sig_dsp_LinearXFade_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_LinearXFade.
 */
extern const struct sig_spec_Signal sig_dsp_LinearXFade_spec;

struct sig_dsp_LinearXFade* sig_dsp_LinearXFade_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_LinearXFade_generate(void* signal);
void sig_dsp_LinearXFade_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_LinearXFade* self);



// TODO: Don't hardcode these.
#define sig_dsp_Calibrator_NUM_STAGES 6
#define sig_dsp_Calibrator_TARGET_VALUES {0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 4.75f}

struct sig_dsp_Calibrator_Inputs {
    float_array_ptr source;
    float_array_ptr gate;
};

struct sig_dsp_Calibrator_Node {
    float target;
    size_t numSamplesRecorded;
    float min;
    float max;
    float sum;
    float avg;
    float diff;
};

void sig_dsp_Calibrator_Node_init(struct sig_dsp_Calibrator_Node* nodes,
    float_array_ptr targetValues, size_t numNodes);

size_t sig_dsp_Calibrator_locateIntervalForValue(float x,
    struct sig_dsp_Calibrator_Node* nodes, size_t numNodes);

/**
 * @brief The lowest slope at which to extend the line between two readings.
 */
#define sig_dsp_Calibrator_MIN_SLOPE 0.5f

/**
 * @brief The highest slope at which to extend the line between two readings.
 */
#define sig_dsp_Calibrator_MAX_SLOPE 2.0f

/**
 * @brief Calibrates a value outside the range of the readings.
 *
 * Extends the line between two readings. If the line is too steep or too shallow,
 * a fixed offset is applied.
 *
 * @param x the value to calibrate
 * @param nearest the reading nearest to the value
 * @param interval the first of the two readings that define the line
 * @return the calibrated value
 */
float sig_dsp_Calibrator_extrapolate(float x,
    const struct sig_dsp_Calibrator_Node* nearest,
    const struct sig_dsp_Calibrator_Node* interval);

/**
 * @brief Calibrates a value by interpolating between the nearest readings.
 *
 * Outside the range of the readings, the line through the two nearest readings
 * is extended.
 *
 * @param x the value to calibrate
 * @param nodes the readings and their targets
 * @param numNodes the number of nodes, which must be at least 2
 * @return the calibrated value
 */
float sig_dsp_Calibrator_fitValueToCalibrationData(float x,
    struct sig_dsp_Calibrator_Node* nodes, size_t numNodes);

struct sig_dsp_Calibrator {
    struct sig_Signal signal;
    struct sig_dsp_Calibrator_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;

    struct sig_dsp_Calibrator_Node nodes[sig_dsp_Calibrator_NUM_STAGES];
    float previousGate;
    size_t stage;
};

/**
 * @brief The specification of sig_dsp_Calibrator.
 */
extern const struct sig_spec_Signal sig_dsp_Calibrator_spec;

struct sig_dsp_Calibrator* sig_dsp_Calibrator_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_Calibrator_reset(void* signal, struct sig_SignalContext* context);
void sig_dsp_Calibrator_generate(void* signal);
void sig_dsp_Calibrator_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Calibrator* self);


struct sig_dsp_SineWavefolder_Inputs {
    float_array_ptr source;
    float_array_ptr gain;
    float_array_ptr factor;
};

struct sig_dsp_SineWavefolder {
    struct sig_Signal signal;
    struct sig_dsp_SineWavefolder_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_SineWavefolder.
 */
extern const struct sig_spec_Signal sig_dsp_SineWavefolder_spec;

struct sig_dsp_SineWavefolder* sig_dsp_SineWavefolder_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_SineWavefolder_generate(void* signal);
void sig_dsp_SineWavefolder_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SineWavefolder* self);


struct sig_dsp_NoiseGate_Inputs {
    float_array_ptr source;
    float_array_ptr threshold;
};

/**
 * @brief Silences a signal below a threshold.
 */
struct sig_dsp_NoiseGate {
    struct sig_Signal signal;
    struct sig_dsp_NoiseGate_Inputs inputs;
    struct sig_dsp_ScaleOffset_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_NoiseGate.
 */
extern const struct sig_spec_Signal sig_dsp_NoiseGate_spec;

struct sig_dsp_NoiseGate* sig_dsp_NoiseGate_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);
void sig_dsp_NoiseGate_generate(void* signal);
void sig_dsp_NoiseGate_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_NoiseGate* self);


/*******************************
 * Inline function definitions *
 *******************************/

// Every function above is declared before the function definitions below,
// so that the functions here can call the declared function above.

#define sig_DelayLine_readAtTime_IMPL(self, source, tapTime,\
    sampleRate, readFn)\
    float sample;\
    if (tapTime <= 0.0f) {\
        sample = source;\
    } else {\
        float readPos = tapTime * sampleRate;\
        float maxDelayLength = (float) self->buffer->length;\
        if (readPos >= maxDelayLength) {\
            readPos = maxDelayLength - 1;\
        }\
        sample = readFn(self, readPos);\
    }\
    return sample

#define sig_DelayLine_readAtTimes_IMPL(self, source, tapTimes,\
    tapGains, numTaps, sampleRate, timeScale, readFn)\
    const float* SIG_RESTRICT restrictTapTimes = FLOAT_ARRAY(tapTimes);\
    const float* SIG_RESTRICT restrictTapGains = FLOAT_ARRAY(tapGains);\
    float tapSum = 0;\
    for (size_t i = 0; i < numTaps; i++) {\
        float tapTime = restrictTapTimes[i];\
        float scaledTapTime = tapTime * timeScale;\
        float gain = restrictTapGains[i];\
        float sample;\
        if (tapTime <= 0.0f) {\
            sample = source;\
        } else {\
            float readPos = scaledTapTime * sampleRate;\
            float maxDelayLength = (float) self->buffer->length;\
            if (readPos >= maxDelayLength) {\
                readPos = maxDelayLength - 1;\
            }\
            sample = readFn(self, readPos);\
        }\
        tapSum += sample * gain;\
    }\
    return tapSum

#define sig_DelayLine_comb_IMPL(self, sample, readPos, g, readFn) \
    float read = readFn(self, readPos); \
    float toWrite = sig_DelayLine_feedback(sample, read, g); \
    sig_DelayLine_write(self, toWrite); \
    return read

#define sig_DelayLine_allpass_IMPL(self, sample, readPos, g,\
    readFn) \
    float read = readFn(self, readPos); \
    float toWrite = sample + (g * read); \
    sig_DelayLine_write(self, toWrite); \
    return read - (g * toWrite) \


inline float sig_fminf(float a, float b) {
    float r;
#ifdef __arm__
    asm("vminnm.f32 %[d], %[n], %[m]" : [d] "=t"(r) : [n] "t"(a), [m] "t"(b) :);
#else
    r = (a < b) ? a : b;
#endif // __arm__
    return r;
}

inline float sig_fmaxf(float a, float b) {
    float r;
#ifdef __arm__
    asm("vmaxnm.f32 %[d], %[n], %[m]" : [d] "=t"(r) : [n] "t"(a), [m] "t"(b) :);
#else
    r = (a > b) ? a : b;
#endif // __arm__
    return r;
}

inline float sig_clamp(float value, float min, float max) {
    return sig_fminf(sig_fmaxf(value, min), max);
}

inline float sig_detent(float value, float tolerance) {
    float nearest = roundf(value);

    return fabsf(value - nearest) <= tolerance ? nearest : value;
}

inline float sig_fastMod1f(float x) {
    int32_t ix = (int32_t) x;
    float r = x - (float) ix;
    r += (float) (r < 0.0f);

    // Tiny negative values can round up to exactly 1.0.
    return r < 1.0f ? r : 0.0f;
}

inline float sig_flooredfmodf(float numer, float denom) {
    float remain = fmodf(numer, denom);
    if ((remain > 0.0f && denom < 0.0f) ||
        (remain < 0.0f && denom > 0.0f)) {
        remain = remain + denom;
    }

    return remain;
}

inline float sig_fastTanhf(float x) {
    // From https://gist.github.com/ndonald2/534831b639b8c78d40279b5007e06e5b
    if (x > 3.0f) {
        return 1.0f;
    }

    if (x < -3.0f) {
        return -1.0f;
    }

    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float sig_linearMap(float value,
    float fromMin, float fromMax, float toMin, float toMax) {
    if (fromMin == fromMax) {
        return toMin;
    }

    float position = sig_clamp((value - fromMin) / (fromMax - fromMin),
        0.0f, 1.0f);

    return position * (toMax - toMin) + toMin;
}

inline uint16_t sig_unipolarToUint12(float sample) {
    return (uint16_t) (sample * 4095.0f);
}

inline uint16_t sig_bipolarToUint12(float sample) {
    float normalized = sample * 0.5 + 0.5;
    return (uint16_t) (normalized * 4095.0f);
}

inline uint16_t sig_bipolarToInvUint12(float sample) {
    return sig_bipolarToUint12(-sample);
}

inline float sig_uint16ToBipolar(uint16_t sample) {
    float normalized = (float) (sample / 65535.0f);
    float scaled = normalized * 2.0f - 1.0f;

    return scaled;
}

inline float sig_uint16ToUnipolar(uint16_t sample) {
    float normalized = (float) (sample / 65535.0f);

    return normalized;
}

inline float sig_invUint16ToBipolar(uint16_t sample) {
    return -sig_uint16ToBipolar(sample);
}

// TODO: Unit tests.
inline float sig_sum(float_array_ptr values,
    size_t length) {
    float sum = 0;
    for (size_t i = 0; i < length; i++) {
        sum += FLOAT_ARRAY(values)[i];
    }

    return sum;
}

// TODO: Unit tests.
inline size_t sig_indexOfMin(float_array_ptr values,
    size_t length) {
    size_t indexOfMin = 0;

    if (length < 1) {
        return indexOfMin;
    }

    float minValue = FLOAT_ARRAY(values)[0];
    for (size_t i = 1; i < length; i++) {
        float currentValue = FLOAT_ARRAY(values)[i];
        if (currentValue < minValue) {
            indexOfMin = i;
            minValue = currentValue;
        }
    }

    return indexOfMin;
}

// TODO: Unit tests.
inline size_t sig_indexOfMax(float_array_ptr values,
    size_t length) {
    size_t indexOfMax = 0;

    if (length < 1) {
        return indexOfMax;
    }

    float maxValue = FLOAT_ARRAY(values)[0];
    for (size_t i = 1; i < length; i++) {
        float currentValue = FLOAT_ARRAY(values)[i];
        if (currentValue > maxValue) {
            indexOfMax = i;
            maxValue = currentValue;
        }
    }

    return indexOfMax;
}

// TODO: Unit tests.
inline float sig_filter_mean(float_array_ptr values,
    size_t length) {
    float sum = sig_sum(values, length);
    return sum / (float) length;
}

// TODO: Unit tests.
inline float sig_filter_meanExcludeMinMax(
    float_array_ptr values, size_t length) {
    if (length < 1) {
        return 0.0f;
    } else if (length < 3) {
        return sig_filter_mean(values, length);
    }

    float min = FLOAT_ARRAY(values)[sig_indexOfMin(values, length)];
    float max = FLOAT_ARRAY(values)[sig_indexOfMax(values, length)];
    float exclude = min + max;
    float sum = sig_sum(values, length) - exclude;
    return sum / (float) (length - 2);
}

// TODO: Unit tests.
inline float sig_filter_ema(float current, float previous,
    float a) {
    return (a * current) + (1 - a) * previous;
}

inline float sig_filter_onepole(float current, float previous, float a1) {
    return current + a1 * (previous - current);
}

inline float sig_filter_onepole_highPass(float current, float previousLow,
    float a1) {
    // Passes half the sample rate at its original level.
    return 0.5f * (1.0f + a1) * (current - previousLow);
}

inline float sig_filter_onepole_calculateCoefficient(
    float frequency, float sampleRate) {
    return expf(-2.0f * sig_PI * (frequency / sampleRate));
}

inline float sig_filter_smooth_calculateCoefficient(
    float time, float sampleRate) {
    return expf(sig_LOG0_001 / (time * sampleRate));
}

inline float sig_filter_dcBlock(float current,
    float previousInput, float previousOutput, float r) {
    return current - previousInput + r * previousOutput;
}

inline float sig_filter_dcBlock_calculateCoefficient(
    float frequency, float sampleRate) {
    return 1.0f - (sig_TWOPI * frequency / sampleRate);
}

inline float sig_filter_svf_highPass(float input, float band,
    float low, float k) {
    return input - k * band - low;
}

inline float sig_filter_svf_notch(float input, float band,
    float low, float k) {
    return input - k * band;
}

inline float sig_filter_svf_peak(float input, float band,
    float low, float k) {
    return input - k * band - 2.0f * low;
}

inline float sig_filter_svf_allPass(float input, float band,
    float low, float k) {
    return input - 2.0f * k * band;
}

inline float sig_filter_allpass(float x, float previousX, float previousY,
    float a) {
    return a * (x - previousY) + previousX;
}

inline float sig_filter_Smooth_generate(
    struct sig_filter_Smooth* self, float value) {
    float smoothed = sig_filter_onepole(value, self->previous, self->coeff);
    self->previous = smoothed;

    return smoothed;
}

inline float sig_filter_DCBlock_generate(
    struct sig_filter_DCBlock* self, float value) {
    float output = sig_filter_dcBlock(value,
        self->previousInput, self->previousOutput, self->r);
    self->previousInput = value;
    self->previousOutput = output;

    return output;
}

inline void sig_filter_SVF_calculateCoefficients(
    struct sig_filter_SVF* self, float frequency, float resonance,
    float sampleRate) {
    // Clamp the cutoff below the frequency at which floating point rounding of
    // pi pushes the tangent past its pole, which flips the coefficients' sign.
    frequency = sig_clamp(frequency, 0.0f, sampleRate * 0.49f);
    resonance = sig_clamp(resonance, 0.0f, 1.0f);

    float g = tanf(sig_PI * frequency / sampleRate);
    // A minimum damping keeps the filter bounded when a resonance control
    // reaches full scale.
    float k = sig_fmaxf(2.0f - 2.0f * resonance, 0.01f);

    self->k = k;
    self->a1 = 1.0f / (1.0f + g * (g + k));
    self->a2 = g * self->a1;
    self->a3 = g * self->a2;
}

inline void sig_filter_SVF_generate(struct sig_filter_SVF* self,
    float value, struct sig_filter_SVF_Taps* taps) {
    float v3 = value - self->ic2eq;
    float band = self->a1 * self->ic1eq + self->a2 * v3;
    float low = self->ic2eq + self->a2 * self->ic1eq + self->a3 * v3;
    self->ic1eq = 2.0f * band - self->ic1eq;
    self->ic2eq = 2.0f * low - self->ic2eq;

    taps->input = value;
    taps->band = band;
    taps->low = low;
}

inline void sig_filter_Ladder_calculateCoefficients(
    struct sig_filter_Ladder* self, float frequency, float sampleRate) {
    frequency = sig_clamp(frequency, 5.0f, sampleRate * 0.425f);
    float wc = frequency * (float) (sig_TWOPI /
        ((float) self->interpolation * sampleRate));
    float wc2 = wc * wc;
    self->alpha = 0.9892f * wc - 0.4324f *
        wc2 + 0.1381f * wc * wc2 - 0.0202f * wc2 * wc2;
    self->qAdjust = 1.006f + 0.0536f * wc - 0.095f * wc2 - 0.05f * wc2 * wc2;
}

inline float sig_filter_Ladder_calcStage(
    struct sig_filter_Ladder* self, float s, uint8_t i) {
    float ft = s * (1.0f/1.3f) + (0.3f/1.3f) * self->z0[i] - self->z1[i];
    ft = ft * self->alpha + self->z1[i];
    self->z1[i] = ft;
    self->z0[i] = s;
    return ft;
}

inline float sig_filter_Ladder_calcStageInput(
    struct sig_filter_Ladder* self, float value, float interp,
    float resonance, float passbandGain) {
    // Interpolate from the previous input sample toward the current one over
    // the sub-steps, so the input stays continuous across sample boundaries.
    float inInterp = (1.0f - interp) * self->previousInput + interp * value;
    float k = 4.0f * resonance;

    return inInterp - (self->z1[3] - passbandGain * inInterp) *
        k * self->qAdjust;
}

inline void sig_filter_Ladder_calcStages(
    struct sig_filter_Ladder* self, float u,
    struct sig_filter_Ladder_Taps* taps) {
    float stage1 = sig_filter_Ladder_calcStage(self, u, 0);
    float stage2 = sig_filter_Ladder_calcStage(self, stage1, 1);
    float stage3 = sig_filter_Ladder_calcStage(self, stage2, 2);
    float stage4 = sig_filter_Ladder_calcStage(self, stage3, 3);

    taps->input = u;
    taps->pole1 = stage1;
    taps->pole2 = stage2;
    taps->pole3 = stage3;
    taps->pole4 = stage4;
}

inline void sig_filter_Ladder_generate(struct sig_filter_Ladder* self,
    float value, float resonance, float passbandGain,
    struct sig_filter_Ladder_Taps* taps) {
    const uint8_t interpolation = self->interpolation;
    const float interpolationRecip = self->interpolationRecip;
    float totals[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    float interp = 0.0f;

    for (size_t os = 0; os < interpolation; os++) {
        float u = sig_filter_Ladder_calcStageInput(self, value, interp,
            resonance, passbandGain);
        u = sig_fastTanhf(u);

        struct sig_filter_Ladder_Taps step;
        sig_filter_Ladder_calcStages(self, u, &step);
        totals[0] = step.input;
        totals[1] += step.pole1 * interpolationRecip;
        totals[2] += step.pole2 * interpolationRecip;
        totals[3] += step.pole3 * interpolationRecip;
        totals[4] += step.pole4 * interpolationRecip;
        interp += interpolationRecip;
    }
    self->previousInput = value;

    taps->input = totals[0];
    taps->pole1 = totals[1];
    taps->pole2 = totals[2];
    taps->pole3 = totals[3];
    taps->pole4 = totals[4];
}

inline float sig_osc_Oscillator_wrapPhase(float phase) {
    return sig_fastMod1f(phase);
}

inline float sig_osc_Oscillator_normalizedPhase(uint32_t phaseAccumulator) {
    // Only use the top 24 bits. Converting all 32 could round up to 1.0.
    return (float) (phaseAccumulator >> 8) * (1.0f / 16777216.0f);
}

inline uint32_t sig_osc_Oscillator_phaseIncrement(float cycles) {
    // The integer cast below is only valid from -0.5 up to 0.5 cycles.
    // Negating the condition catches NaN, too.
    if (!(cycles >= -0.5f && cycles < 0.5f)) {
        cycles -= roundf(cycles);
        if (!(cycles >= -0.5f && cycles < 0.5f)) {
            // This is either NaN or 0.5, which is the same phase as -0.5.
            cycles = cycles == 0.5f ? -0.5f : 0.0f;
        }
    }

    return (uint32_t) (int32_t) (cycles * 4294967296.0f);
}

inline float sig_osc_Oscillator_accumulatePhase(
    uint32_t* phaseAccumulator, float frequency, float sampleRate) {
    // Dividing separately lets the compiler move the division out of loops.
    const uint32_t increment = sig_osc_Oscillator_phaseIncrement(
        frequency * (1.0f / sampleRate));
    const uint32_t previousPhase = *phaseAccumulator;
    *phaseAccumulator = previousPhase + increment;

    // Increments above half a cycle are negative numbers that wrapped around.
    const bool isBackward = increment > UINT32_MAX / 2 + 1;
    const uint32_t distance = isBackward ? 0u - increment : increment;
    // This is 0 when the phase is at the start of its cycle.
    const uint32_t remaining = isBackward ? previousPhase : 0u - previousPhase;

    return remaining > 0 && distance >= remaining ? 1.0f : 0.0f;
}

inline float sig_osc_Wavetable_generate(
    struct sig_osc_Wavetable* self, float frequency,
    float phaseOffset, float sampleRate, float* eocOut) {
    float modulatedPhase = sig_osc_Oscillator_normalizedPhase(
        self->phaseAccumulator) + phaseOffset;
    *eocOut = self->eoc;
    modulatedPhase = sig_osc_Oscillator_wrapPhase(modulatedPhase);
    float sample = sig_Buffer_readLinearAtPhase(self->wavetable,
        modulatedPhase);
    self->eoc = sig_osc_Oscillator_accumulatePhase(&self->phaseAccumulator,
        frequency, sampleRate);

    return sample;
}

inline float sig_osc_WavetableBank_generate(
    struct sig_osc_WavetableBank* self,
    float frequency, float phaseOffset, float tableIndex,
    float sampleRate, float* eocOut) {
        // TODO: Precompute this.
        float numTables = (float) self->wavetables->length;
        // TODO: Reduce duplication with sig_osc_Wavetable
        float modulatedPhase = sig_osc_Oscillator_normalizedPhase(
            self->phaseAccumulator) + phaseOffset;
        *eocOut = self->eoc;
        modulatedPhase = sig_fastMod1f(modulatedPhase);
        float scaledTableIdx = tableIndex * numTables;
        float sample = sig_WavetableBank_readLinearAtPhase(
            self->wavetables, scaledTableIdx, modulatedPhase);
        self->eoc = sig_osc_Oscillator_accumulatePhase(&self->phaseAccumulator,
            frequency, sampleRate);

        return sample;
}

inline float sig_osc_AdditiveWavetableBank_readAtPhase(
    struct sig_osc_AdditiveWavetableBank* self, float frequency, float phase,
    float tableIndex) {
    float waveIdx = tableIndex * (float) self->wavetables->numShapes;

    // Logarithms are expensive, so the level is only
    // recalculated when the frequency changes.
    if (frequency != self->previousFrequency) {
        self->level = sig_AdditiveWavetableBank_levelForFrequency(
            self->wavetables, frequency);
        self->previousFrequency = frequency;
    }

    return sig_AdditiveWavetableBank_readLinearAtPhase(self->wavetables,
        self->level, waveIdx, phase);
}

inline float sig_osc_AdditiveWavetableBank_generate(
    struct sig_osc_AdditiveWavetableBank* self, float frequency,
    float phaseOffset, float tableIndex, float sampleRate, float* eocOut) {
    float modulatedPhase = sig_osc_Oscillator_normalizedPhase(
        self->phaseAccumulator) + phaseOffset;
    *eocOut = self->eoc;
    float sample = sig_osc_AdditiveWavetableBank_readAtPhase(self, frequency,
        sig_osc_Oscillator_wrapPhase(modulatedPhase), tableIndex);
    self->eoc = sig_osc_Oscillator_accumulatePhase(&self->phaseAccumulator,
        frequency, sampleRate);

    return sample;
}

inline float sig_osc_RatioPhasor_followReference(
    struct sig_osc_RatioPhasor* self, float reference) {
    // Remove the jump when the reference wraps around.
    float delta = reference - self->previousReference;
    float wraps = roundf(delta);
    delta -= wraps;
    self->previousReference = reference;

    uint32_t cycleInPeriod = self->cycleInPeriod;
    if (wraps < 0.0f) {
        self->cycle++;
        cycleInPeriod = cycleInPeriod + 1 < self->period ?
            cycleInPeriod + 1 : 0;
    } else if (wraps > 0.0f) {
        self->cycle--;
        cycleInPeriod = cycleInPeriod > 0 ?
            cycleInPeriod - 1 : self->period - 1;
    }
    self->cycleInPeriod = cycleInPeriod;

    return delta;
}

inline void sig_osc_RatioPhasor_correctPhase(
    struct sig_osc_RatioPhasor* self, float reference) {
    float locked = ((float) self->cycleInPeriod + reference) * self->ratio;
    float error = locked - sig_osc_Oscillator_normalizedPhase(self->phase);
    error -= roundf(error);
    self->phase += sig_osc_Oscillator_phaseIncrement(
        error * self->correction);
}

inline float sig_osc_RatioPhasor_generate(struct sig_osc_RatioPhasor* self,
    float reference, float numerator, float denominator, float octaves) {
    // Calculating the ratio is slow. Only do it when something changes.
    if (numerator != self->previousNumerator ||
        denominator != self->previousDenominator ||
        octaves != self->previousOctaves) {
        sig_osc_RatioPhasor_calculateRatio(self, numerator, denominator,
            octaves);
    }

    float increment = self->ratio *
        sig_osc_RatioPhasor_followReference(self, reference);
    bool isLimited = fabsf(increment) > self->maxIncrement;
    if (isLimited) {
        increment = copysignf(self->maxIncrement, increment);
    }
    self->phase += sig_osc_Oscillator_phaseIncrement(increment);

    if (!isLimited && self->locksToReference) {
        sig_osc_RatioPhasor_correctPhase(self, reference);
    }

    return sig_osc_Oscillator_normalizedPhase(self->phase);
}

inline float sig_osc_PeakFrequency_generate(
    struct sig_osc_PeakFrequency* self, float phase, float sampleRate) {
    // Remove the jump when the phase wraps around.
    float delta = phase - self->previousPhase;
    delta -= roundf(delta);
    float frequency = self->hasPreviousPhase ?
        fabsf(delta) * sampleRate : 0.0f;
    self->previousPhase = phase;
    self->hasPreviousPhase = true;

    float releasedPeak = self->peak * self->release;
    self->peak = frequency > releasedPeak ? frequency : releasedPeak;

    return self->peak;
}

inline float sig_osc_ClockPhasor_generate(struct sig_osc_ClockPhasor* self,
    float pulse, float threshold) {
    self->samplesSinceLastPulse++;

    if (pulse >= threshold && self->previousPulse < threshold) {
        if (self->hasPulsed) {
            float period = (float) self->samplesSinceLastPulse;
            float phase = sig_osc_Oscillator_normalizedPhase(self->phase);
            float error = roundf(phase) - phase;
            self->increment = 1.0f / period;
            self->correction = error / period;
            self->correctionRemaining = self->samplesSinceLastPulse;
        }

        self->hasPulsed = true;
        self->samplesSinceLastPulse = 0;
    }
    self->previousPulse = pulse;

    uint32_t phase = self->phase;
    float increment = self->increment;
    if (self->correctionRemaining > 0) {
        increment += self->correction;
        self->correctionRemaining--;
    }
    self->phase = phase + sig_osc_Oscillator_phaseIncrement(increment);

    return sig_osc_Oscillator_normalizedPhase(phase);
}

inline void sig_osc_FastLFSine_setFrequency(
    struct sig_osc_FastLFSine* self, float frequency) {
    self->f = 2.0f * sinf(sig_PI * frequency / self->sampleRate);
}

inline void sig_osc_FastLFSine_setFrequencyFast(
    struct sig_osc_FastLFSine* self, float frequency) {
    self->f = sig_TWOPI * frequency / self->sampleRate;
}

inline void sig_osc_FastLFSine_generate(struct sig_osc_FastLFSine* self) {
    // TODO: Oversample for stability at higher frequencies.
    // Depending on the Q setting, but stability is roughly 1/6
    // of the sample rate.
    // A simple way to do this is to run the filter twice with the same input sample, and discard one output sample.
    self->sinZ = self->sinZ + self->f * self->cosZ;
    self->cosZ = self->cosZ - self->f * self->sinZ;
}

inline void sig_Status_reportResult(
    struct sig_Status* status, enum sig_Result result) {
    if (status != NULL && status->result <= SIG_RESULT_SUCCESS) {
        status->result = result;
    }
}

inline float sig_Buffer_readLinearAtPhase(
    struct sig_Buffer* self,
    float phase) {
    size_t tableLength = self->length;
    float tableIdx = phase * tableLength;

    return sig_interpolate_linear(tableIdx, self->samples, tableLength);
}

inline float sig_WavetableBank_readLinearAtPhase(
    struct sig_WavetableBank* self,
    float tableIdx, float phase) {
        const size_t length = self->length;
        const float lengthF = (float) length;

        // Wrapping requires a division, so it is skipped for the
        // usual case where the index is already within the bank.
        if (tableIdx < 0.0f || tableIdx >= lengthF) {
            tableIdx = sig_flooredfmodf(tableIdx, lengthF);
        }

        size_t tableIdxIntegral = (size_t) tableIdx;
        float tableIdxFractional = tableIdx - (float) tableIdxIntegral;

        // Tiny negative indices can wrap to exactly the length,
        // which is the start of the bank.
        size_t aTableIndex = tableIdxIntegral % length;
        struct sig_Buffer* aTable = self->waves[aTableIndex];
        size_t bTableIndex = (aTableIndex + 1) % length;
        struct sig_Buffer* bTable = self->waves[bTableIndex];

        float a = sig_Buffer_readLinearAtPhase(aTable, phase);
        float b = sig_Buffer_readLinearAtPhase(bTable, phase);
        float sample = a + (b - a) * tableIdxFractional;

        return sample;
}

inline float sig_AdditiveWavetableBank_levelForFrequency(
    struct sig_AdditiveWavetableBank* self, float frequency) {
    float highestLevel = (float) (self->numLevels - 1);
    float level = log2f(fabsf(frequency) / self->lowestFrequency);

    return sig_clamp(level, 0.0f, highestLevel);
}

inline float sig_AdditiveWavetableBank_readLinearAtPhase(
    struct sig_AdditiveWavetableBank* self, float level, float tableIdx,
    float phase) {
    size_t lowerLevel = (size_t) level;
    size_t upperLevel = lowerLevel + 1 < self->numLevels ?
        lowerLevel + 1 : lowerLevel;
    float levelMix = level - (float) lowerLevel;

    float lower = sig_WavetableBank_readLinearAtPhase(
        self->levels[lowerLevel], tableIdx, phase);
    float upper = sig_WavetableBank_readLinearAtPhase(
        self->levels[upperLevel], tableIdx, phase);

    return lower + (upper - lower) * levelMix;
}

inline float sig_DelayLine_readAt(
    struct sig_DelayLine* self, size_t readPos) {
    size_t clampedPos = readPos > 0 ? readPos : 1;
    size_t idx = (self->writeIdx + clampedPos) % self->buffer->length;
    return FLOAT_ARRAY(self->buffer->samples)[idx];
}

inline float sig_DelayLine_linearReadAt(
    struct sig_DelayLine* self, float readPos) {
    size_t maxDelayLength = self->buffer->length;
    float* delayLineSamples = FLOAT_ARRAY(self->buffer->samples);
    float clampedPos = sig_fmaxf(readPos, 1.0f);
    int32_t integ = (int32_t) clampedPos;
    float frac = clampedPos - (float) integ;
    float a = delayLineSamples[(self->writeIdx + integ) % maxDelayLength];
    float b = delayLineSamples[(self->writeIdx + integ + 1) % maxDelayLength];

    return a + (b - a) * frac;
}

inline float sig_DelayLine_cubicReadAt(
    struct sig_DelayLine* self, float readPos) {
    size_t maxDelayLength = self->buffer->length;
    float* delayLineSamples = FLOAT_ARRAY(self->buffer->samples);

    // The delay line is circular, so don't interpolate
    // past the newest or oldest sample.
    float clampedPos = sig_fmaxf(readPos, 1.0f);
    size_t integ = (size_t) clampedPos;
    float frac = clampedPos - (float) integ;
    size_t newer = integ > 1 ? integ - 1 : 1;
    size_t older = integ + 2 < maxDelayLength ? integ + 2 : maxDelayLength;
    float xm1 = delayLineSamples[(self->writeIdx + newer) % maxDelayLength];
    float x0 = delayLineSamples[(self->writeIdx + integ) % maxDelayLength];
    float x1 = delayLineSamples[(self->writeIdx + integ + 1) % maxDelayLength];
    float x2 = delayLineSamples[(self->writeIdx + older) % maxDelayLength];
    float c = (x1 - xm1) * 0.5f;
    float v = x0 - x1;
    float w = c + v;
    float a = w + v + (x2 - x0) * 0.5f;
    float bNeg = w + a;

    return (((a * frac) - bNeg) * frac + c) * frac + x0;
}

inline float sig_DelayLine_allpassReadAt(
    struct sig_DelayLine* self, float readPos,
    float previousSample) {
    size_t maxDelayLength = self->buffer->length;
    float* delayLineSamples = FLOAT_ARRAY(self->buffer->samples);
    float clampedPos = sig_fmaxf(readPos, 1.0f);
    int32_t integ = (int32_t) clampedPos;
    float frac = clampedPos - (float) integ;
    float invFrac = 1.0f - frac;
    float a = delayLineSamples[(self->writeIdx + integ) % maxDelayLength];
    float b = delayLineSamples[(self->writeIdx + integ + 1) % maxDelayLength];

    return b + invFrac * a - invFrac * previousSample;
}

inline float sig_DelayLine_readAtTime(
    struct sig_DelayLine* self, float source,
    float tapTime, float sampleRate) {
    sig_DelayLine_readAtTime_IMPL(self, source, tapTime, sampleRate,
        sig_DelayLine_readAt);
}

inline float sig_DelayLine_linearReadAtTime(
    struct sig_DelayLine* self, float source, float tapTime,
    float sampleRate) {
    sig_DelayLine_readAtTime_IMPL(self, source, tapTime, sampleRate,
        sig_DelayLine_linearReadAt);
}

inline float sig_DelayLine_cubicReadAtTime(
    struct sig_DelayLine* self, float source, float tapTime,
    float sampleRate) {
    sig_DelayLine_readAtTime_IMPL(self, source, tapTime, sampleRate,
        sig_DelayLine_cubicReadAt);
}

inline float sig_DelayLine_allpassReadAtTime(
    struct sig_DelayLine* self, float source, float tapTime,
    float sampleRate, float previousSample) {
    // TODO: Cut and pasted from the sig_DelayLine_readAtTime_IMPL macro above.
    float sample;
    if (tapTime <= 0.0f) {
        sample = source;
    } else {
        float readPos = tapTime * sampleRate;
        float maxDelayLength = (float) self->buffer->length;
        if (readPos >= maxDelayLength) {
            readPos = maxDelayLength - 1;
        }
        sample = sig_DelayLine_allpassReadAt(self, readPos, previousSample);
    }

    return sample;
}

inline float sig_DelayLine_readAtTimes(
    struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale) {
    sig_DelayLine_readAtTimes_IMPL(self, source, tapTimes,
        tapGains, numTaps, sampleRate, timeScale, sig_DelayLine_readAt);
}

inline float sig_DelayLine_linearReadAtTimes(
    struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale) {
    sig_DelayLine_readAtTimes_IMPL(self, source, tapTimes,
        tapGains, numTaps, sampleRate, timeScale, sig_DelayLine_linearReadAt);
}

inline float sig_DelayLine_cubicReadAtTimes(
    struct sig_DelayLine* self, float source,
    float_array_ptr SIG_RESTRICT tapTimes,
    float_array_ptr SIG_RESTRICT tapGains,
    size_t numTaps, float sampleRate, float timeScale) {
    sig_DelayLine_readAtTimes_IMPL(self, source, tapTimes,
        tapGains, numTaps, sampleRate, timeScale, sig_DelayLine_cubicReadAt);
}

inline void sig_DelayLine_write(struct sig_DelayLine* self,
    float sample) {
    size_t maxDelayLength = self->buffer->length;
    FLOAT_ARRAY(self->buffer->samples)[self->writeIdx] = sample;
    self->writeIdx = (self->writeIdx - 1 + maxDelayLength) % maxDelayLength;
}

inline float sig_DelayLine_calcFeedbackGain(float delayTime,
    float decayTime) {
    // Convert 60dB time in secs to feedback gain (g) coefficient
    if (delayTime <= 0.0f || decayTime <= 0.0f) {
        return 0.0f;
    }

    return expf(sig_LOG0_001 * delayTime / decayTime);
}

inline float sig_DelayLine_feedback(float sample,
    float read, float g) {
    return sample + (g * read);
}

inline float sig_DelayLine_comb(struct sig_DelayLine* self,
    float sample, size_t readPos, float g) {
    sig_DelayLine_comb_IMPL(self, sample, readPos, g, sig_DelayLine_readAt);
}

inline float sig_DelayLine_linearComb(
    struct sig_DelayLine* self, float sample, float readPos,
    float g) {
    sig_DelayLine_comb_IMPL(self, sample, readPos, g,
        sig_DelayLine_linearReadAt);
}

inline float sig_DelayLine_cubicComb(
    struct sig_DelayLine* self, float sample, float readPos,
    float g) {
    sig_DelayLine_comb_IMPL(self, sample, readPos, g,
        sig_DelayLine_cubicReadAt);
}

inline float sig_DelayLine_allpass(
    struct sig_DelayLine* self, float sample, size_t readPos,
    float g) {
    sig_DelayLine_allpass_IMPL(self, sample, readPos, g, sig_DelayLine_readAt);
}

inline float sig_DelayLine_linearAllpass(
    struct sig_DelayLine* self, float sample, float readPos,
    float g) {
    sig_DelayLine_allpass_IMPL(self, sample, readPos, g,
        sig_DelayLine_linearReadAt);
}

inline float sig_DelayLine_cubicAllpass(
    struct sig_DelayLine* self, float sample, float readPos,
    float g) {
    sig_DelayLine_allpass_IMPL(self, sample, readPos, g,
        sig_DelayLine_cubicReadAt);
}

inline float sig_mix_linearXFade(float left, float right,
    float mix) {
    float clipped = sig_clamp(mix, -1.0f, 1.0f);
    // At -1.0f, left gain should be 1.0 and right gain should be 0.0;
    // at 0.0, left and right gains should be 0.5;
    // At 1.0 left gain should be 0.0f and right gain should be 1.0.
    float gain = clipped * 0.5f + 0.5f;
    float sample = left + gain * (right - left);

    return sample;
}

inline float sig_shape_sineWavefolder(float x, float gain,
    float factor) {
    float sample = x + gain * sinf(factor * x);
    return sample;
}

inline float sig_shape_softClip(float x, float threshold) {
    threshold = sig_clamp(threshold, 0.0f, 0.99f);

    float magnitude = fabsf(x);
    if (magnitude <= threshold) {
        return x;
    }

    float headroom = 1.0f - threshold;
    float shaped = threshold +
        headroom * sig_fastTanhf((magnitude - threshold) / headroom);

    return (x < 0.0f) ? -shaped : shaped;
}

#ifdef __cplusplus
}
#endif

#endif /* LIBSIGNALETIC_H */
