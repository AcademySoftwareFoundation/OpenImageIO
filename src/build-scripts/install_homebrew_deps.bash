#!/usr/bin/env bash

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

# This script, which assumes it is running on a Mac OSX with Homebrew
# installed, does a "brew install" in all packages reasonably needed by
# OIIO.

if [[ `uname` != "Darwin" ]] ; then
    echo "Don't run this script unless you are on Mac OSX"
    exit 1
fi

if [[ `which brew` == "" ]] ; then
    echo "You need to install Homebrew before running this script."
    echo "See http://brew.sh"
    exit 1
fi

set -ex

export HOMEBREW_PREFIX=${HOMEBREW_PREFIX:-$(brew --prefix)}

if [[ "${DO_BREW_UPDATE:=0}" != "0" ]] ; then
    brew update >/dev/null
fi
echo ""
echo "Before my brew installs:"
brew list --versions

if [[ "$OIIO_BREW_INSTALL_PACKAGES" == "0" ]] ; then
    echo "Skipping brew install"
    OIIO_BREW_INSTALL_PACKAGES=""
elif [[ "$OIIO_BREW_INSTALL_PACKAGES" == "" ]] ; then
    OIIO_BREW_INSTALL_PACKAGES=" \
        ccache \
        dcmtk \
        expat \
        ffmpeg \
        imath \
        jpeg-xl \
        libheif \
        libraw \
        libultrahdr \
        numpy \
        opencolorio \
        openexr \
        openjpeg \
        ptex \
        pybind11 \
        robin-map \
        tbb \
        txt2man \
        "
    if [[ "${USE_OPENCV:=}" != "0" ]] && [[ "${INSTALL_OPENCV:=1}" != "0" ]] ; then
        OIIO_BREW_INSTALL_PACKAGES+=" opencv"
    fi
    if [[ "${USE_OPENVDB:=1}" != "0" ]] && [[ "${INSTALL_OPENVDB:=1}" != "0" ]] ; then
        OIIO_BREW_INSTALL_PACKAGES+=" openvdb"
    fi
    if [[ "${USE_QT:=1}" != "0" ]] && [[ "${INSTALL_QT:=1}" != "0" ]] ; then
        OIIO_BREW_INSTALL_PACKAGES+=" qt${QT_VERSION}"
    fi
    if [[ "${OIIO_PYTHON_BINDINGS_BACKEND:-}" == "both" || "${OIIO_PYTHON_BINDINGS_BACKEND:-}" == "nanobind" ]] ; then
        OIIO_BREW_INSTALL_PACKAGES+=" nanobind"
    fi
fi
brew install --display-times -q $OIIO_BREW_INSTALL_PACKAGES $OIIO_BREW_EXTRA_INSTALL_PACKAGES || true

echo ""
echo "After brew installs:"
brew list --versions

# Set up paths. These will only affect the caller if this script is
# run with 'source' rather than in a separate shell.
export PATH=${HOMEBREW_PREFIX}/opt/qt5/bin:$PATH
export PATH=${HOMEBREW_PREFIX}/opt/python/libexec/bin:$PATH
export PYTHONPATH=${HOMEBREW_PREFIX}/lib/python${PYTHON_VERSION}/site-packages:$PYTHONPATH

# Homebrew's numpy only serves Homebrew's current default python. If the
# requested python version isn't that one, pip install numpy for it.
if [[ "${PYTHON_VERSION:-}" != "" ]] && command -v python${PYTHON_VERSION} > /dev/null \
   && ! python${PYTHON_VERSION} -c "import numpy" 2> /dev/null ; then
    echo "Installing numpy via pip for python${PYTHON_VERSION}"
    python${PYTHON_VERSION} -m pip install --user --break-system-packages numpy || true
fi

# Save the env for use by other stages
src/build-scripts/save-env.bash
