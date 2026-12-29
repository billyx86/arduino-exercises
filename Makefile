# Root Makefile for arduino-exercises.
#
# Targets:
#   test     - run structural validation and the host C++17 serial-read harness
#   validate - run structural checks (tests/validate_sketches.py)
#   harness  - build and run tests/serial-read-harness (requires g++ C++17)
#   compile  - compile every sketch for Arduino Uno; mirrors the CI compile job
#              and requires arduino-cli (pinned to 1.5.1 in CI) on PATH

.PHONY: test validate harness compile

test: validate harness

validate:
	python3 tests/validate_sketches.py

harness:
	$(MAKE) -C tests/serial-read-harness test

# Mirrors the compile job in .github/workflows/ci.yml.
# Requires arduino-cli (pinned to 1.5.1 in CI) and the arduino:avr core on PATH.
compile:
	@set -e; \
	for dir in */; do \
		name="$${dir%/}"; \
		case "$$name" in \
			tests | .github) continue ;; \
		esac; \
		if [ ! -f "$$name/$$name.ino" ]; then \
			echo "ERROR: $$name/ is not a sketch folder (no $$name/$$name.ino)" >&2; \
			exit 1; \
		fi; \
		echo "== Compiling $$name"; \
		arduino-cli compile --fqbn arduino:avr:uno --clean "$$name"; \
	done
