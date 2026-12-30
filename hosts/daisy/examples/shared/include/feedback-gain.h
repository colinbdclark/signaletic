#ifndef SIGNALETIC_FEEDBACK_GAIN_H
#define SIGNALETIC_FEEDBACK_GAIN_H

#include <libsignaletic.h>

struct sig_dsp_FeedbackGain_Inputs {
    /**
     * @brief The delay time of the feedback loop in seconds.
     */
    float_array_ptr delayTime;

    /**
     * @brief The 60 dB decay time in seconds.
     */
    float_array_ptr decayTime;
};

struct sig_dsp_FeedbackGain_Parameters {
    /**
     * @brief The maximum delay time, in seconds.
     */
    float maxDelayTime;

    /**
     * @brief The maximum feedback gain.
     */
    float maxGain;
};

/**
 * @brief Calculates the feedback gain required for the specified 60 dB decay
 * time.
 *
 * Both inputs are read once per block.
 */
struct sig_dsp_FeedbackGain {
    struct sig_dsp_Signal signal;
    struct sig_dsp_FeedbackGain_Inputs inputs;
    struct sig_dsp_FeedbackGain_Parameters parameters;
    struct sig_dsp_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_FeedbackGain.
 */
extern const struct sig_spec_Signal sig_dsp_FeedbackGain_spec;

/**
 * @brief Creates a FeedbackGain Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @return the new Signal
 */
struct sig_dsp_FeedbackGain* sig_dsp_FeedbackGain_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context);

/**
 * @brief Initialises a FeedbackGain Signal.
 *
 * @param signal the Signal to initialise
 * @param context the signal context
 */
void sig_dsp_FeedbackGain_init(void* signal, struct sig_SignalContext* context);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the FeedbackGain Signal
 */
void sig_dsp_FeedbackGain_generate(void* signal);

/**
 * @brief Frees a FeedbackGain Signal.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_FeedbackGain_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_FeedbackGain* self);

static const struct sig_spec_Port sig_dsp_FeedbackGain_inputs[] = {
    sig_spec_INPUT(sig_dsp_FeedbackGain, delayTime, 0.0f),
    sig_spec_INPUT(sig_dsp_FeedbackGain, decayTime, 0.0f),
    sig_spec_PARAMETER(sig_dsp_FeedbackGain, maxDelayTime, 1.0f),
    sig_spec_PARAMETER(sig_dsp_FeedbackGain, maxGain, 0.98f)
};

static const struct sig_spec_Port sig_dsp_FeedbackGain_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_FeedbackGain, main)
};

const struct sig_spec_Signal sig_dsp_FeedbackGain_spec = {
    .name = "sig.dsp.feedbackGain",
    .size = sizeof(struct sig_dsp_FeedbackGain),
    .inputs = sig_dsp_FeedbackGain_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_FeedbackGain_inputs),
    .outputs = sig_dsp_FeedbackGain_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_FeedbackGain_outputs),
    .init = sig_dsp_FeedbackGain_init,
    .generate = sig_dsp_FeedbackGain_generate
};

struct sig_dsp_FeedbackGain* sig_dsp_FeedbackGain_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_dsp_FeedbackGain*) sig_spec_newSignal(allocator,
        context, &sig_dsp_FeedbackGain_spec, NULL);
}

void sig_dsp_FeedbackGain_init(void* signal,
    struct sig_SignalContext* context) {
    sig_spec_initSignal(signal, context, &sig_dsp_FeedbackGain_spec);
}

void sig_dsp_FeedbackGain_generate(void* signal) {
    struct sig_dsp_FeedbackGain* self = (struct sig_dsp_FeedbackGain*) signal;

    float delayTime = sig_fminf(FLOAT_ARRAY(self->inputs.delayTime)[0],
        self->parameters.maxDelayTime);
    float gain = sig_DelayLine_calcFeedbackGain(delayTime,
        FLOAT_ARRAY(self->inputs.decayTime)[0]);

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize,
        sig_fminf(gain, self->parameters.maxGain));
}

void sig_dsp_FeedbackGain_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_FeedbackGain* self) {
    sig_spec_destroySignal(allocator, self);
}

#endif
