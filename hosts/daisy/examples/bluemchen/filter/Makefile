# Project Name
TARGET ?= signaletic-bluemchen-filter

DEBUG = 0
OPT = -O3

# Sources
C_SOURCES += ../../../src/signaletic-host.c ./src/bob-filter.c

CPP_SOURCES = ../../../src/signaletic-daisy-host.cpp ../../../src/sig-daisy-seed.cpp src/${TARGET}.cpp

USE_FATFS = 0

include ../../../signaletic-daisy.mk
