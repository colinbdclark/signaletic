#ifndef SIGNALETIC_REVERB_CONTROLS_H
#define SIGNALETIC_REVERB_CONTROLS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <libsignaletic.h>

struct sig_dsp_ReverbControls_Inputs {
    /**
     * @brief The number of steps the encoder was turned during this block.
     */
    float_array_ptr increment;

    /**
     * @brief Whether the encoder is pressed.
     */
    float_array_ptr button;
};

struct sig_dsp_ReverbControls_Parameters {
    /**
     * @brief The number of reverbs to choose from.
     */
    float numReverbs;

    /**
     * @brief The amount that the mix changes for each step of the encoder.
     */
    float mixStep;

    /**
     * @brief The time that smoothedOriginal takes to glide between 0 and 1, in
     * seconds.
     */
    float glideTime;
};

struct sig_dsp_ReverbControls_Outputs {
    /**
     * @brief The index of the selected reverb.
     */
    float_array_ptr selection;

    /**
     * @brief The dry/wet mix. 0 for dry, 1 for 100% wet.
     */
    float_array_ptr mix;

    /**
     * @brief Whether the reverb has its original settings.
     */
    float_array_ptr original;

    /**
     * @brief The original output, with a linear glide between 0 and 1.
     */
    float_array_ptr smoothedOriginal;
};

/**
 * @brief Controls a selection of reverbs using an encoder.
 *
 * Turning the encoder selects a reverb. Pressing and turning changes the mix.
 * Pressing without turning switches the original settings on or off.
 */
struct sig_dsp_ReverbControls {
    struct sig_Signal signal;
    struct sig_dsp_ReverbControls_Inputs inputs;
    struct sig_dsp_ReverbControls_Parameters parameters;
    struct sig_dsp_ReverbControls_Outputs outputs;

    /**
     * @brief The index of the selected reverb.
     */
    float selection;

    /**
     * @brief The dry/wet mix.
     */
    float mix;

    /**
     * @brief Whether the reverb has its original settings.
     */
    float original;

    /**
     * @brief The position of smoothedOriginal's glide, in samples from 0.
     */
    size_t glidePosition;

    /**
     * @brief Whether the encoder was pressed in the previous block.
     */
    bool wasPressed;

    /**
     * @brief Whether the encoder has turned since it was pressed.
     */
    bool hasTurned;
};

/**
 * @brief The specification of sig_dsp_ReverbControls.
 */
extern const struct sig_spec_Signal sig_dsp_ReverbControls_spec;

/**
 * @brief Creates a ReverbControls Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_ReverbControls* sig_dsp_ReverbControls_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a ReverbControls Signal.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_ReverbControls_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the ReverbControls Signal
 */
void sig_dsp_ReverbControls_generate(void* signal);

/**
 * @brief Frees a ReverbControls Signal.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_ReverbControls_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ReverbControls* self);

static const struct sig_spec_Port sig_dsp_ReverbControls_inputs[] = {
    sig_spec_INPUT(sig_dsp_ReverbControls, increment, 0.0f),
    sig_spec_INPUT(sig_dsp_ReverbControls, button, 0.0f),
    sig_spec_PARAMETER(sig_dsp_ReverbControls, numReverbs, 1.0f),
    sig_spec_PARAMETER(sig_dsp_ReverbControls, mixStep, 0.05f),
    sig_spec_PARAMETER(sig_dsp_ReverbControls, glideTime, 0.1f)
};

static const struct sig_spec_Port sig_dsp_ReverbControls_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ReverbControls, selection),
    sig_spec_OUTPUT(sig_dsp_ReverbControls, mix),
    sig_spec_OUTPUT(sig_dsp_ReverbControls, original),
    sig_spec_OUTPUT(sig_dsp_ReverbControls, smoothedOriginal)
};

const struct sig_spec_Signal sig_dsp_ReverbControls_spec = {
    .name = "sig.dsp.reverbControls",
    .size = sizeof(struct sig_dsp_ReverbControls),
    .inputs = sig_dsp_ReverbControls_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ReverbControls_inputs),
    .outputs = sig_dsp_ReverbControls_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ReverbControls_outputs),
    .reset = sig_dsp_ReverbControls_reset,
    .generate = sig_dsp_ReverbControls_generate
};

struct sig_dsp_ReverbControls* sig_dsp_ReverbControls_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return (struct sig_dsp_ReverbControls*) sig_Signal_new(allocator,
        context, &sig_dsp_ReverbControls_spec, status);
}

void sig_dsp_ReverbControls_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_ReverbControls* self =
        (struct sig_dsp_ReverbControls*) signal;

    self->selection = 0.0f;
    self->mix = 0.5f;
    self->original = 0.0f;
    self->glidePosition = 0;
    self->wasPressed = false;
    self->hasTurned = false;
}

void sig_dsp_ReverbControls_generate(void* signal) {
    struct sig_dsp_ReverbControls* self =
        (struct sig_dsp_ReverbControls*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float increment = FLOAT_ARRAY(self->inputs.increment)[0];
    const bool isPressed = FLOAT_ARRAY(self->inputs.button)[0] > 0.0f;

    if (isPressed) {
        self->mix = sig_clamp(self->mix + increment * self->parameters.mixStep,
            0.0f, 1.0f);
        self->hasTurned = self->hasTurned || increment != 0.0f;
    } else {
        self->selection = sig_flooredfmodf(self->selection + increment,
            self->parameters.numReverbs);
        if (self->wasPressed && !self->hasTurned) {
            self->original = 1.0f - self->original;
        }
        self->hasTurned = false;
    }
    self->wasPressed = isPressed;

    sig_fillWithValue(self->outputs.selection, blockSize, self->selection);
    sig_fillWithValue(self->outputs.mix, blockSize, self->mix);
    sig_fillWithValue(self->outputs.original, blockSize, self->original);

    const size_t glideLength = (size_t) roundf(self->parameters.glideTime *
        self->signal.audioSettings->sampleRate);
    const bool isOriginal = self->original > 0.0f;
    size_t glidePosition = self->glidePosition;
    float* SIG_RESTRICT smoothedOriginal = FLOAT_ARRAY(
        self->outputs.smoothedOriginal);
    for (size_t i = 0; i < blockSize; i++) {
        if (isOriginal && glidePosition < glideLength) {
            glidePosition++;
        } else if (!isOriginal && glidePosition > 0) {
            glidePosition--;
        }
        smoothedOriginal[i] = (float) glidePosition / (float) glideLength;
    }
    self->glidePosition = glidePosition;
}

void sig_dsp_ReverbControls_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ReverbControls* self) {
    sig_Signal_destroy(allocator, self);
}

#ifdef __cplusplus
}
#endif

#endif
