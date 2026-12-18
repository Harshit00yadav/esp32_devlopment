#!/usr/bin/bash
arduino-cli compile --build-property "compiler.c.elf.extra_flags=-Wl,--allow-multiple-definition"
