PYTHON ?= python3
.PHONY: all host test verify clean
all:
	$(PYTHON) tools/build.py --target ps5
host:
	$(PYTHON) tools/build.py --target host
test: host
	$(PYTHON) -m unittest discover -s tests -v
verify:
	$(PYTHON) tools/verify_elf.py build/GTA-VI-Offline-Store-01.002.001.elf
clean:
	$(PYTHON) -c "import shutil; shutil.rmtree('build', ignore_errors=True)"
