#include "../include/signaletic-host.h"

static const struct sig_spec_VocabularyEntry sig_host_vocabularyEntries[] = {
    sig_spec_VOCABULARY_ENTRY(sig_host_AudioIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_AudioOut),
    sig_spec_VOCABULARY_ENTRY(sig_host_CVIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_CVOut),
    sig_spec_VOCABULARY_ENTRY(sig_host_EncoderIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_FilteredCVIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_GateIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_GateOut),
    sig_spec_VOCABULARY_ENTRY(sig_host_SwitchIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_TriSwitchIn),
    sig_spec_VOCABULARY_ENTRY(sig_host_VOctCVIn)
};

const struct sig_spec_Vocabulary sig_host_vocabulary = {
    .entries = sig_host_vocabularyEntries,
    .numEntries = sizeof(sig_host_vocabularyEntries) /
        sizeof(struct sig_spec_VocabularyEntry)
};
