.PHONY: all prototype production clean

PYTHON ?= python3

all: prototype
prototype:
	$(PYTHON) build.py --prototype
production:
	$(PYTHON) build.py --production
clean:
	$(PYTHON) build.py --clean-only
