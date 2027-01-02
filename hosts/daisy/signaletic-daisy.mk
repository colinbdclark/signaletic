# Shared build settings for all Daisy firmware.
# Include this at the end of a firmware's Makefile. Paths are relative to the
# firmware directory.

C_SOURCES += ../../../../../libsignaletic/vendor/tlsf/tlsf.c ../../../../../libsignaletic/src/libsignaletic.c
C_INCLUDES += -I../../../../../libsignaletic/vendor/tlsf -I../../../../../libsignaletic/include

# Prevents TLSF from linking the standard library's assert.
C_DEFS += '-Dtlsf_assert(x)=((void)0)'

LIBDAISY_DIR = ../../../vendor/libDaisy
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile
