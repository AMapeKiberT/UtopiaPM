#!/usr/bin/env bash
cd "$(dirname "$0")"
for i in locale/*/LC_MESSAGES/; do
    msgfmt "${i}upm.po" -o "${i}upm.mo"
done
