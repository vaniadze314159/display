# Copyright (c) 2023 Grinn
#
# These computer program listings and specifications, are the property of
# Grinn sp. z o.o. and shall not be reproduced or copied or used in
# whole or in part without written permission from Grinn sp. z o.o.


SHELL := /bin/bash
PROJECT_NAME := reacher-prototype
PROJECT_DIR := ${PWD}

VERSION ?= $(shell git describe --tags --abbrev=0 2>/dev/null)
export BUILD_VERSION := $(VERSION)

ifeq ($(VERSION),)
VERSION = 0.0.1-dev
endif

COMPONENT_ADD_INCLUDEDIRS := components/include

IDF_EXPORT_ENVS = ${IDF_PATH}/export.sh

DEFAULT_PORT = /dev/ttyACM0

SUDO ?= sudo
