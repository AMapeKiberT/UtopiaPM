#!/usr/bin/env bash

for i in ./locale/*/LC_MESSAGES/ ; do
    msgfmt "${i}upm.po" -o "${i}upm.mo"
done