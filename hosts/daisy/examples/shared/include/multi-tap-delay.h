#ifndef SIGNALETIC_MULTI_TAP_DELAY_H
#define SIGNALETIC_MULTI_TAP_DELAY_H

#include <libsignaletic.h>

struct sig_dsp_MultiTapDelay_Inputs {
    float_array_ptr source;
    float_array_ptr timeScale;
};


// FIXME: Need multichannel inputs so these delay taps can be modulatable.
struct sig_dsp_MultiTapDelay {
    struct sig_Signal signal;
    struct sig_dsp_MultiTapDelay_Inputs inputs;
    struct sig_dsp_ScaleOffset_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;

    struct sig_DelayLine* delayLine;
    struct sig_Buffer* tapTimes;
    struct sig_Buffer* tapGains;
};

/**
 * @brief The specification of sig_dsp_MultiTapDelay.
 */
extern const struct sig_spec_Signal sig_dsp_MultiTapDelay_spec;

/**
 * @brief Creates a new MultiTapDelay.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_MultiTapDelay* sig_dsp_MultiTapDelay_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a MultiTapDelay.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_MultiTapDelay_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_dsp_MultiTapDelay_generate(void* signal);

/**
 * @brief Frees a MultiTapDelay.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_MultiTapDelay_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_MultiTapDelay* self);

static const struct sig_spec_Port sig_dsp_MultiTapDelay_inputs[] = {
    sig_spec_INPUT(sig_dsp_MultiTapDelay, source, 0.0f),
    sig_spec_INPUT(sig_dsp_MultiTapDelay, timeScale, 1.0f),
    sig_spec_PARAMETER(sig_dsp_MultiTapDelay, scale, 1.0f),
    sig_spec_PARAMETER(sig_dsp_MultiTapDelay, offset, 0.0f)
};

static const struct sig_spec_Port sig_dsp_MultiTapDelay_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_MultiTapDelay, main)
};

const struct sig_spec_Signal sig_dsp_MultiTapDelay_spec = {
    .name = "sig.dsp.multiTapDelay",
    .size = sizeof(struct sig_dsp_MultiTapDelay),
    .inputs = sig_dsp_MultiTapDelay_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_MultiTapDelay_inputs),
    .outputs = sig_dsp_MultiTapDelay_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_MultiTapDelay_outputs),
    .reset = sig_dsp_MultiTapDelay_reset,
    .generate = sig_dsp_MultiTapDelay_generate
};

struct sig_dsp_MultiTapDelay* sig_dsp_MultiTapDelay_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return (struct sig_dsp_MultiTapDelay*) sig_Signal_new(allocator, context,
        &sig_dsp_MultiTapDelay_spec, status);
}

void sig_dsp_MultiTapDelay_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_MultiTapDelay* self = (struct sig_dsp_MultiTapDelay*) signal;

    // TODO: Improve buffer management throughout Signaletic.
    if (self->delayLine == NULL) {
        self->delayLine = context->oneSampleDelayLine;
    }
    if (self->tapTimes == NULL) {
        self->tapTimes = context->emptyBuffer;
    }
    if (self->tapGains == NULL) {
        self->tapGains = context->emptyBuffer;
    }
}

void sig_dsp_MultiTapDelay_generate(void* signal) {
    struct sig_dsp_MultiTapDelay* self = (struct sig_dsp_MultiTapDelay*) signal;

    for (size_t i = 0; i < self->signal.audioSettings->blockSize; i++) {
        float source = FLOAT_ARRAY(self->inputs.source)[i];
        float timeScale = FLOAT_ARRAY(self->inputs.timeScale)[i];
        float tapSum = sig_DelayLine_linearReadAtTimes(
            self->delayLine,
            source,
            self->tapTimes->samples,
            self->tapGains->samples,
            self->tapTimes->length,
            self->signal.audioSettings->sampleRate,
            timeScale);

        FLOAT_ARRAY(self->outputs.main)[i] = tapSum * self->parameters.scale +
            self->parameters.offset;
        sig_DelayLine_write(self->delayLine, source);
    }
}

void sig_dsp_MultiTapDelay_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_MultiTapDelay* self) {
    // Don't destroy the delay line or the buffers; they're not owned.
    sig_Signal_destroy(allocator, self);
}

#endif
