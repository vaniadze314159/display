
include makefiles/Makefile.variables.mk
include makefiles/Makefile.setup.idf.mk

target_esp32s3:
	source $(IDF_EXPORT_ENVS) && idf.py set-target esp32s3

all:
	source $(IDF_EXPORT_ENVS) && idf.py build && echo "Build version:" ${BUILD_VERSION}

clean:
	source $(IDF_EXPORT_ENVS) && idf.py clean

menuconfig:
	source $(IDF_EXPORT_ENVS) && idf.py menuconfig

flash:
	source $(IDF_EXPORT_ENVS) && idf.py flash -p ${DEFAULT_PORT}

monitor:
	source $(IDF_EXPORT_ENVS) && idf.py monitor -p ${DEFAULT_PORT}

erase-flash:
	source $(IDF_EXPORT_ENVS) && idf.py erase-flash -p ${DEFAULT_PORT}

help:
	@echo "V-display"
	@echo ""
	@echo "Targets:"
	@echo " - build			build project"
	@echo " - clean			erase build directory"
	@echo " - menuconfig	edit project configuration"
	@echo " - flash			flash firmware on target device"
	@echo " - monitor		run device monitor"

.PHONY: build
