#ifndef SIGNALETIC_SCALED_CLOCK_FREQUENCY_H
#define SIGNALETIC_SCALED_CLOCK_FREQUENCY_H

#include <libsignaletic.h>

struct sig_dsp_ScaledClockFrequency_Inputs {
    /**
     * @brief The clock pulses to measure.
     */
    float_array_ptr clock;

    /**
     * @brief The factor by which to multiply the clock's frequency.
     */
    float_array_ptr scale;
};

/**
 * @brief Measures the frequency of a clock and scales it.
 *
 * Both outputs are scaled.
 */
struct sig_dsp_ScaledClockFrequency {
    struct sig_Signal signal;
    struct sig_dsp_ScaledClockFrequency_Inputs inputs;
    struct sig_dsp_Clock_Parameters parameters;
    struct sig_dsp_ClockDetector_Outputs outputs;

    /**
     * @brief The detector, which writes to this Signal's outputs.
     */
    struct sig_dsp_ClockDetector clockDetector;
};

/**
 * @brief The specification of sig_dsp_ScaledClockFrequency.
 */
extern const struct sig_spec_Signal sig_dsp_ScaledClockFrequency_spec;

/**
 * @brief Creates a new ScaledClockFrequency Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_ScaledClockFrequency* sig_dsp_ScaledClockFrequency_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a ScaledClockFrequency Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_ScaledClockFrequency_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_dsp_ScaledClockFrequency_generate(void* signal);

/**
 * @brief Frees a ScaledClockFrequency Signal.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_ScaledClockFrequency_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ScaledClockFrequency* self);

static const struct sig_spec_Port sig_dsp_ScaledClockFrequency_inputs[] = {
    sig_spec_INPUT(sig_dsp_ScaledClockFrequency, clock, 0.0f),
    sig_spec_INPUT(sig_dsp_ScaledClockFrequency, scale, 1.0f),
    sig_spec_PARAMETER(sig_dsp_ScaledClockFrequency, threshold, 0.04f)
};

static const struct sig_spec_Port sig_dsp_ScaledClockFrequency_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ScaledClockFrequency, main),
    sig_spec_OUTPUT(sig_dsp_ScaledClockFrequency, bpm)
};

const struct sig_spec_Signal sig_dsp_ScaledClockFrequency_spec = {
    .name = "sig.dsp.scaledClockFrequency",
    .size = sizeof(struct sig_dsp_ScaledClockFrequency),
    .inputs = sig_dsp_ScaledClockFrequency_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ScaledClockFrequency_inputs),
    .outputs = sig_dsp_ScaledClockFrequency_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ScaledClockFrequency_outputs),
    .reset = sig_dsp_ScaledClockFrequency_reset,
    .generate = sig_dsp_ScaledClockFrequency_generate
};

struct sig_dsp_ScaledClockFrequency* sig_dsp_ScaledClockFrequency_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return (struct sig_dsp_ScaledClockFrequency*) sig_Signal_new(allocator,
        context, &sig_dsp_ScaledClockFrequency_spec, status);
}

void sig_dsp_ScaledClockFrequency_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_ScaledClockFrequency* self =
        (struct sig_dsp_ScaledClockFrequency*) signal;
    sig_Signal_init(&self->clockDetector, context, &sig_dsp_ClockDetector_spec,
        NULL);
}

void sig_dsp_ScaledClockFrequency_generate(void* signal) {
    struct sig_dsp_ScaledClockFrequency* self =
        (struct sig_dsp_ScaledClockFrequency*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;

    self->clockDetector.inputs.source = self->inputs.clock;
    self->clockDetector.parameters = self->parameters;
    self->clockDetector.outputs = self->outputs;
    sig_dsp_ClockDetector_generate(&self->clockDetector);

    const float* SIG_RESTRICT scale = FLOAT_ARRAY(self->inputs.scale);
    float* SIG_RESTRICT main = FLOAT_ARRAY(self->outputs.main);
    float* SIG_RESTRICT bpm = FLOAT_ARRAY(self->outputs.bpm);
    for (size_t i = 0; i < blockSize; i++) {
        main[i] *= scale[i];
        bpm[i] *= scale[i];
    }
}

void sig_dsp_ScaledClockFrequency_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ScaledClockFrequency* self) {
    sig_Signal_destroy(allocator, self);
}

#endif /* SIGNALETIC_SCALED_CLOCK_FREQUENCY_H */
