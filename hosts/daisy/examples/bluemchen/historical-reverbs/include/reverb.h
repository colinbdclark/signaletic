#ifndef SIGNALETIC_REVERB_H
#define SIGNALETIC_REVERB_H

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <libsignaletic.h>
#include "../../../shared/include/feedback-gain.h"
#include "equal-loudness.h"

#define sig_dsp_Reverb_MAX_SIZE 10.0f
#define sig_dsp_Reverb_MAX_GAIN 0.99f
#define sig_dsp_Reverb_MAX_SIGNALS 48
#define sig_dsp_Reverb_MAX_DELAY_LINES 10
#define sig_dsp_Reverb_MAX_COMBS 6

struct sig_dsp_Reverb_Inputs {
    /**
     * @brief The source to reverberate.
     */
    float_array_ptr source;

    /**
     * @brief The scale of the delay times, where 1 is the original size.
     *
     * The maximum is sig_dsp_Reverb_MAX_SIZE.
     */
    float_array_ptr size;

    /**
     * @brief The scale of the decay time, where 1 is the original decay time.
     */
    float_array_ptr decay;

    /**
     * @brief The level of the source in the output, from 0 for none to 1 for
     * its original level.
     *
     * This affects only reverbs that were designed to output the source.
     */
    float_array_ptr sourceLevel;
};

struct sig_dsp_Reverb_Parameters {
    /**
     * @brief The gain of the reverb's outputs.
     */
    float level;
};

struct sig_dsp_Reverb_Outputs {
    /**
     * @brief The left channel, after the level is applied.
     */
    float_array_ptr left;

    /**
     * @brief The right channel, after the level is applied.
     */
    float_array_ptr right;

    /**
     * @brief The feedback gain or decay time that the decay input produces.
     *
     * A decay time is in seconds.
     */
    float_array_ptr decayValue;

    /**
     * @brief A copy of the source input.
     *
     * The reverb's Signals read the copies of its inputs because the Signals
     * are connected before the inputs are.
     */
    float_array_ptr source;

    /**
     * @brief A copy of the size input.
     */
    float_array_ptr size;

    /**
     * @brief A copy of the decay input.
     */
    float_array_ptr decay;

    /**
     * @brief A copy of the sourceLevel input.
     */
    float_array_ptr sourceLevel;
};

/**
 * @brief A reverb composed from a list of other Signals.
 */
struct sig_dsp_Reverb {
    struct sig_Signal signal;
    struct sig_dsp_Reverb_Inputs inputs;
    struct sig_dsp_Reverb_Parameters parameters;
    struct sig_dsp_Reverb_Outputs outputs;

    /**
     * @brief Whether the reverb has stopped playing and needs to be cleared.
     */
    volatile bool isStale;

    /**
     * @brief The left channel, before the level is applied.
     */
    float_array_ptr left;

    /**
     * @brief The right channel, before the level is applied.
     */
    float_array_ptr right;

    /**
     * @brief The Signal output to copy to the decayValue output.
     */
    float_array_ptr decayValue;

    struct sig_List signals;
    void* signalStorage[sig_dsp_Reverb_MAX_SIGNALS];

    struct sig_List delayLines;
    void* delayLineStorage[sig_dsp_Reverb_MAX_DELAY_LINES];

    struct sig_List combs;
    void* combStorage[sig_dsp_Reverb_MAX_COMBS];
};

/**
 * @brief Creates a reverb.
 */
typedef struct sig_dsp_Reverb* (*sig_dsp_Reverb_newFn)(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief The specification of sig_dsp_Reverb.
 */
extern const struct sig_spec_Signal sig_dsp_Reverb_spec;

/**
 * @brief Creates a reverb.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @return the new reverb, or NULL if an allocation fails
 */
struct sig_dsp_Reverb* sig_dsp_Reverb_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context);

/**
 * @brief Initialises a reverb.
 *
 * @param signal the reverb to initialise
 * @param context the signal context
 */
void sig_dsp_Reverb_init(void* signal, struct sig_SignalContext* context);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the reverb
 */
void sig_dsp_Reverb_generate(void* signal);

/**
 * @brief Silences a reverb's delay lines and filters.
 *
 * Don't call this from the audio callback because the delay lines take a long
 * time to clear.
 *
 * @param self the reverb
 */
void sig_dsp_Reverb_clear(struct sig_dsp_Reverb* self);

static const struct sig_spec_Port sig_dsp_Reverb_inputs[] = {
    sig_spec_INPUT(sig_dsp_Reverb, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Reverb, size, 1.0f),
    sig_spec_INPUT(sig_dsp_Reverb, decay, 1.0f),
    sig_spec_INPUT(sig_dsp_Reverb, sourceLevel, 0.0f),
    sig_spec_PARAMETER(sig_dsp_Reverb, level, 1.0f)
};

static const struct sig_spec_Port sig_dsp_Reverb_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Reverb, left),
    sig_spec_OUTPUT(sig_dsp_Reverb, right),
    sig_spec_OUTPUT(sig_dsp_Reverb, decayValue),
    sig_spec_OUTPUT(sig_dsp_Reverb, source),
    sig_spec_OUTPUT(sig_dsp_Reverb, size),
    sig_spec_OUTPUT(sig_dsp_Reverb, decay),
    sig_spec_OUTPUT(sig_dsp_Reverb, sourceLevel)
};

const struct sig_spec_Signal sig_dsp_Reverb_spec = {
    .name = "sig.dsp.reverb",
    .size = sizeof(struct sig_dsp_Reverb),
    .inputs = sig_dsp_Reverb_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Reverb_inputs),
    .outputs = sig_dsp_Reverb_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Reverb_outputs),
    .init = sig_dsp_Reverb_init,
    .generate = sig_dsp_Reverb_generate
};

struct sig_dsp_Reverb* sig_dsp_Reverb_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context) {
    return (struct sig_dsp_Reverb*) sig_Signal_new(allocator, context,
        &sig_dsp_Reverb_spec, NULL);
}

void sig_dsp_Reverb_init(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_Reverb* self = (struct sig_dsp_Reverb*) signal;
    sig_Signal_init(self, context, &sig_dsp_Reverb_spec);

    self->isStale = false;
    self->left = self->outputs.source;
    self->right = self->outputs.source;
    self->decayValue = self->outputs.decay;

    sig_List_init(&self->signals, self->signalStorage,
        sig_dsp_Reverb_MAX_SIGNALS);
    sig_List_init(&self->delayLines, self->delayLineStorage,
        sig_dsp_Reverb_MAX_DELAY_LINES);
    sig_List_init(&self->combs, self->combStorage, sig_dsp_Reverb_MAX_COMBS);
}

void sig_dsp_Reverb_generate(void* signal) {
    struct sig_dsp_Reverb* self = (struct sig_dsp_Reverb*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float level = self->parameters.level;

    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT size = FLOAT_ARRAY(self->inputs.size);
    const float* SIG_RESTRICT decay = FLOAT_ARRAY(self->inputs.decay);
    const float* SIG_RESTRICT sourceLevel = FLOAT_ARRAY(
        self->inputs.sourceLevel);
    float* SIG_RESTRICT sourceOut = FLOAT_ARRAY(self->outputs.source);
    float* SIG_RESTRICT sizeOut = FLOAT_ARRAY(self->outputs.size);
    float* SIG_RESTRICT decayOut = FLOAT_ARRAY(self->outputs.decay);
    float* SIG_RESTRICT sourceLevelOut = FLOAT_ARRAY(
        self->outputs.sourceLevel);
    for (size_t i = 0; i < blockSize; i++) {
        sourceOut[i] = source[i];
        sizeOut[i] = size[i];
        decayOut[i] = decay[i];
        sourceLevelOut[i] = sourceLevel[i];
    }

    sig_evaluateSignals(&self->signals);

    const float* SIG_RESTRICT left = FLOAT_ARRAY(self->left);
    const float* SIG_RESTRICT right = FLOAT_ARRAY(self->right);
    float* SIG_RESTRICT leftOut = FLOAT_ARRAY(self->outputs.left);
    float* SIG_RESTRICT rightOut = FLOAT_ARRAY(self->outputs.right);
    const float* SIG_RESTRICT decayValue = FLOAT_ARRAY(self->decayValue);
    float* SIG_RESTRICT decayValueOut = FLOAT_ARRAY(self->outputs.decayValue);
    for (size_t i = 0; i < blockSize; i++) {
        leftOut[i] = left[i] * level;
        rightOut[i] = right[i] * level;
        decayValueOut[i] = decayValue[i];
    }
}

void sig_dsp_Reverb_clear(struct sig_dsp_Reverb* self) {
    for (size_t i = 0; i < self->delayLines.length; i++) {
        struct sig_DelayLine* delayLine = (struct sig_DelayLine*)
            self->delayLines.items[i];
        sig_fillWithSilence(delayLine->buffer->samples,
            delayLine->buffer->length);
    }

    for (size_t i = 0; i < self->combs.length; i++) {
        struct sig_dsp_Comb* comb = (struct sig_dsp_Comb*)
            self->combs.items[i];
        comb->previousSample = 0.0f;
    }
}

/**
 * @brief Builds a reverb from component Signals.
 */
struct sig_ReverbBuilder {
    /**
     * @brief The reverb to add Signals to.
     */
    struct sig_dsp_Reverb* reverb;

    /**
     * @brief The allocator for the reverb and its Signals.
     */
    struct sig_Allocator* allocator;

    /**
     * @brief The allocator for the delay lines.
     */
    struct sig_Allocator* delayLineAllocator;

    /**
     * @brief The signal context.
     */
    struct sig_SignalContext* context;

    /**
     * @brief The result of building the reverb.
     */
    struct sig_Status* status;
};

/**
 * @brief Binds an input or parameter of a Signal to an output or a value.
 */
struct sig_ReverbBinding {
    /**
     * @brief The name of the input or parameter.
     */
    const char* name;

    /**
     * @brief The output read by the input, or NULL to use the value.
     */
    float_array_ptr source;

    /**
     * @brief The value of the input or parameter if it has no source.
     */
    float value;
};

/**
 * @brief The number of bindings in an array.
 *
 * @param bindings an array of sig_ReverbBinding structs
 * @return the number of bindings
 */
#define sig_NUM_BINDINGS(bindings) \
    (sizeof(bindings) / sizeof(struct sig_ReverbBinding))

/**
 * @brief Initialises a reverb builder.
 *
 * @param self the builder
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. A later success doesn't replace an error.
 *  SIG_ERROR_EXCEEDS_CAPACITY if the reverb has too many Signals, delay lines,
 *  or combs. SIG_ERROR_NAME_NOT_FOUND if a binding's name isn't in the Signal's
 *  specification. SIG_ERROR_INVALID_ARGUMENT if a parameter is bound to an
 *  output.
 */
void sig_ReverbBuilder_init(struct sig_ReverbBuilder* self,
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Reports a result, unless an error has already been reported.
 *
 * @param self the builder
 * @param result the result
 */
void sig_ReverbBuilder_reportResult(struct sig_ReverbBuilder* self,
    enum sig_Result result);

/**
 * @brief Appends an item to one of the reverb's lists.
 *
 * @param self the builder
 * @param list the list
 * @param item the item to append
 */
void sig_ReverbBuilder_append(struct sig_ReverbBuilder* self,
    struct sig_List* list, void* item);

/**
 * @brief Binds an input or parameter of a Signal.
 *
 * @param self the builder
 * @param signal the Signal, which must have a specification
 * @param binding the binding
 */
void sig_ReverbBuilder_bind(struct sig_ReverbBuilder* self, void* signal,
    const struct sig_ReverbBinding* binding);

/**
 * @brief Adds a Signal of any type that has a specification.
 *
 * An input or parameter without a binding has its default value.
 *
 * @param self the builder
 * @param spec the specification of the Signal's type
 * @param bindings the bindings of the Signal's inputs and parameters
 * @param numBindings the number of bindings
 * @return the new Signal
 */
void* sig_ReverbBuilder_addSignal(struct sig_ReverbBuilder* self,
    const struct sig_spec_Signal* spec,
    const struct sig_ReverbBinding* bindings, size_t numBindings);

/**
 * @brief Adds a Signal of any type that has a specification and returns its
 * first output.
 *
 * @param self the builder
 * @param spec the specification of the Signal's type
 * @param bindings the bindings of the Signal's inputs and parameters
 * @param numBindings the number of bindings
 * @return the first output of the new Signal
 */
float_array_ptr sig_ReverbBuilder_add(struct sig_ReverbBuilder* self,
    const struct sig_spec_Signal* spec,
    const struct sig_ReverbBinding* bindings, size_t numBindings);

/**
 * @brief Adds a constant value.
 *
 * @param self the builder
 * @param value the value
 * @return the constant's output
 */
float_array_ptr sig_ReverbBuilder_addConstant(struct sig_ReverbBuilder* self,
    float value);

/**
 * @brief Adds a binary operator.
 *
 * @param self the builder
 * @param spec the specification of the operator's type
 * @param left the left operand
 * @param right the right operand
 * @return the operator's output
 */
float_array_ptr sig_ReverbBuilder_addBinaryOp(struct sig_ReverbBuilder* self,
    const struct sig_spec_Signal* spec, float_array_ptr left,
    float_array_ptr right);

/**
 * @brief Adds a scale/offset Signal.
 *
 * @param self the builder
 * @param source the output to scale
 * @param scale the amount to multiply by
 * @param offset the amount to add after scaling
 * @return the scaled output
 */
float_array_ptr sig_ReverbBuilder_addScaleOffset(
    struct sig_ReverbBuilder* self, float_array_ptr source, float scale,
    float offset);

/**
 * @brief Adds a delay time that will be scaled by the reverb's size.
 *
 * The original delay time is rounded to a whole number of samples so that a
 * reverb at its original size doesn't interpolate its delays. Interpolation
 * in a feedback loop shortens the decay of high frequencies.
 *
 * @param self the builder
 * @param delayTime the original delay time, in seconds
 * @param size the scale of the delay time
 * @return the scaled delay time, in seconds
 */
float_array_ptr sig_ReverbBuilder_addDelayTime(struct sig_ReverbBuilder* self,
    float delayTime, float_array_ptr size);

/**
 * @brief Adds a delay line.
 *
 * @param self the builder
 * @param delayTime the longest delay time, in seconds
 * @return the delay line
 */
struct sig_DelayLine* sig_ReverbBuilder_addDelayLine(
    struct sig_ReverbBuilder* self, float delayTime);

/**
 * @brief Adds a delay.
 *
 * @param self the builder
 * @param source the output to delay
 * @param delayTime the original delay time, in seconds
 * @param size the scale of the delay time
 * @return the delayed output
 */
float_array_ptr sig_ReverbBuilder_addDelay(struct sig_ReverbBuilder* self,
    float_array_ptr source, float delayTime, float_array_ptr size);

/**
 * @brief Adds the feedback gain required for a 60 dB decay time.
 *
 * @param self the builder
 * @param delayTime the delay time of the feedback loop, in seconds
 * @param decayTime the decay time, in seconds
 * @return the gain
 */
float_array_ptr sig_ReverbBuilder_addFeedbackGain(
    struct sig_ReverbBuilder* self, float_array_ptr delayTime,
    float_array_ptr decayTime);

/**
 * @brief Adds a feedback gain that is controlled by the reverb's decay input.
 *
 * The gain is originalGain ^ (size / decay). Doubling the decay input doubles
 * the decay time. The size doesn't affect the decay time.
 *
 * @param self the builder
 * @param originalGain the gain when size and decay are 1
 * @param size the scale of the feedback loop's delay time
 * @return the gain
 */
float_array_ptr sig_ReverbBuilder_addDecayGain(struct sig_ReverbBuilder* self,
    float originalGain, float_array_ptr size);

/**
 * @brief Adds a scale that makes feedback loops equally loud at any gain.
 *
 * @param self the builder
 * @param source the source of the feedback loops
 * @param gain the gain of the feedback loops
 * @param originalGain the gain to match the loudness of
 * @return the scaled source
 */
float_array_ptr sig_ReverbBuilder_addEqualLoudness(
    struct sig_ReverbBuilder* self, float_array_ptr source,
    float_array_ptr gain, float originalGain);

/**
 * @brief Adds an allpass filter.
 *
 * @param self the builder
 * @param source the output to filter
 * @param delayTime the original delay time, in seconds
 * @param size the scale of the delay time
 * @param gain the filter's gain
 * @return the filtered output
 */
float_array_ptr sig_ReverbBuilder_addAllpass(struct sig_ReverbBuilder* self,
    float_array_ptr source, float delayTime, float_array_ptr size,
    float_array_ptr gain);

/**
 * @brief Adds a comb filter with a low-pass filter in its feedback loop.
 *
 * The low-pass filter adds a short delay to the loop. The comb's delay time is
 * adjusted for it so that halving the size raises the pitch by an octave.
 *
 * @param self the builder
 * @param source the output to filter
 * @param delayTime the original delay time, in seconds
 * @param size the scale of the delay time
 * @param gain the feedback gain
 * @param lpfCoefficient the coefficient of the low-pass filter
 * @return the filtered output
 */
float_array_ptr sig_ReverbBuilder_addComb(struct sig_ReverbBuilder* self,
    float_array_ptr source, float delayTime, float_array_ptr size,
    float_array_ptr gain, float lpfCoefficient);

/**
 * @brief Adds a comb filter with a 60 dB decay time.
 *
 * @param self the builder
 * @param source the output to filter
 * @param delayTime the original delay time, in seconds
 * @param size the scale of the delay time
 * @param decayTime the decay time, in seconds
 * @param lpfCoefficient the coefficient of the low-pass filter
 * @return the filtered output
 */
float_array_ptr sig_ReverbBuilder_addDecayingComb(
    struct sig_ReverbBuilder* self, float_array_ptr source, float delayTime,
    float_array_ptr size, float_array_ptr decayTime, float lpfCoefficient);

void sig_ReverbBuilder_init(struct sig_ReverbBuilder* self,
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    self->reverb = sig_dsp_Reverb_new(allocator, context);
    self->allocator = allocator;
    self->delayLineAllocator = delayLineAllocator;
    self->context = context;
    self->status = status;
}

void sig_ReverbBuilder_reportResult(struct sig_ReverbBuilder* self,
    enum sig_Result result) {
    if (self->status->result <= SIG_RESULT_SUCCESS) {
        sig_Status_reportResult(self->status, result);
    }
}

void sig_ReverbBuilder_append(struct sig_ReverbBuilder* self,
    struct sig_List* list, void* item) {
    struct sig_Status status;
    sig_Status_init(&status);
    sig_List_append(list, item, &status);
    sig_ReverbBuilder_reportResult(self, status.result);
}

void sig_ReverbBuilder_bind(struct sig_ReverbBuilder* self, void* signal,
    const struct sig_ReverbBinding* binding) {
    const struct sig_spec_Signal* spec =
        ((struct sig_Signal*) signal)->spec;

    for (size_t i = 0; i < spec->numInputs; i++) {
        const struct sig_spec_Port* port = &spec->inputs[i];
        if (strcmp(port->name, binding->name) != 0) {
            continue;
        }

        char* member = (char*) signal + port->offset;
        if (port->rate == SIG_SPEC_PORT_RATE_AUDIO) {
            *(float_array_ptr*) member = binding->source != NULL ?
                binding->source :
                sig_ReverbBuilder_addConstant(self, binding->value);
        } else if (binding->source == NULL) {
            *(float*) member = binding->value;
        } else {
            sig_ReverbBuilder_reportResult(self, SIG_ERROR_INVALID_ARGUMENT);
        }

        return;
    }

    sig_ReverbBuilder_reportResult(self, SIG_ERROR_NAME_NOT_FOUND);
}

void* sig_ReverbBuilder_addSignal(struct sig_ReverbBuilder* self,
    const struct sig_spec_Signal* spec,
    const struct sig_ReverbBinding* bindings, size_t numBindings) {
    void* signal = sig_Signal_new(self->allocator, self->context, spec,
        NULL);
    for (size_t i = 0; i < numBindings; i++) {
        sig_ReverbBuilder_bind(self, signal, &bindings[i]);
    }
    sig_ReverbBuilder_append(self, &self->reverb->signals, signal);

    return signal;
}

float_array_ptr sig_ReverbBuilder_add(struct sig_ReverbBuilder* self,
    const struct sig_spec_Signal* spec,
    const struct sig_ReverbBinding* bindings, size_t numBindings) {
    void* signal = sig_ReverbBuilder_addSignal(self, spec, bindings,
        numBindings);

    return *(float_array_ptr*) ((char*) signal + spec->outputs[0].offset);
}

float_array_ptr sig_ReverbBuilder_addConstant(struct sig_ReverbBuilder* self,
    float value) {
    // The value never changes, so it isn't in the list of Signals to evaluate.
    return sig_dsp_ConstantValue_new(self->allocator, self->context,
        value)->outputs.main;
}

float_array_ptr sig_ReverbBuilder_addBinaryOp(struct sig_ReverbBuilder* self,
    const struct sig_spec_Signal* spec, float_array_ptr left,
    float_array_ptr right) {
    const struct sig_ReverbBinding bindings[] = {
        {"left", left},
        {"right", right}
    };

    return sig_ReverbBuilder_add(self, spec, bindings,
        sig_NUM_BINDINGS(bindings));
}

float_array_ptr sig_ReverbBuilder_addScaleOffset(
    struct sig_ReverbBuilder* self, float_array_ptr source, float scale,
    float offset) {
    const struct sig_ReverbBinding bindings[] = {
        {"source", source},
        {"scale", NULL, scale},
        {"offset", NULL, offset}
    };

    return sig_ReverbBuilder_add(self, &sig_dsp_ScaleOffset_spec, bindings,
        sig_NUM_BINDINGS(bindings));
}

float_array_ptr sig_ReverbBuilder_addDelayTime(struct sig_ReverbBuilder* self,
    float delayTime, float_array_ptr size) {
    float sampleRate = self->context->audioSettings->sampleRate;

    return sig_ReverbBuilder_addScaleOffset(self, size,
        roundf(delayTime * sampleRate) / sampleRate, 0.0f);
}

struct sig_DelayLine* sig_ReverbBuilder_addDelayLine(
    struct sig_ReverbBuilder* self, float delayTime) {
    float sampleRate = self->context->audioSettings->sampleRate;
    // Rounding can lengthen a delay by up to half a sample at its original
    // size, and interpolation reads two samples past the delay.
    size_t length = (size_t) (delayTime * sampleRate) +
        (size_t) (sig_dsp_Reverb_MAX_SIZE * 0.5f) + 3;
    struct sig_DelayLine* delayLine = sig_DelayLine_new(
        self->delayLineAllocator, length);
    sig_ReverbBuilder_append(self, &self->reverb->delayLines, delayLine);

    return delayLine;
}

float_array_ptr sig_ReverbBuilder_addDelay(struct sig_ReverbBuilder* self,
    float_array_ptr source, float delayTime, float_array_ptr size) {
    const struct sig_ReverbBinding bindings[] = {
        {"source", source},
        {"delayTime", sig_ReverbBuilder_addDelayTime(self, delayTime, size)}
    };
    struct sig_dsp_Delay* delay = (struct sig_dsp_Delay*)
        sig_ReverbBuilder_addSignal(self, &sig_dsp_Delay_spec, bindings,
            sig_NUM_BINDINGS(bindings));
    delay->delayLine = sig_ReverbBuilder_addDelayLine(self,
        delayTime * sig_dsp_Reverb_MAX_SIZE);

    return delay->outputs.main;
}

float_array_ptr sig_ReverbBuilder_addFeedbackGain(
    struct sig_ReverbBuilder* self, float_array_ptr delayTime,
    float_array_ptr decayTime) {
    const struct sig_ReverbBinding bindings[] = {
        {"delayTime", delayTime},
        {"decayTime", decayTime},
        {"maxDelayTime", NULL, sig_dsp_Reverb_MAX_SIZE},
        {"maxGain", NULL, sig_dsp_Reverb_MAX_GAIN}
    };

    return sig_ReverbBuilder_add(self, &sig_dsp_FeedbackGain_spec, bindings,
        sig_NUM_BINDINGS(bindings));
}

float_array_ptr sig_ReverbBuilder_addDecayGain(struct sig_ReverbBuilder* self,
    float originalGain, float_array_ptr size) {
    // The gain depends only on the ratio of the delay time to the decay time.
    // The size is used as the delay time, so this is the decay time of a loop
    // with a delay of 1 second.
    float originalDecayTime = sig_LOG0_001 / logf(originalGain);
    float_array_ptr decayTime = sig_ReverbBuilder_addScaleOffset(self,
        self->reverb->outputs.decay, originalDecayTime, 0.0f);

    return sig_ReverbBuilder_addFeedbackGain(self, size, decayTime);
}

float_array_ptr sig_ReverbBuilder_addEqualLoudness(
    struct sig_ReverbBuilder* self, float_array_ptr source,
    float_array_ptr gain, float originalGain) {
    const struct sig_ReverbBinding bindings[] = {
        {"source", source},
        {"gain", gain},
        {"originalGain", NULL, originalGain}
    };

    return sig_ReverbBuilder_add(self, &sig_dsp_EqualLoudness_spec, bindings,
        sig_NUM_BINDINGS(bindings));
}

float_array_ptr sig_ReverbBuilder_addAllpass(struct sig_ReverbBuilder* self,
    float_array_ptr source, float delayTime, float_array_ptr size,
    float_array_ptr gain) {
    const struct sig_ReverbBinding bindings[] = {
        {"source", source},
        {"delayTime", sig_ReverbBuilder_addDelayTime(self, delayTime, size)},
        {"g", gain}
    };
    struct sig_dsp_Allpass* allpass = (struct sig_dsp_Allpass*)
        sig_ReverbBuilder_addSignal(self, &sig_dsp_Allpass_spec, bindings,
            sig_NUM_BINDINGS(bindings));
    allpass->delayLine = sig_ReverbBuilder_addDelayLine(self,
        delayTime * sig_dsp_Reverb_MAX_SIZE);

    return allpass->outputs.main;
}

float_array_ptr sig_ReverbBuilder_addComb(struct sig_ReverbBuilder* self,
    float_array_ptr source, float delayTime, float_array_ptr size,
    float_array_ptr gain, float lpfCoefficient) {
    float sampleRate = self->context->audioSettings->sampleRate;
    float lpfDelayTime = lpfCoefficient / (1.0f - lpfCoefficient) / sampleRate;
    float loopTime = roundf(delayTime * sampleRate) / sampleRate +
        lpfDelayTime;
    float_array_ptr combDelayTime = sig_ReverbBuilder_addScaleOffset(self,
        size, loopTime, -lpfDelayTime);

    const struct sig_ReverbBinding bindings[] = {
        {"source", source},
        {"delayTime", combDelayTime},
        {"feedbackGain", gain},
        {"lpfCoefficient", NULL, lpfCoefficient}
    };
    struct sig_dsp_Comb* comb = (struct sig_dsp_Comb*)
        sig_ReverbBuilder_addSignal(self, &sig_dsp_Comb_spec, bindings,
            sig_NUM_BINDINGS(bindings));
    comb->delayLine = sig_ReverbBuilder_addDelayLine(self,
        (delayTime + lpfDelayTime) * sig_dsp_Reverb_MAX_SIZE);
    sig_ReverbBuilder_append(self, &self->reverb->combs, comb);

    return comb->outputs.main;
}

float_array_ptr sig_ReverbBuilder_addDecayingComb(
    struct sig_ReverbBuilder* self, float_array_ptr source, float delayTime,
    float_array_ptr size, float_array_ptr decayTime, float lpfCoefficient) {
    float_array_ptr scaledDelayTime = sig_ReverbBuilder_addDelayTime(self,
        delayTime, size);
    float_array_ptr gain = sig_ReverbBuilder_addFeedbackGain(self,
        scaledDelayTime, decayTime);

    return sig_ReverbBuilder_addComb(self, source, delayTime, size, gain,
        lpfCoefficient);
}

#ifdef __cplusplus
}
#endif

#endif
