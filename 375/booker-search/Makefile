PYTHON ?= python3

.PHONY: build test help

build:
	$(PYTHON) search375.py build

test: build
	$(PYTHON) -m unittest discover -s tests -v

help:
	$(PYTHON) search375.py --help
