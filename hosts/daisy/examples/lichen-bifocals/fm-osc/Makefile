# Project Name
TARGET ?= lichen-bifocals-fm-oscillator

DEBUG = 0
OPT = -O3

# Sources
C_SOURCES += ../../../src/signaletic-host.c
CPP_INCLUDES += -I../vendor/lib -I../../../vendor/lib/dev -I../../../include
CPP_SOURCES = ../../../src/signaletic-daisy-host.cpp ../../../src/sig-daisy-patch-sm.cpp src/${TARGET}.cpp

USE_FATFS = 0

include ../../../signaletic-daisy.mk
