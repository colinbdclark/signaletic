# Project Name
TARGET ?= signaletic-bluemchen-looper

DEBUG = 0
OPT = -O3

# Sources
C_SOURCES += ../../../src/signaletic-host.c ./src/looper.c

CPP_SOURCES = ../../../src/signaletic-daisy-host.cpp ../../../src/sig-daisy-seed.cpp src/${TARGET}.cpp
CPP_INCLUDES += -I../../src/include

USE_FATFS = 1

include ../../../signaletic-daisy.mk
