#!/bin/sh
# Removes the program and service. Recorded history in /var/lib/claudeboot is kept.
set -u
sudo systemctl disable --now claudebootd.service
sudo rm -f /usr/local/bin/claudeboot /usr/local/bin/claudebootd \
    /usr/local/lib/systemd/system/claudebootd.service \
    /usr/local/share/applications/claudeboot.desktop \
    /usr/local/share/icons/hicolor/scalable/apps/claudeboot.svg
sudo systemctl daemon-reload
echo "Removed. History is still in /var/lib/claudeboot."
