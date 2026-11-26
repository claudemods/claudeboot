#!/bin/sh
# Build as the current user, then install and enable the service with sudo.
set -eu
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local -DBUILD_TESTING=OFF
cmake --build build
sudo cmake --install build
sudo systemctl daemon-reload
sudo systemctl enable claudebootd.service
# Records the current boot straight away.
sudo systemctl restart claudebootd.service
echo "Installed. Start the viewer with: claudeboot"
