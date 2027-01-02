# Developing a Signaletic Signal

A Signal is a struct that generates a block of samples. A specification describes a type of Signal, including its name, inputs, parameters, outputs, and its functions. Programs use the specification to create a Signal, to connect it to other Signals, and to set its parameters by name.

This guide develops `sig_dsp_SampleHold`, which stores the value of its source whenever it is triggered.

A Signal does not have to be part of Signaletic. If you develop a Signal elsewhere, replace the `sig_dsp_` prefix with your own.

## Layered Architecture

Signaletic's architecture is divided into three layers. Each subsequent layer is built from those below it, and you can use any of them separately.

1. Functions are stateless calculations, usually for a single sample, such as `sig_filter_dcBlock`.
2. Objects are structs that keep state between samples and a collection of functions that update them, such as `sig_filter_DCBlock`.
3. Signals are objects that process blocks of samples and can be connected to each other, such as `sig_dsp_DCBlock`.

Implement the algorithm in the first two layers, so that other objects and Signals can reuse it. The Signal then only needs to read its inputs, call the lower layers for each sample, and write its outputs.

The sample and hold has one building block in each of the lower layers:

- `sig_isRisingEdge` is a function that detects a trigger.
- `sig_SampleHold` is an object that remembers the stored value and the previous trigger.

## Write the function

```c
inline bool sig_isRisingEdge(float current, float previous) {
    return current > 0.0f && previous <= 0.0f;
}
```

Small functions in the first two layers are inline, because they are called for every sample. Define them in the header, and declare each one again in the source file so that the library contains a copy for callers that don't inline it:

```c
extern inline bool sig_isRisingEdge(float current, float previous);
```

## Write the object

The caller is responsible for allocating the struct, so an object can be a local variable or a member of another struct. Its `_init` function sets its initial state, and its `_generate` function processes one sample.

```c
struct sig_SampleHold {
    float heldValue;
    float previousTrigger;
};

inline void sig_SampleHold_init(struct sig_SampleHold* self) {
    self->heldValue = 0.0f;
    self->previousTrigger = 0.0f;
}

inline float sig_SampleHold_generate(struct sig_SampleHold* self,
    float source, float trigger) {
    if (sig_isRisingEdge(trigger, self->previousTrigger)) {
        self->heldValue = source;
    }
    self->previousTrigger = trigger;

    return self->heldValue;
}
```

## Define the Signal's struct

The Signal's struct contains the object. The `signal` member must come first, because framework functions will cast any Signal's pointer to `struct sig_Signal`.

```c
struct sig_dsp_SampleHold_Inputs {
    float_array_ptr source;
    float_array_ptr trigger;
};

struct sig_dsp_SampleHold_Parameters {
    float gain;
};

struct sig_dsp_SampleHold {
    struct sig_Signal signal;
    struct sig_dsp_SampleHold_Inputs inputs;
    struct sig_dsp_SampleHold_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    struct sig_SampleHold sampleHold;
};
```

Inputs and outputs are blocks of samples, and parameters are single values. For a Signal that has one output, use `struct sig_Signal_SingleMonoOutput`, which names it `main`. For multiple outputs, define a custom struct with a `float_array_ptr` member for each one. Omit `inputs` or `parameters` if the Signal doesn't have any.

## Declare the Signal's functions

```c
extern const struct sig_spec_Signal sig_dsp_SampleHold_spec;

struct sig_dsp_SampleHold* sig_dsp_SampleHold_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

void sig_dsp_SampleHold_reset(void* signal, struct sig_SignalContext* context);

void sig_dsp_SampleHold_generate(void* signal);

void sig_dsp_SampleHold_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SampleHold* self);
```

## Write the specification

```c
static const struct sig_spec_Port sig_dsp_SampleHold_inputs[] = {
    sig_spec_INPUT(sig_dsp_SampleHold, source, 0.0f),
    sig_spec_INPUT(sig_dsp_SampleHold, trigger, 0.0f),
    sig_spec_PARAMETER(sig_dsp_SampleHold, gain, 1.0f)
};

static const struct sig_spec_Port sig_dsp_SampleHold_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_SampleHold, main)
};

const struct sig_spec_Signal sig_dsp_SampleHold_spec = {
    .name = "sig.dsp.sampleHold",
    .size = sizeof(struct sig_dsp_SampleHold),
    .inputs = sig_dsp_SampleHold_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_SampleHold_inputs),
    .outputs = sig_dsp_SampleHold_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_SampleHold_outputs),
    .reset = sig_dsp_SampleHold_reset,
    .generate = sig_dsp_SampleHold_generate
};
```

The array of inputs contains both the Signal's inputs and its parameters, along with their default values. Choose defaults that let someone hear the Signal as soon as its source is connected.

## Write the Signal's functions

### `_new`

`sig_Signal_new` allocates the struct and its output blocks, sets the inputs and parameters to their default values, and then calls the type's `_reset` function.

```c
struct sig_dsp_SampleHold* sig_dsp_SampleHold_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return sig_Signal_new(allocator, context, &sig_dsp_SampleHold_spec, status);
}
```

### `_reset`

The `_reset` function returns the Signal's state to its starting point, without changing its inputs or parameters. It should never allocate memory. If a Signal doesn't keep any state, omit this function and the `reset` member of its specification.

```c
void sig_dsp_SampleHold_reset(void* signal, struct sig_SignalContext* context) {
    struct sig_dsp_SampleHold* self = (struct sig_dsp_SampleHold*) signal;
    sig_SampleHold_init(&self->sampleHold);
}
```

### `_prepare` and `_release`

When a signal needs memory whose size depends on runtime values, such as its parameters or the sample rate, it should be allocated in `prepare` and freed in `release`. An example of such a signal is `sig_dsp_Delay`.

Because many embedded devices have multiple areas of memory that have different speeds and characteristics, Signals should not decide where memory is allocated. This ensures they can run across different devices and Host backends. Instead, a Signal's requirements for memory are described in a `struct sig_MemoryRequest`. Memory should be allocated using the allocator returned by `sig_SignalContext_chooseAllocator`. Ensure that this allocator is retained so that `_release` can free the memory with it.

`sig_Signal_prepare` calls `_release` before `_prepare`, so that a Signal can be prepared more than once. `sig_Signal_destroy` also calls `_release`.

### `_generate`

The `FLOAT_ARRAY` macro converts a `float_array_ptr` to a `float*`. Copy the block size, the parameters, and the object into local variables before the loop, and qualify the pointers to the blocks with `SIG_RESTRICT`. The compiler can then keep the values in registers, and doesn't have to reload them for every sample.

```c
void sig_dsp_SampleHold_generate(void* signal) {
    struct sig_dsp_SampleHold* self = (struct sig_dsp_SampleHold*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float gain = self->parameters.gain;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT trigger = FLOAT_ARRAY(self->inputs.trigger);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);
    struct sig_SampleHold sampleHold = self->sampleHold;

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = gain * sig_SampleHold_generate(&sampleHold, source[i],
            trigger[i]);
    }

    self->sampleHold = sampleHold;
}
```

If the Signal depends on something that the caller supplies, such as a buffer or a wavetable, it should output silence until it is supplied.

### `_destroy`

`sig_Signal_destroy` frees a Signal's output blocks and its struct. First free anything else allocated by the type's `_new` function, but not anything supplied by the caller.

```c
void sig_dsp_SampleHold_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_SampleHold* self) {
    sig_Signal_destroy(allocator, self);
}
```

## Add the type to a vocabulary

A vocabulary is a list of the Signal types provided by the library. To add an entry to `sig_dsp_vocabularyEntries` in `libsignaletic-vocabulary.c` use the `sig_spec_VOCABULARY_ENTRY` macro:

```c
    sig_spec_VOCABULARY_ENTRY(sig_dsp_SampleHold),
```

If you develop Signals elsewhere, define a vocabulary for them in a separate file from the Signals. This ensures that a program that doesn't use the vocabulary won't include every type referenced in it.

## Use the Signal

Call `sig_Signal_connect` and `sig_Signal_set` to refer to inputs, outputs, and parameters by name. Both report `SIG_ERROR_NAME_NOT_FOUND` if the specification doesn't include the name.

```c
struct sig_dsp_SampleHold* sampleHold = sig_dsp_SampleHold_new(&allocator,
    context, &status);
sig_Signal_connect(oscillator, "main", sampleHold, "source", &status);
sig_Signal_connect(clock, "main", sampleHold, "trigger", &status);
sig_Signal_set(sampleHold, "gain", 0.5f, &status);
```

You can also assign the members of the struct:

```c
sampleHold->inputs.source = oscillator->outputs.main;
sampleHold->inputs.trigger = clock->outputs.main;
sampleHold->parameters.gain = 0.5f;
```

After connecting up Signals and setting their parameters, call `sig_prepareSignals` with the list of Signals before generating any audio:

```c
sig_prepareSignals(&signals, context, &status);
```
