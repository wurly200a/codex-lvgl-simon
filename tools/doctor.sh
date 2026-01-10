#!/usr/bin/env bash
set -euo pipefail

echo "== whoami =="
whoami || true

echo "== pwd =="
pwd

echo "== env (docker related) =="
env | grep -E '^(DOCKER|XDG|PATH)=' || true

echo "== docker version =="
docker version || true

echo "== docker info (brief) =="
docker info --format 'ServerVersion={{.ServerVersion}} OSType={{.OSType}} OperatingSystem={{.OperatingSystem}} Arch={{.Architecture}}' || true

echo "== docker context =="
docker context show || true

echo "== groups =="
groups || true

echo "== docker.sock perms =="
ls -l /var/run/docker.sock || true
