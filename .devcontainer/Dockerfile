FROM debian

USER root

ENV REQUESTS_CA_BUNDLE="/etc/ssl/certs/ca-certificates.crt"
ARG USERNAME=vscode
ARG USER_UID=1000
ARG USER_GID=$USER_UID

ARG INSTALL_ZSH="false"
ARG UPGRADE_PACKAGES="true"
ARG INSTALL_OH_MYS="false"

COPY library-scripts/*.sh /tmp/library-scripts/
RUN bash /tmp/library-scripts/common-debian.sh "${INSTALL_ZSH}" "${USERNAME}" "${USER_UID}" "${USER_GID}" "${UPGRADE_PACKAGES}" "${INSTALL_OH_MYS}" "true" \
    && apt-get clean -y && rm -rf /var/lib/apt/lists/* /tmp/library-scripts

RUN apt-get update \
 && apt-get install -y git wget flex bison \
    gperf python3 python3-pip gitk \
	python3-setuptools cmake ninja-build ccache \
	libffi-dev libssl-dev dfu-util libusb-1.0-0 \
    libgl1-mesa-glx

# Required to access USB devices
RUN usermod -aG dialout ${USERNAME}
RUN usermod -aG plugdev ${USERNAME}

USER ${USERNAME}

# Setting the ENTRYPOINT to docker-init.sh will configure non-root access to
# the Docker socket if "overrideCommand": false is set in devcontainer.json.
# The script will also execute CMD if you need to alter startup behaviors.
ENTRYPOINT [ "/usr/local/share/docker-init.sh" ]
CMD [ "sleep", "infinity" ]

