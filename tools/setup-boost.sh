#!/bin/bash
#
# Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
#
# Distributed under the Boost Software License, Version 1.0. (See accompanying
# file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
#

# Builds and installs the Boost distribution we depend on into /opt/boost.
# capy and corosio aren't released yet, so they're grafted into the Boost
# superproject before building.
#
# Required environment variables:
#   BOOST_VERSION, BOOST_CAPY_COMMIT, BOOST_COROSIO_COMMIT

set -ex

: "${BOOST_VERSION:?BOOST_VERSION must be set}"
: "${BOOST_CAPY_COMMIT:?BOOST_CAPY_COMMIT must be set}"
: "${BOOST_COROSIO_COMMIT:?BOOST_COROSIO_COMMIT must be set}"

apt-get update
apt-get install --no-install-recommends -y wget

mkdir ~/boost-download
cd ~/boost-download
wget -q https://github.com/boostorg/boost/releases/download/boost-${BOOST_VERSION}/boost-${BOOST_VERSION}-b2-nodocs.tar.gz
tar -xf boost-${BOOST_VERSION}-b2-nodocs.tar.gz
cd boost-${BOOST_VERSION}

mkdir libs/capy
cd libs/capy
git init .
git remote add origin https://github.com/cppalliance/capy.git
git fetch --depth 1 origin $BOOST_CAPY_COMMIT
git checkout FETCH_HEAD
cd ../..

mkdir libs/corosio
cd libs/corosio
git init .
git remote add origin https://github.com/cppalliance/corosio.git
git fetch --depth 1 origin $BOOST_COROSIO_COMMIT
git checkout FETCH_HEAD
cd ../..

./bootstrap.sh
./b2 cxxstd=20 --with-headers --with-capy --with-corosio --with-json --prefix=/opt/boost -d0 install
