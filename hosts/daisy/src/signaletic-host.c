#include "../include/signaletic-host.h"

static struct sig_host_HardwareInterface* sig_host_globalHardwareInterface;

void sig_host_registerGlobalHardwareInterface(
    struct sig_host_HardwareInterface* hardware) {
    sig_host_globalHardwareInterface = hardware;
}

struct sig_host_HardwareInterface* sig_host_getGlobalHardwareInterface() {
    return sig_host_globalHardwareInterface;
}

void sig_host_noOpAudioEventCallback(size_t size,
    struct sig_host_HardwareInterface* hardware) {};

struct sig_host_HardwareInterface sig_host_emptyHardwareInterface = {0};

bool sig_host_isInRange(float index, size_t length) {
    return index >= 0.0f && index < (float) length;
}

float sig_host_readControl(const float* values, size_t numValues,
    float control) {
    return sig_host_isInRange(control, numValues) ?
        values[(size_t) control] : 0.0f;
}

void sig_host_writeControl(float* values, size_t numValues, float control,
    float value) {
    if (sig_host_isInRange(control, numValues)) {
        values[(size_t) control] = value;
    }
}

static const struct sig_spec_Port sig_host_GateIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_GateIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_GateIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_GateIn, control, 0.0f)
};

static const struct sig_spec_Port sig_host_GateIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_GateIn, main)
};

const struct sig_spec_Signal sig_host_GateIn_spec = {
    .name = "sig.host.gateIn",
    .size = sizeof(struct sig_host_GateIn),
    .inputs = sig_host_GateIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_GateIn_inputs),
    .outputs = sig_host_GateIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_GateIn_outputs),
    .init = sig_host_GateIn_init,
    .generate = sig_host_GateIn_generate
};

struct sig_host_GateIn* sig_host_GateIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_GateIn*) sig_Signal_new(allocator, context,
        &sig_host_GateIn_spec, NULL);
}

void sig_host_GateIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_GateIn* self = (struct sig_host_GateIn*) signal;
    sig_Signal_init(self, context, &sig_host_GateIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_GateIn_generate(void* signal) {
    struct sig_host_GateIn* self = (struct sig_host_GateIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float scale = self->parameters.scale;
    const float offset = self->parameters.offset;
    const float control = self->parameters.control;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const bool hasBlock = hardware->gateInputBlocks != NULL &&
        sig_host_isInRange(control, hardware->numGateInputs);
    const float* SIG_RESTRICT gateBlock = hasBlock ?
        hardware->gateInputBlocks[(size_t) control] : NULL;

    if (gateBlock != NULL) {
        for (size_t i = 0; i < blockSize; i++) {
            out[i] = gateBlock[i] * scale + offset;
        }
    } else {
        const float value = sig_host_readControl(hardware->gateInputs,
            hardware->numGateInputs, control);
        sig_fillWithValue(out, blockSize, value * scale + offset);
    }
}

void sig_host_GateIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_GateIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_GateOut_inputs[] = {
    sig_spec_INPUT(sig_host_GateOut, source, 0.0f),
    sig_spec_PARAMETER(sig_host_GateOut, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_GateOut, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_GateOut, control, 0.0f)
};

static const struct sig_spec_Port sig_host_GateOut_outputs[] = {
    sig_spec_OUTPUT(sig_host_GateOut, main)
};

const struct sig_spec_Signal sig_host_GateOut_spec = {
    .name = "sig.host.gateOut",
    .size = sizeof(struct sig_host_GateOut),
    .inputs = sig_host_GateOut_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_GateOut_inputs),
    .outputs = sig_host_GateOut_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_GateOut_outputs),
    .init = sig_host_GateOut_init,
    .generate = sig_host_GateOut_generate
};

struct sig_host_GateOut* sig_host_GateOut_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_GateOut*) sig_Signal_new(allocator, context,
        &sig_host_GateOut_spec, NULL);
}

void sig_host_GateOut_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_GateOut* self = (struct sig_host_GateOut*) signal;
    sig_Signal_init(self, context, &sig_host_GateOut_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_GateOut_generate(void* signal) {
    struct sig_host_GateOut* self = (struct sig_host_GateOut*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float scale = self->parameters.scale;
    const float offset = self->parameters.offset;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);

    // Pass through the value to the output buffer,
    // so even sink signals can be chained.
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = source[i] * scale + offset;
    }

    sig_host_writeControl(hardware->gpioOutputs, hardware->numGPIOOutputs,
        self->parameters.control, out[blockSize - 1]);
}

void sig_host_GateOut_destroy(struct sig_Allocator* allocator,
    struct sig_host_GateOut* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_CVIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_CVIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_CVIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_CVIn, control, 0.0f)
};

static const struct sig_spec_Port sig_host_CVIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_CVIn, main)
};

const struct sig_spec_Signal sig_host_CVIn_spec = {
    .name = "sig.host.cvIn",
    .size = sizeof(struct sig_host_CVIn),
    .inputs = sig_host_CVIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_CVIn_inputs),
    .outputs = sig_host_CVIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_CVIn_outputs),
    .init = sig_host_CVIn_init,
    .generate = sig_host_CVIn_generate
};

struct sig_host_CVIn* sig_host_CVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_CVIn*) sig_Signal_new(allocator, context,
        &sig_host_CVIn_spec, NULL);
}

void sig_host_CVIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_CVIn* self = (struct sig_host_CVIn*) signal;
    sig_Signal_init(self, context, &sig_host_CVIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_CVIn_generate(void* signal) {
    struct sig_host_CVIn* self = (struct sig_host_CVIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const float value = sig_host_readControl(hardware->adcChannels,
        hardware->numADCChannels, self->parameters.control);

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize,
        value * self->parameters.scale + self->parameters.offset);
}

void sig_host_CVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_CVIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_FilteredCVIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_FilteredCVIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_FilteredCVIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_FilteredCVIn, control, 0.0f),
    sig_spec_PARAMETER(sig_host_FilteredCVIn, time, 0.01f)
};

static const struct sig_spec_Port sig_host_FilteredCVIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_FilteredCVIn, main)
};

const struct sig_spec_Signal sig_host_FilteredCVIn_spec = {
    .name = "sig.host.filteredCVIn",
    .size = sizeof(struct sig_host_FilteredCVIn),
    .inputs = sig_host_FilteredCVIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_FilteredCVIn_inputs),
    .outputs = sig_host_FilteredCVIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_FilteredCVIn_outputs),
    .init = sig_host_FilteredCVIn_init,
    .generate = sig_host_FilteredCVIn_generate
};

struct sig_host_FilteredCVIn* sig_host_FilteredCVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_FilteredCVIn*) sig_Signal_new(allocator, context,
        &sig_host_FilteredCVIn_spec, NULL);
}

void sig_host_FilteredCVIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_FilteredCVIn* self = (struct sig_host_FilteredCVIn*) signal;
    sig_Signal_init(self, context, &sig_host_FilteredCVIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
    self->a1 = 0.0f;
    self->previousTime = -1.0f;
    self->previousSample = 0.0f;
}

void sig_host_FilteredCVIn_generate(void* signal) {
    struct sig_host_FilteredCVIn* self = (struct sig_host_FilteredCVIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const float value = sig_host_readControl(hardware->adcChannels,
        hardware->numADCChannels, self->parameters.control);
    const float source = value * self->parameters.scale +
        self->parameters.offset;
    const float time = self->parameters.time;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    if (self->previousTime != time) {
        self->a1 = sig_filter_smooth_calculateCoefficient(time,
            self->signal.audioSettings->sampleRate);
        self->previousTime = time;
    }

    const float a1 = self->a1;
    float previousSample = self->previousSample;
    for (size_t i = 0; i < blockSize; i++) {
        previousSample = sig_filter_onepole(source, previousSample, a1);
        out[i] = previousSample;
    }

    self->previousSample = previousSample;
}

void sig_host_FilteredCVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_FilteredCVIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_VOctCVIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_VOctCVIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_VOctCVIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_VOctCVIn, control, 0.0f),
    sig_spec_PARAMETER(sig_host_VOctCVIn, middleFreq, sig_FREQ_C4)
};

static const struct sig_spec_Port sig_host_VOctCVIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_VOctCVIn, main)
};

const struct sig_spec_Signal sig_host_VOctCVIn_spec = {
    .name = "sig.host.vOctCVIn",
    .size = sizeof(struct sig_host_VOctCVIn),
    .inputs = sig_host_VOctCVIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_VOctCVIn_inputs),
    .outputs = sig_host_VOctCVIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_VOctCVIn_outputs),
    .init = sig_host_VOctCVIn_init,
    .generate = sig_host_VOctCVIn_generate
};

struct sig_host_VOctCVIn* sig_host_VOctCVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_VOctCVIn*) sig_Signal_new(allocator, context,
        &sig_host_VOctCVIn_spec, NULL);
}

void sig_host_VOctCVIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_VOctCVIn* self = (struct sig_host_VOctCVIn*) signal;
    sig_Signal_init(self, context, &sig_host_VOctCVIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_VOctCVIn_generate(void* signal) {
    struct sig_host_VOctCVIn* self = (struct sig_host_VOctCVIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const float value = sig_host_readControl(hardware->adcChannels,
        hardware->numADCChannels, self->parameters.control);
    const float source = value * self->parameters.scale +
        self->parameters.offset;

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize,
        sig_linearToFreq(source, self->parameters.middleFreq));
}

void sig_host_VOctCVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_VOctCVIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_CVOut_inputs[] = {
    sig_spec_INPUT(sig_host_CVOut, source, 0.0f),
    sig_spec_PARAMETER(sig_host_CVOut, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_CVOut, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_CVOut, control, 0.0f)
};

static const struct sig_spec_Port sig_host_CVOut_outputs[] = {
    sig_spec_OUTPUT(sig_host_CVOut, main)
};

const struct sig_spec_Signal sig_host_CVOut_spec = {
    .name = "sig.host.cvOut",
    .size = sizeof(struct sig_host_CVOut),
    .inputs = sig_host_CVOut_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_CVOut_inputs),
    .outputs = sig_host_CVOut_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_CVOut_outputs),
    .init = sig_host_CVOut_init,
    .generate = sig_host_CVOut_generate
};

struct sig_host_CVOut* sig_host_CVOut_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_CVOut*) sig_Signal_new(allocator, context,
        &sig_host_CVOut_spec, NULL);
}

void sig_host_CVOut_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_CVOut* self = (struct sig_host_CVOut*) signal;
    sig_Signal_init(self, context, &sig_host_CVOut_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_CVOut_generate(void* signal) {
    struct sig_host_CVOut* self = (struct sig_host_CVOut*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float scale = self->parameters.scale;
    const float offset = self->parameters.offset;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);

    // Pass through the value to the output buffer,
    // so even sink signals can be chained.
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = source[i] * scale + offset;
    }

    sig_host_writeControl(hardware->dacChannels, hardware->numDACChannels,
        self->parameters.control, out[blockSize - 1]);
}

void sig_host_CVOut_destroy(struct sig_Allocator* allocator,
    struct sig_host_CVOut* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_AudioOut_inputs[] = {
    sig_spec_INPUT(sig_host_AudioOut, source, 0.0f),
    sig_spec_PARAMETER(sig_host_AudioOut, channel, 0.0f),
    sig_spec_PARAMETER(sig_host_AudioOut, scale, 1.0f)
};

static const struct sig_spec_Port sig_host_AudioOut_outputs[] = {
    sig_spec_OUTPUT(sig_host_AudioOut, main)
};

const struct sig_spec_Signal sig_host_AudioOut_spec = {
    .name = "sig.host.audioOut",
    .size = sizeof(struct sig_host_AudioOut),
    .inputs = sig_host_AudioOut_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_AudioOut_inputs),
    .outputs = sig_host_AudioOut_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_AudioOut_outputs),
    .init = sig_host_AudioOut_init,
    .generate = sig_host_AudioOut_generate
};

struct sig_host_AudioOut* sig_host_AudioOut_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_AudioOut*) sig_Signal_new(allocator, context,
        &sig_host_AudioOut_spec, NULL);
}

void sig_host_AudioOut_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_AudioOut* self = (struct sig_host_AudioOut*) signal;
    sig_Signal_init(self, context, &sig_host_AudioOut_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_AudioOut_generate(void* signal) {
    struct sig_host_AudioOut* self = (struct sig_host_AudioOut*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float channel = self->parameters.channel;
    const float scale = self->parameters.scale;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = source[i] * scale;
    }

    if (!sig_host_isInRange(channel, hardware->numAudioOutputChannels)) {
        return;
    }

    // TODO: Is it safe to assume here that the Signal's block size is
    // the same as the Host's?
    float* SIG_RESTRICT hardwareOut =
        hardware->audioOutputChannels[(size_t) channel];
    for (size_t i = 0; i < blockSize; i++) {
        hardwareOut[i] = out[i];
    }
}

void sig_host_AudioOut_destroy(struct sig_Allocator* allocator,
    struct sig_host_AudioOut* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_AudioIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_AudioIn, channel, 0.0f),
    sig_spec_PARAMETER(sig_host_AudioIn, scale, 1.0f)
};

static const struct sig_spec_Port sig_host_AudioIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_AudioIn, main)
};

const struct sig_spec_Signal sig_host_AudioIn_spec = {
    .name = "sig.host.audioIn",
    .size = sizeof(struct sig_host_AudioIn),
    .inputs = sig_host_AudioIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_AudioIn_inputs),
    .outputs = sig_host_AudioIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_AudioIn_outputs),
    .init = sig_host_AudioIn_init,
    .generate = sig_host_AudioIn_generate
};

struct sig_host_AudioIn* sig_host_AudioIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_AudioIn*) sig_Signal_new(allocator, context,
        &sig_host_AudioIn_spec, NULL);
}

void sig_host_AudioIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_AudioIn* self = (struct sig_host_AudioIn*) signal;
    sig_Signal_init(self, context, &sig_host_AudioIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_AudioIn_generate(void* signal) {
    struct sig_host_AudioIn* self = (struct sig_host_AudioIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float channel = self->parameters.channel;
    const float scale = self->parameters.scale;
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    if (!sig_host_isInRange(channel, hardware->numAudioInputChannels)) {
        sig_fillWithSilence(out, blockSize);
        return;
    }

    // TODO: Is it safe to assume here that the Signal's block size is
    // the same as the Host's?
    const float* SIG_RESTRICT in =
        hardware->audioInputChannels[(size_t) channel];
    for (size_t i = 0; i < blockSize; i++) {
        out[i] = in[i] * scale;
    }
}

void sig_host_AudioIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_AudioIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_SwitchIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_SwitchIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_SwitchIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_SwitchIn, control, 0.0f)
};

static const struct sig_spec_Port sig_host_SwitchIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_SwitchIn, main)
};

const struct sig_spec_Signal sig_host_SwitchIn_spec = {
    .name = "sig.host.switchIn",
    .size = sizeof(struct sig_host_SwitchIn),
    .inputs = sig_host_SwitchIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_SwitchIn_inputs),
    .outputs = sig_host_SwitchIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_SwitchIn_outputs),
    .init = sig_host_SwitchIn_init,
    .generate = sig_host_SwitchIn_generate
};

struct sig_host_SwitchIn* sig_host_SwitchIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_SwitchIn*) sig_Signal_new(allocator, context,
        &sig_host_SwitchIn_spec, NULL);
}

void sig_host_SwitchIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_SwitchIn* self = (struct sig_host_SwitchIn*) signal;
    sig_Signal_init(self, context, &sig_host_SwitchIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_SwitchIn_generate(void* signal) {
    struct sig_host_SwitchIn* self = (struct sig_host_SwitchIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const float value = sig_host_readControl(hardware->toggles,
        hardware->numToggles, self->parameters.control);

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize,
        value * self->parameters.scale + self->parameters.offset);
}

void sig_host_SwitchIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_SwitchIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_TriSwitchIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_TriSwitchIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_TriSwitchIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_TriSwitchIn, control, 0.0f)
};

static const struct sig_spec_Port sig_host_TriSwitchIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_TriSwitchIn, main)
};

const struct sig_spec_Signal sig_host_TriSwitchIn_spec = {
    .name = "sig.host.triSwitchIn",
    .size = sizeof(struct sig_host_TriSwitchIn),
    .inputs = sig_host_TriSwitchIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_TriSwitchIn_inputs),
    .outputs = sig_host_TriSwitchIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_TriSwitchIn_outputs),
    .init = sig_host_TriSwitchIn_init,
    .generate = sig_host_TriSwitchIn_generate
};

struct sig_host_TriSwitchIn* sig_host_TriSwitchIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_TriSwitchIn*) sig_Signal_new(allocator, context,
        &sig_host_TriSwitchIn_spec, NULL);
}

void sig_host_TriSwitchIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_TriSwitchIn* self = (struct sig_host_TriSwitchIn*) signal;
    sig_Signal_init(self, context, &sig_host_TriSwitchIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_TriSwitchIn_generate(void* signal) {
    struct sig_host_TriSwitchIn* self = (struct sig_host_TriSwitchIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const float value = sig_host_readControl(hardware->triSwitches,
        hardware->numTriSwitches, self->parameters.control);

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize,
        value * self->parameters.scale + self->parameters.offset);
}

void sig_host_TriSwitchIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_TriSwitchIn* self) {
    sig_Signal_destroy(allocator, self);
}

static const struct sig_spec_Port sig_host_EncoderIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_EncoderIn, scale, 1.0f),
    sig_spec_PARAMETER(sig_host_EncoderIn, offset, 0.0f),
    sig_spec_PARAMETER(sig_host_EncoderIn, turnControl, 0.0f),
    sig_spec_PARAMETER(sig_host_EncoderIn, buttonControl, 0.0f)
};

static const struct sig_spec_Port sig_host_EncoderIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_EncoderIn, main),
    sig_spec_OUTPUT(sig_host_EncoderIn, increment),
    sig_spec_OUTPUT(sig_host_EncoderIn, button)
};

const struct sig_spec_Signal sig_host_EncoderIn_spec = {
    .name = "sig.host.encoderIn",
    .size = sizeof(struct sig_host_EncoderIn),
    .inputs = sig_host_EncoderIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_EncoderIn_inputs),
    .outputs = sig_host_EncoderIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_EncoderIn_outputs),
    .init = sig_host_EncoderIn_init,
    .generate = sig_host_EncoderIn_generate
};

struct sig_host_EncoderIn* sig_host_EncoderIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_host_EncoderIn*) sig_Signal_new(allocator, context,
        &sig_host_EncoderIn_spec, NULL);
}

void sig_host_EncoderIn_init(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_EncoderIn* self = (struct sig_host_EncoderIn*) signal;
    sig_Signal_init(self, context, &sig_host_EncoderIn_spec);
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
    self->accumulator = 0.0f;
}

void sig_host_EncoderIn_generate(void* signal) {
    struct sig_host_EncoderIn* self = (struct sig_host_EncoderIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float increment = sig_host_readControl(hardware->encoders,
        hardware->numEncoders, self->parameters.turnControl);
    const float button = sig_host_readControl(hardware->toggles,
        hardware->numToggles, self->parameters.buttonControl);

    self->accumulator += increment;

    sig_fillWithValue(self->outputs.main, blockSize,
        self->accumulator * self->parameters.scale +
        self->parameters.offset);
    sig_fillWithValue(self->outputs.increment, blockSize, increment);
    sig_fillWithValue(self->outputs.button, blockSize, button);
}

void sig_host_EncoderIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_EncoderIn* self) {
    sig_Signal_destroy(allocator, self);
}
