# Ackermann and quicksort recursion experiments in C and Python.
#
#   make              build the C programs
#   make test         C unit tests (with sanitizers) + Python unit tests
#   make bench        run every experiment, write results/*.csv
#   make plots        regenerate results/*.png, results/summary.md and the README tables
#   make clean        remove build outputs
#
# Variables: PYTHON (default python3), TRIALS (default 7), CC, CFLAGS (default -O2).

PYTHON  ?= python3
TRIALS  ?= 7
VENV    := .venv
RESULTS := results

.PHONY: all build test bench bench-c bench-python environment plots clean distclean

all: build

build:
	$(MAKE) -C c_ackermann
	$(MAKE) -C c_quicksort

test:
	$(MAKE) -C c_ackermann test
	$(MAKE) -C c_quicksort test
	$(PYTHON) -m unittest discover -s tests

bench: bench-c bench-python environment

bench-c: build | $(RESULTS)
	c_ackermann/build/ackermann -t $(TRIALS) -f -o $(RESULTS)/c_ackermann.csv
	c_quicksort/build/quicksort -t $(TRIALS) -o $(RESULTS)/c_quicksort.csv

bench-python: | $(RESULTS)
	$(PYTHON) python_ackermann/ackermann.py -t $(TRIALS) -o $(RESULTS)/python_ackermann.csv
	$(PYTHON) python_quicksort/quicksort.py -t $(TRIALS) -o $(RESULTS)/python_quicksort.csv

environment: | $(RESULTS)
	PYTHON="$(PYTHON)" CC="$(CC)" CFLAGS="$(or $(CFLAGS),-O2)" scripts/environment.sh > $(RESULTS)/environment.txt

plots: $(VENV)/.installed
	$(VENV)/bin/python scripts/plot_results.py

$(VENV)/.installed: requirements.txt
	$(PYTHON) -m venv $(VENV)
	$(VENV)/bin/python -m pip install --quiet -r requirements.txt
	touch $@

$(RESULTS):
	mkdir -p $@

clean:
	$(MAKE) -C c_ackermann clean
	$(MAKE) -C c_quicksort clean
	find . -name __pycache__ -type d -prune -exec rm -rf {} +

distclean: clean
	rm -rf $(VENV)
