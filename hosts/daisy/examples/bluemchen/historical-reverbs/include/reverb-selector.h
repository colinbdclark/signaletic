#ifndef SIGNALETIC_REVERB_SELECTOR_H
#define SIGNALETIC_REVERB_SELECTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"

// The proportion of a crossfade in which the current reverb's source fades in.
#define sig_dsp_ReverbSelector_SOURCE_FADE 0.1f

struct sig_dsp_ReverbSelector_Inputs {
    /**
     * @brief The source to reverberate.
     */
    float_array_ptr source;

    /**
     * @brief The index of the reverb to play.
     */
    float_array_ptr selection;
};

struct sig_dsp_ReverbSelector_Parameters {
    /**
     * @brief The duration of the crossfade between reverbs, in seconds.
     */
    float fadeTime;
};

struct sig_dsp_ReverbSelector_Outputs {
    /**
     * @brief The left channel.
     */
    float_array_ptr left;

    /**
     * @brief The right channel.
     */
    float_array_ptr right;

    /**
     * @brief The source of the current reverb during a crossfade.
     *
     * The source fades in to prevent a click in the reverb's echoes.
     */
    float_array_ptr fadedSource;
};

/**
 * @brief Plays one of several reverbs, crossfading between them when the
 * selection is changed.
 */
struct sig_dsp_ReverbSelector {
    struct sig_Signal signal;
    struct sig_dsp_ReverbSelector_Inputs inputs;
    struct sig_dsp_ReverbSelector_Parameters parameters;
    struct sig_dsp_ReverbSelector_Outputs outputs;

    /**
     * @brief The reverbs to select from.
     */
    struct sig_dsp_Reverb** reverbs;

    /**
     * @brief The number of reverbs.
     */
    size_t numReverbs;

    /**
     * @brief The reverb that is currently playing or fading in.
     */
    struct sig_dsp_Reverb* current;

    /**
     * @brief The reverb that is fading out.
     */
    struct sig_dsp_Reverb* previous;

    /**
     * @brief The number of samples since the current reverb was selected.
     *
     * It stops increasing at the end of the crossfade.
     */
    size_t fadePosition;
};

/**
 * @brief The specification of sig_dsp_ReverbSelector.
 */
extern const struct sig_spec_Signal sig_dsp_ReverbSelector_spec;

/**
 * @brief Creates a Reverb selector.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param reverbs the reverbs to select from
 * @param numReverbs the number of reverbs
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_ReverbSelector* sig_dsp_ReverbSelector_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_dsp_Reverb** reverbs, size_t numReverbs,
    struct sig_Status* status);

/**
 * @brief Prepares the reverbs.
 *
 * @param signal the selector
 * @param context the signal context
 * @param status the result. See sig_Signal_prepare().
 */
void sig_dsp_ReverbSelector_prepare(void* signal,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a Reverb selector.
 *
 * @param signal the selector
 * @param context the signal context
 */
void sig_dsp_ReverbSelector_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Sets the reverbs to select from, and plays the first one.
 *
 * Without any reverbs, the selector is silent.
 *
 * @param self the selector
 * @param reverbs the reverbs
 * @param numReverbs the number of reverbs
 */
void sig_dsp_ReverbSelector_setReverbs(struct sig_dsp_ReverbSelector* self,
    struct sig_dsp_Reverb** reverbs, size_t numReverbs);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the selector
 */
void sig_dsp_ReverbSelector_generate(void* signal);

/**
 * @brief Fades in the source, and writes it to fadedSource.
 *
 * @param self the selector
 * @param fadeLength the duration of the crossfade, in samples
 */
void sig_dsp_ReverbSelector_fadeSource(struct sig_dsp_ReverbSelector* self,
    size_t fadeLength);

/**
 * @brief Frees a Reverb selector, but not its reverbs.
 *
 * @param allocator the allocator used to create the selector
 * @param self the selector to free
 */
void sig_dsp_ReverbSelector_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ReverbSelector* self);

/**
 * @brief Clears all reverbs that are not playing.
 *
 * Call this from the main loop, not from the audio callback.
 *
 * @param self the selector
 * @param context the signal context
 */
void sig_dsp_ReverbSelector_clearStale(struct sig_dsp_ReverbSelector* self,
    struct sig_SignalContext* context);

static const struct sig_spec_Port sig_dsp_ReverbSelector_inputs[] = {
    sig_spec_INPUT(sig_dsp_ReverbSelector, source, 0.0f),
    sig_spec_INPUT(sig_dsp_ReverbSelector, selection, 0.0f),
    sig_spec_PARAMETER(sig_dsp_ReverbSelector, fadeTime, 0.25f)
};

static const struct sig_spec_Port sig_dsp_ReverbSelector_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_ReverbSelector, left),
    sig_spec_OUTPUT(sig_dsp_ReverbSelector, right),
    sig_spec_OUTPUT(sig_dsp_ReverbSelector, fadedSource)
};

const struct sig_spec_Signal sig_dsp_ReverbSelector_spec = {
    .name = "sig.dsp.reverbSelector",
    .size = sizeof(struct sig_dsp_ReverbSelector),
    .inputs = sig_dsp_ReverbSelector_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_ReverbSelector_inputs),
    .outputs = sig_dsp_ReverbSelector_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_ReverbSelector_outputs),
    .prepare = sig_dsp_ReverbSelector_prepare,
    .reset = sig_dsp_ReverbSelector_reset,
    .generate = sig_dsp_ReverbSelector_generate
};

struct sig_dsp_ReverbSelector* sig_dsp_ReverbSelector_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_dsp_Reverb** reverbs, size_t numReverbs,
    struct sig_Status* status) {
    struct sig_dsp_ReverbSelector* self = (struct sig_dsp_ReverbSelector*)
        sig_Signal_new(allocator, context, &sig_dsp_ReverbSelector_spec,
            status);
    if (self != NULL) {
        sig_dsp_ReverbSelector_setReverbs(self, reverbs, numReverbs);
    }

    return self;
}

void sig_dsp_ReverbSelector_prepare(void* signal,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_dsp_ReverbSelector* self =
        (struct sig_dsp_ReverbSelector*) signal;
    for (size_t i = 0; i < self->numReverbs; i++) {
        sig_Signal_prepare(self->reverbs[i], context, status);
    }
}

void sig_dsp_ReverbSelector_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_dsp_ReverbSelector* self =
        (struct sig_dsp_ReverbSelector*) signal;
    sig_dsp_ReverbSelector_setReverbs(self, self->reverbs, self->numReverbs);
}

void sig_dsp_ReverbSelector_setReverbs(struct sig_dsp_ReverbSelector* self,
    struct sig_dsp_Reverb** reverbs, size_t numReverbs) {
    self->reverbs = reverbs;
    self->numReverbs = numReverbs;
    self->current = numReverbs > 0 ? reverbs[0] : NULL;
    self->previous = self->current;
    self->fadePosition = 0;
}

void sig_dsp_ReverbSelector_fadeSource(struct sig_dsp_ReverbSelector* self,
    size_t fadeLength) {
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float sourceFadeLength = (float) fadeLength *
        sig_dsp_ReverbSelector_SOURCE_FADE;
    const size_t fadePosition = self->fadePosition;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    float* SIG_RESTRICT fadedSource = FLOAT_ARRAY(self->outputs.fadedSource);

    for (size_t i = 0; i < blockSize; i++) {
        float position = (float) (fadePosition + i + 1);
        fadedSource[i] = source[i] *
            sig_fminf(position / sourceFadeLength, 1.0f);
    }
}

void sig_dsp_ReverbSelector_generate(void* signal) {
    struct sig_dsp_ReverbSelector* self =
        (struct sig_dsp_ReverbSelector*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const size_t fadeLength = (size_t) roundf(self->parameters.fadeTime *
        self->signal.audioSettings->sampleRate);

    if (self->numReverbs == 0) {
        sig_Signal_silenceOutputs(self);
        return;
    }

    float selection = sig_clamp(FLOAT_ARRAY(self->inputs.selection)[0], 0.0f,
        (float) (self->numReverbs - 1));
    struct sig_dsp_Reverb* selected = self->reverbs[(size_t) selection];
    if (self->previous == self->current && selected != self->current &&
        !selected->isStale) {
        self->current = selected;
        self->fadePosition = 0;
    }

    struct sig_dsp_Reverb* current = self->current;
    struct sig_dsp_Reverb* previous = self->previous;
    current->inputs.source = previous == current ?
        self->inputs.source : self->outputs.fadedSource;
    previous->inputs.source = self->inputs.source;
    if (previous != current) {
        sig_dsp_ReverbSelector_fadeSource(self, fadeLength);
        previous->signal.generate(previous);
    }
    current->signal.generate(current);

    const float* SIG_RESTRICT currentLeft = FLOAT_ARRAY(current->outputs.left);
    const float* SIG_RESTRICT currentRight = FLOAT_ARRAY(
        current->outputs.right);
    const float* SIG_RESTRICT previousLeft = FLOAT_ARRAY(
        previous->outputs.left);
    const float* SIG_RESTRICT previousRight = FLOAT_ARRAY(
        previous->outputs.right);
    float* SIG_RESTRICT left = FLOAT_ARRAY(self->outputs.left);
    float* SIG_RESTRICT right = FLOAT_ARRAY(self->outputs.right);
    size_t fadePosition = self->fadePosition;

    for (size_t i = 0; i < blockSize; i++) {
        fadePosition += fadePosition < fadeLength ? 1 : 0;
        float fade = (float) fadePosition / (float) fadeLength;
        left[i] = previousLeft[i] + fade * (currentLeft[i] - previousLeft[i]);
        right[i] = previousRight[i] +
            fade * (currentRight[i] - previousRight[i]);
    }

    self->fadePosition = fadePosition;
    if (previous != current && fadePosition == fadeLength) {
        previous->isStale = true;
        self->previous = current;
    }
}

void sig_dsp_ReverbSelector_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_ReverbSelector* self) {
    sig_Signal_destroy(allocator, self);
}

void sig_dsp_ReverbSelector_clearStale(struct sig_dsp_ReverbSelector* self,
    struct sig_SignalContext* context) {
    for (size_t i = 0; i < self->numReverbs; i++) {
        struct sig_dsp_Reverb* reverb = self->reverbs[i];
        if (reverb->isStale) {
            sig_dsp_Reverb_reset(reverb, context);
        }
    }
}

#ifdef __cplusplus
}
#endif

#endif
