# Project Name
TARGET ?= lichen-medium-bare-board-test

DEBUG = 1
OPT = -O0

# Sources
CPP_INCLUDES += -I../vendor/lib -I../../../vendor/lib/dev -I../../../include
CPP_SOURCES = src/${TARGET}.cpp ../../../src/sig-daisy-patch-sm.cpp

USE_FATFS = 0

include ../../../signaletic-daisy.mk
