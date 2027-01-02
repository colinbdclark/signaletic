# Project Name
TARGET ?= signaletic-dpt-passthrough

DEBUG = 1
OPT = -O0

# Sources
C_SOURCES += ../../../src/signaletic-host.c
CPP_INCLUDES += -I../vendor/lib -I../../../vendor/lib/dev -I../../../include
CPP_SOURCES = ../../../vendor/dpt/lib/dev/DAC7554.cpp ../../../src/signaletic-daisy-host.cpp ../../../src/sig-daisy-patch-sm.cpp src/${TARGET}.cpp

USE_FATFS = 0

include ../../../signaletic-daisy.mk
