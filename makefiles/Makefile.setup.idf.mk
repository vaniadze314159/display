IDF_VERSION = v5.4.1

IDF_ROOT_DIR ?= ${PROJECT_DIR}
IDF_DIR = ${IDF_ROOT_DIR}/esp-idf-${IDF_VERSION}
IDF_EXPORT_ENVS = ${IDF_DIR}/export.sh

distclean-idf:
	rm -rf ${IDF_DIR}/

setup-idf:
	make idf-install-prerequisites
	make idf-download
	make idf-setup-tools

idf-install-prerequisites:
	${SUDO} apt-get update \
	&& ${SUDO} apt-get install -y git wget flex bison gperf python3 python3-pip \
	                           python3-setuptools cmake ninja-build ccache \
	                           libffi-dev libssl-dev dfu-util libusb-1.0-0 \
							   python3.11-venv \
	&& ${SUDO} apt-get install -y rustc

idf-download:
	# if [[ ! -d ${IDF_DIR} ]]; then \
		git clone -b ${IDF_VERSION} --recursive https://github.com/espressif/esp-idf.git ${IDF_DIR}
	# fi

idf-setup-tools:
	${IDF_DIR}/install.sh esp32s3

