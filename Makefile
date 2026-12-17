.DEFAULT_GOAL := build

.PHONY: build clean help

build:
	bash scripts/build.sh

clean:
	rm -rf build

help:
	@echo "make build - Build experimental ELAN7001 driver"
	@echo "make clean - Remove generated build files"
